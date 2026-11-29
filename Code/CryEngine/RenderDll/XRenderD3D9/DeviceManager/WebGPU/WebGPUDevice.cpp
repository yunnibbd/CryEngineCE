#include "WebGPUDevice.h"

#include <emscripten/html5.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <string_view>
#include <utility>

namespace WebGPU
{
void CDevice::Initialize(const char* pCanvasSelector)
{
	m_pCanvasSelector = pCanvasSelector;
	m_instance = wgpu::CreateInstance();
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
	if (m_state == EState::Lost)
		RequestAdapter();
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
	wgpu::SurfaceDescriptor surfaceDescription;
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

			wgpu::DeviceDescriptor description;
			std::array<wgpu::FeatureName, 2> features;
			for (const auto feature : { wgpu::FeatureName::TextureCompressionBC, wgpu::FeatureName::ShaderF16 })
			{
				if (adapter.HasFeature(feature))
					features[description.requiredFeatureCount++] = feature;
			}
			description.requiredFeatures = features.data();
			description.SetDeviceLostCallback(wgpu::CallbackMode::AllowSpontaneous,
				[this, generation](const wgpu::Device&, wgpu::DeviceLostReason reason, wgpu::StringView)
				{
					if (reason != wgpu::DeviceLostReason::Destroyed && generation == m_generation)
						m_state = EState::Lost;
				});
			adapter.RequestDevice(&description, wgpu::CallbackMode::AllowSpontaneous,
				[this, generation](wgpu::RequestDeviceStatus status, wgpu::Device device, wgpu::StringView message)
				{
					if (generation != m_generation)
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
						limits.maxColorAttachments, limits.minUniformBufferOffsetAlignment,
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

bool CDevice::Clear(const wgpu::Color& color)
{
	wgpu::TextureView frame = AcquireFrame();
	if (!frame)
		return false;

	wgpu::RenderPassColorAttachment attachment;
	attachment.view = std::move(frame);
	attachment.loadOp = wgpu::LoadOp::Clear;
	attachment.storeOp = wgpu::StoreOp::Store;
	attachment.clearValue = color;
	wgpu::RenderPassDescriptor descriptor;
	descriptor.colorAttachmentCount = 1;
	descriptor.colorAttachments = &attachment;

	wgpu::CommandEncoder encoder = m_device.CreateCommandEncoder();
	wgpu::RenderPassEncoder pass = encoder.BeginRenderPass(&descriptor);
	pass.End();
	Submit(encoder.Finish());
	return true;
}

void CDevice::Fail(const char* pOperation, wgpu::StringView message)
{
	const std::string_view reason(message);
	std::fprintf(stderr, "WebGPU error while %s: %.*s\n", pOperation, int(reason.size()), reason.empty() ? "" : reason.data());
	m_state = EState::Failed;
}
}
