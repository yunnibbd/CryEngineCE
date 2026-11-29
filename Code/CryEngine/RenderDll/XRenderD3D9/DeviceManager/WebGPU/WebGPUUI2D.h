#pragma once

#include "WebGPUShaderLibrary.h"
#include "UI2DFramePool.h"

namespace WebGPU
{
class CUI2D final : public CUI2DFramePool
{
public:
	CUI2D(CDevice& device, CShaderLibrary& shaders) : m_device(device), m_shaders(shaders) {}
	bool Prepare();
	bool Record(const wgpu::CommandEncoder& encoder, const wgpu::RenderPassColorAttachment& color);
	TUITextureHandle LoadImage(const char* path, uint32& width, uint32& height) override;

private:
	struct STexture
	{
		wgpu::Texture texture;
		wgpu::TextureView view;
		uint32 width = 0;
		uint32 height = 0;
	};

	struct SBuffer
	{
		wgpu::Buffer buffer;
		uint64 capacity = 0;
		bool Upload(const CDevice& device, wgpu::BufferUsage usage, const void* data, uint64 bytes);
	};

	STexture CreateTexture(wgpu::TextureFormat format, uint32 width, uint32 height) const;
	void UploadTexture(const STexture& texture, uint32 x, uint32 y, uint32 width, uint32 height,
		const void* data, size_t bytes, uint32 pitch, uint32 rows) const;
	void UploadPendingTextures();
	wgpu::RenderPipeline GetPipeline(EUIShaderVariant variant, EUIBlendMode blend, EUIMaskOp mask);
	bool RecordFrame(const wgpu::CommandEncoder& encoder, const wgpu::RenderPassColorAttachment& color, const SReadView& frame);

	CDevice& m_device;
	CShaderLibrary& m_shaders;
	uint32 m_generation = 0;
	uint32 m_imageId = 0;
	wgpu::BindGroupLayout m_bindings;
	wgpu::PipelineLayout m_layout;
	wgpu::Sampler m_sampler;
	wgpu::Texture m_stencil;
	STexture m_white;
	SBuffer m_vertexBuffer;
	SBuffer m_indexBuffer;
	SBuffer m_uniformBuffer;
	std::map<uint32, wgpu::RenderPipeline> m_pipelines;
	std::map<std::string, uint32> m_images;
	std::unordered_map<TUITextureHandle, STexture> m_gpuTextures;
	std::vector<uint8> m_uniforms;
};
}
