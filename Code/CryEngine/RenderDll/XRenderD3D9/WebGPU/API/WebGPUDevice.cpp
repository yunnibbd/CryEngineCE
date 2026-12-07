#include "WebGPUDevice.h"
#include <emscripten/emscripten.h>
#include <cstring>

#include <emscripten/html5.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <string_view>
#include <utility>

namespace
{
void WaitForCallback(const wgpu::Instance& instance, wgpu::Future future, const bool& complete)
{
	if (!complete && instance.WaitAny(future, UINT64_MAX) != wgpu::WaitStatus::Success)
	{
		while (!complete)
			emscripten_sleep(0);
	}
}

template<class Pipeline, class Start>
Pipeline WaitForPipeline(const wgpu::Instance& instance, Start start, wgpu::StringView label)
{
	bool complete = false;
	Pipeline result;
	const auto future = start([&](wgpu::CreatePipelineAsyncStatus status, Pipeline pipeline, wgpu::StringView message)
	{
		if (status == wgpu::CreatePipelineAsyncStatus::Success)
			result = std::move(pipeline);
		else
		{
			const std::string_view name(label), reason(message);
			std::fprintf(stderr, "WebGPU pipeline %.*s: %.*s\n", int(name.size()), name.empty() ? "" : name.data(),
				int(reason.size()), reason.empty() ? "" : reason.data());
		}
		complete = true;
	});
	WaitForCallback(instance, future, complete);
	return result;
}
}

void WebGPU::CDevice::WaitForCompletion(wgpu::Future future, const bool& complete) const
{
	WaitForCallback(m_instance, future, complete);
}

wgpu::RenderPipeline WebGPU::CDevice::CreatePipeline(const wgpu::RenderPipelineDescriptor& desc) const
{
	return WaitForPipeline<wgpu::RenderPipeline>(m_instance, [&](auto callback) {
		return m_device.CreateRenderPipelineAsync(&desc, wgpu::CallbackMode::AllowSpontaneous, std::move(callback));
	}, desc.label);
}

wgpu::ComputePipeline WebGPU::CDevice::CreatePipeline(const wgpu::ComputePipelineDescriptor& desc) const
{
	return WaitForPipeline<wgpu::ComputePipeline>(m_instance, [&](auto callback) {
		return m_device.CreateComputePipelineAsync(&desc, wgpu::CallbackMode::AllowSpontaneous, std::move(callback));
	}, desc.label);
}

bool WebGPU::CDevice::WaitForQueue() const
{
	bool finished = false, success = false;
	const auto future = m_queue.OnSubmittedWorkDone(wgpu::CallbackMode::AllowSpontaneous,
		[&](wgpu::QueueWorkDoneStatus status, wgpu::StringView)
		{
			success = status == wgpu::QueueWorkDoneStatus::Success;
			finished = true;
		});
	WaitForCallback(m_instance, future, finished);
	return success;
}

bool WebGPU::CDevice::ReadBuffer(const wgpu::Buffer& source, uint64_t offset, size_t size, void* destination) const
{
	if (!source || !destination || !size || offset > source.GetSize() || size > source.GetSize() - offset)
		return false;
	const auto begin = offset & ~uint64_t(3);
	const auto end = (offset + size + 3) & ~uint64_t(3);
	wgpu::BufferDescriptor desc{};
	desc.size = end - begin;
	desc.usage = wgpu::BufferUsage::MapRead | wgpu::BufferUsage::CopyDst;
	auto staging = m_device.CreateBuffer(&desc);
	auto encoder = m_device.CreateCommandEncoder();
	encoder.CopyBufferToBuffer(source, begin, staging, 0, desc.size);
	Submit(encoder.Finish());
	bool finished = false, success = false;
	const auto future = staging.MapAsync(wgpu::MapMode::Read, 0, desc.size, wgpu::CallbackMode::AllowSpontaneous,
		[&](wgpu::MapAsyncStatus status, wgpu::StringView)
		{
			success = status == wgpu::MapAsyncStatus::Success;
			finished = true;
		});
	WaitForCallback(m_instance, future, finished);
	if (success)
	{
		auto* data = static_cast<const uint8_t*>(staging.GetConstMappedRange(0, desc.size));
		std::memcpy(destination, data + offset - begin, size);
		staging.Unmap();
	}
	return success;
}

namespace WebGPU
{
CDevice& CDevice::GetInstance()
{
	static CDevice device;
	return device;
}

void CDevice::Initialize(const char* pCanvasSelector)
{
	m_pCanvasSelector = pCanvasSelector;
	const wgpu::InstanceFeatureName timedWait = wgpu::InstanceFeatureName::TimedWaitAny;
	wgpu::InstanceDescriptor desc{};
	desc.requiredFeatureCount = 1;
	desc.requiredFeatures = &timedWait;
	m_instance = wgpu::CreateInstance(&desc);
	if (!m_instance)
	{
		Fail("creating the instance", "WebGPU is unavailable");
		return;
	}

	emscripten_set_resize_callback(EMSCRIPTEN_EVENT_TARGET_WINDOW, this, false,
		[](int, const EmscriptenUiEvent*, void* pContext) -> EM_BOOL
		{
			static_cast<CDevice*>(pContext)->m_sizeDirty = true;
			return false;
		});
	emscripten_set_visibilitychange_callback(this, false,
		[](int, const EmscriptenVisibilityChangeEvent* pEvent, void* pContext) -> EM_BOOL
		{
			if (!pEvent->hidden)
				static_cast<CDevice*>(pContext)->m_sizeDirty = true;
			return false;
		});
	RequestAdapter();
}

void CDevice::Update()
{
	if (m_state == EState::Ready && m_sizeDirty)
		ConfigureSurface();
}

void CDevice::RequestAdapter()
{
	const uint32_t generation = ++m_generation;
	m_state = EState::Pending;
	m_queue = nullptr;
	m_surface = nullptr;
	m_device = nullptr;
	m_width = m_height = 0;
	m_sizeDirty = true;

	wgpu::EmscriptenSurfaceSourceCanvasHTMLSelector canvas;
	canvas.selector = m_pCanvasSelector;
	wgpu::SurfaceDescriptor surfaceDescription{};
	surfaceDescription.nextInChain = &canvas;
	m_surface = m_instance.CreateSurface(&surfaceDescription);
	if (!m_surface)
	{
		Fail("creating the canvas surface", "Unable to open a WebGPU canvas");
		return;
	}

	wgpu::RequestAdapterOptions options;
	options.compatibleSurface = m_surface;
	options.powerPreference = wgpu::PowerPreference::HighPerformance;
	m_instance.RequestAdapter(&options, wgpu::CallbackMode::AllowSpontaneous,
		[this, generation](wgpu::RequestAdapterStatus status, wgpu::Adapter adapter, wgpu::StringView message)
		{
			if (generation != m_generation)
				return;
			if (status != wgpu::RequestAdapterStatus::Success)
			{
				Fail("requesting an adapter", message);
				return;
			}
			wgpu::SurfaceCapabilities capabilities;
			if (m_surface.GetCapabilities(adapter, &capabilities) != wgpu::Status::Success || !capabilities.formatCount)
			{
				Fail("selecting a canvas format", "The adapter does not support the canvas surface");
				return;
			}
			m_format = capabilities.formats[0];

			wgpu::DeviceDescriptor description{};
			wgpu::Limits supported{}, required{};
			if (adapter.GetLimits(&supported) != wgpu::Status::Success)
			{
				Fail("reading adapter limits", "Unable to configure engine render targets");
				return;
			}
			// Probe atlases contain six faces per probe. Deferred passes use several render targets.
			required.maxTextureArrayLayers = supported.maxTextureArrayLayers;
			required.maxColorAttachmentBytesPerSample = supported.maxColorAttachmentBytesPerSample;
			required.maxTextureDimension2D = supported.maxTextureDimension2D;
			required.maxSampledTexturesPerShaderStage = supported.maxSampledTexturesPerShaderStage;
			required.maxStorageBuffersPerShaderStage = supported.maxStorageBuffersPerShaderStage;
			required.maxStorageTexturesPerShaderStage = supported.maxStorageTexturesPerShaderStage;
			required.maxComputeInvocationsPerWorkgroup = supported.maxComputeInvocationsPerWorkgroup;
			required.maxComputeWorkgroupSizeX = supported.maxComputeWorkgroupSizeX;
			description.requiredLimits = &required;
			std::array<wgpu::FeatureName, 6> features{};
			for (const auto feature : { wgpu::FeatureName::TextureCompressionBC, wgpu::FeatureName::ShaderF16,
			                            wgpu::FeatureName::TextureFormatsTier1, wgpu::FeatureName::Depth32FloatStencil8,
			                            wgpu::FeatureName::Float32Filterable, wgpu::FeatureName::Float32Blendable })
			{
				if (adapter.HasFeature(feature))
					features[description.requiredFeatureCount++] = feature;
			}
			description.requiredFeatures = features.data();
			description.SetUncapturedErrorCallback([](const wgpu::Device&, wgpu::ErrorType, wgpu::StringView message)
			{
				const std::string_view reason(message);
				std::fprintf(stderr, "WebGPU validation: %.*s\n", int(reason.size()), reason.data());
			});
			description.SetDeviceLostCallback(wgpu::CallbackMode::AllowSpontaneous,
				[this, generation](const wgpu::Device&, wgpu::DeviceLostReason, wgpu::StringView)
				{
					if (generation == m_generation && m_state != EState::Failed)
						m_state = EState::Lost;
				});
			adapter.RequestDevice(&description, wgpu::CallbackMode::AllowSpontaneous,
				[this, generation](wgpu::RequestDeviceStatus status, wgpu::Device device, wgpu::StringView message)
				{
					if (generation != m_generation || m_state != EState::Pending)
						return;
					if (status != wgpu::RequestDeviceStatus::Success)
					{
						Fail("requesting a device", message);
						return;
					}
					wgpu::Limits limits;
					if (device.GetLimits(&limits) != wgpu::Status::Success)
					{
						Fail("reading device limits", "Unable to size canvas textures");
						return;
					}
					m_capabilities = { limits.maxTextureDimension2D, limits.maxBufferSize,
						limits.maxColorAttachments, limits.minUniformBufferOffsetAlignment, limits.maxUniformBufferBindingSize,
						device.HasFeature(wgpu::FeatureName::TextureCompressionBC),
						device.HasFeature(wgpu::FeatureName::ShaderF16) };
					m_device = std::move(device);
					m_queue = m_device.GetQueue();
					m_state = EState::Ready;
				});
		});
}

bool CDevice::ConfigureSurface()
{
	if (!m_sizeDirty)
		return m_width && m_height;

	double width = 0, height = 0;
	if (emscripten_get_element_css_size(m_pCanvasSelector, &width, &height) != EMSCRIPTEN_RESULT_SUCCESS ||
		width <= 0 || height <= 0)
		return false;

	const double scale = emscripten_get_device_pixel_ratio();
	const double resolutionScale = std::min(scale, double(m_capabilities.maxTextureDimension2D) / std::max(width, height));
	const uint32_t pixelWidth = static_cast<uint32_t>(std::max(1.0, std::round(width * resolutionScale)));
	const uint32_t pixelHeight = static_cast<uint32_t>(std::max(1.0, std::round(height * resolutionScale)));
	if (m_width != pixelWidth || m_height != pixelHeight)
	{
		if (emscripten_set_canvas_element_size(m_pCanvasSelector, pixelWidth, pixelHeight) != EMSCRIPTEN_RESULT_SUCCESS)
			return false;
		wgpu::SurfaceConfiguration config;
		config.device = m_device;
		config.format = m_format;
		config.width = pixelWidth;
		config.height = pixelHeight;
		m_surface.Configure(&config);
		m_width = pixelWidth;
		m_height = pixelHeight;
	}
	m_sizeDirty = false;
	return true;
}

wgpu::TextureView CDevice::AcquireFrame()
{
	if (m_state != EState::Ready || !ConfigureSurface())
		return {};

	wgpu::SurfaceTexture frame;
	m_surface.GetCurrentTexture(&frame);
	if (!frame.texture)
	{
		if (frame.status == wgpu::SurfaceGetCurrentTextureStatus::Lost)
			m_state = EState::Lost;
		else if (frame.status == wgpu::SurfaceGetCurrentTextureStatus::Outdated)
		{
			m_width = m_height = 0;
			m_sizeDirty = true;
		}
		return {};
	}
	return frame.texture.CreateView();
}

void CDevice::Submit(const wgpu::CommandBuffer& command) const
{
	if (m_state == EState::Ready && command)
		m_queue.Submit(1, &command);
}

void CDevice::Fail(const char* pOperation, wgpu::StringView message)
{
	const std::string_view reason(message);
	std::fprintf(stderr, "WebGPU error while %s: %.*s\n", pOperation, int(reason.size()), reason.empty() ? "" : reason.data());
	m_state = EState::Failed;
}
}
