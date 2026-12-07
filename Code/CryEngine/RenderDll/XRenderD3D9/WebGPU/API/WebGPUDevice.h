#pragma once

#include <webgpu/webgpu_cpp.h>
#include <cstdint>

namespace WebGPU
{
class CDevice
{
public:
	static CDevice& GetInstance();
	CDevice(const CDevice&) = delete;
	CDevice& operator=(const CDevice&) = delete;

	enum class EState
	{
		Pending,
		Ready,
		Lost,
		Failed
	};

	struct SCapabilities
	{
		uint32_t maxTextureDimension2D = 0;
		uint64_t maxBufferSize = 0;
		uint32_t maxColorAttachments = 0;
		uint32_t uniformBufferAlignment = 0;
		uint64_t maxUniformBufferBindingSize = 0;
		bool blockCompression = false;
		bool shaderFloat16 = false;
	};

	void Initialize(const char* pCanvasSelector);
	void Update();
	EState GetState() const { return m_state; }
	const SCapabilities& GetCapabilities() const { return m_capabilities; }
	const wgpu::Device& GetDevice() const { return m_device; }
	const wgpu::Surface& GetSurface() const { return m_surface; }
	const wgpu::Queue& GetQueue() const { return m_queue; }
	wgpu::TextureFormat GetSurfaceFormat() const { return m_format; }
	uint32_t GetGeneration() const { return m_generation; }
	uint32_t GetWidth() const { return m_width; }
	uint32_t GetHeight() const { return m_height; }
	wgpu::TextureView AcquireFrame();
	void Submit(const wgpu::CommandBuffer& command) const;
	void WaitForCompletion(wgpu::Future future, const bool& complete) const;
	wgpu::RenderPipeline CreatePipeline(const wgpu::RenderPipelineDescriptor& desc) const;
	wgpu::ComputePipeline CreatePipeline(const wgpu::ComputePipelineDescriptor& desc) const;
	bool WaitForQueue() const;
	bool ReadBuffer(const wgpu::Buffer& source, uint64_t offset, size_t size, void* destination) const;

private:
	CDevice() = default;
	void RequestAdapter();
	bool ConfigureSurface();
	void Fail(const char* pOperation, wgpu::StringView message);

	const char* m_pCanvasSelector = nullptr;
	wgpu::Instance m_instance;
	wgpu::Surface m_surface;
	wgpu::Device m_device;
	wgpu::Queue m_queue;
	wgpu::TextureFormat m_format = wgpu::TextureFormat::Undefined;
	EState m_state = EState::Pending;
	SCapabilities m_capabilities;
	uint32_t m_generation = 0;
	uint32_t m_width = 0;
	uint32_t m_height = 0;
	bool m_sizeDirty = true;

};
}
