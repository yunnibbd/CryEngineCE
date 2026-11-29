#include "StdAfx.h"
#include <emscripten/emscripten.h>

namespace WebGPU
{
D3D11_RESOURCE_DIMENSION CTexture::GetDimension() const
{
	switch (texture.GetDimension())
	{
	case wgpu::TextureDimension::e1D: return D3D11_RESOURCE_DIMENSION_TEXTURE1D;
	case wgpu::TextureDimension::e2D: return D3D11_RESOURCE_DIMENSION_TEXTURE2D;
	case wgpu::TextureDimension::e3D: return D3D11_RESOURCE_DIMENSION_TEXTURE3D;
	default: return D3D11_RESOURCE_DIMENSION_UNKNOWN;
	}
}

bool CSwapChain::Resize(uint32 width, uint32 height)
{
	auto& device = CDevice::GetInstance();
	if (!width || !height || device.GetState() != CDevice::EState::Ready)
		return false;

	// The engine retains its back-buffer views. A browser canvas texture expires at
	// presentation, so keep the engine image and acquire the canvas only for the blit.
	wgpu::TextureDescriptor desc{};
	desc.label = "CRYENGINE back buffer";
	desc.size = { width, height, 1 };
	desc.format = wgpu::TextureFormat::RGBA8Unorm;
	desc.usage = wgpu::TextureUsage::RenderAttachment | wgpu::TextureUsage::TextureBinding
		| wgpu::TextureUsage::CopySrc | wgpu::TextureUsage::CopyDst;
	wgpu::Texture texture = device.GetDevice().CreateTexture(&desc);
	if (!texture)
		return false;

	if (m_generation != device.GetGeneration() || !m_blit)
	{
		wgpu::ShaderSourceWGSL source{};
		source.code = R"(
			struct Vertex { @builtin(position) position: vec4f, @location(0) uv: vec2f };
			@vertex fn vs(@builtin(vertex_index) id: u32) -> Vertex {
				let uv = vec2f(f32((id << 1u) & 2u), f32(id & 2u));
				return Vertex(vec4f(uv * vec2f(2, -2) + vec2f(-1, 1), 0, 1), uv);
			}
			@group(0) @binding(0) var image: texture_2d<f32>;
			@group(0) @binding(1) var linearSampler: sampler;
			@fragment fn fs(in: Vertex) -> @location(0) vec4f {
				return textureSampleLevel(image, linearSampler, in.uv, 0);
			})";
		wgpu::ShaderModuleDescriptor moduleDesc{};
		moduleDesc.nextInChain = &source;
		auto module = device.GetDevice().CreateShaderModule(&moduleDesc);
		wgpu::ColorTargetState target{};
		target.format = device.GetSurfaceFormat();
		wgpu::FragmentState fragment{};
		fragment.module = module;
		fragment.entryPoint = "fs";
		fragment.targetCount = 1;
		fragment.targets = &target;
		wgpu::RenderPipelineDescriptor pipeline{};
		pipeline.label = "CRYENGINE present";
		pipeline.vertex.module = module;
		pipeline.vertex.entryPoint = "vs";
		pipeline.fragment = &fragment;
		m_blit = device.GetDevice().CreateRenderPipeline(&pipeline);
		if (!m_blit)
			return false;
		m_generation = device.GetGeneration();
	}

	wgpu::SamplerDescriptor sampler{};
	sampler.magFilter = sampler.minFilter = wgpu::FilterMode::Linear;
	wgpu::BindGroupEntry entries[2]{};
	entries[0].binding = 0;
	entries[0].textureView = texture.CreateView();
	entries[1].binding = 1;
	entries[1].sampler = device.GetDevice().CreateSampler(&sampler);
	wgpu::BindGroupDescriptor bind{};
	bind.layout = m_blit.GetBindGroupLayout(0);
	bind.entryCount = 2;
	bind.entries = entries;
	m_bindGroup = device.GetDevice().CreateBindGroup(&bind);
	if (!m_bindGroup)
		return false;
	m_buffer.reset();
	m_buffer.Assign_NoAddRef(new CTexture());
	m_buffer->texture = std::move(texture);
	m_buffer->format = DXGI_FORMAT_R8G8B8A8_UNORM;
	return true;
}

void CSwapChain::GetDesc(DXGI_SWAP_CHAIN_DESC* desc) const
{
	*desc = {};
	desc->BufferDesc.Width = m_buffer->texture.GetWidth();
	desc->BufferDesc.Height = m_buffer->texture.GetHeight();
	desc->BufferDesc.Format = m_buffer->format;
	desc->SampleDesc.Count = 1;
	desc->BufferCount = 1;
	desc->Windowed = true;
}

HRESULT CSwapChain::Present(unsigned int, unsigned int)
{
	auto& device = CDevice::GetInstance();
	if (!m_buffer || device.GetGeneration() != m_generation)
		return DXGI_ERROR_DEVICE_REMOVED;
	GetDeviceObjectFactory().GetCoreCommandList().Submit();
	auto frame = device.AcquireFrame();
	if (!frame)
		return S_FALSE;
	wgpu::RenderPassColorAttachment color{};
	color.view = std::move(frame);
	color.loadOp = wgpu::LoadOp::Clear;
	color.storeOp = wgpu::StoreOp::Store;
	wgpu::RenderPassDescriptor passDesc{};
	passDesc.colorAttachmentCount = 1;
	passDesc.colorAttachments = &color;
	auto encoder = device.GetDevice().CreateCommandEncoder();
	auto pass = encoder.BeginRenderPass(&passDesc);
	pass.SetPipeline(m_blit);
	pass.SetBindGroup(0, m_bindGroup);
	pass.Draw(3);
	pass.End();
	device.Submit(encoder.Finish());
	EM_ASM({
		Module['cryPresentedFrames'] = (Module['cryPresentedFrames'] || 0) + 1;
		Module['cryDeviceGeneration'] = $0;
	}, device.GetGeneration());
	return S_OK;
}
}
