// Copyright 2016-2021 Crytek GmbH / Crytek Group. All rights reserved.
#include "StdAfx.h"

namespace
{
bool StencilFormat(wgpu::TextureFormat format)
{
	return format == wgpu::TextureFormat::Depth24PlusStencil8 || format == wgpu::TextureFormat::Depth32FloatStencil8;
}

wgpu::ShaderModule MakeShader(const char* code)
{
	wgpu::ShaderSourceWGSL source{};
	source.code = code;
	wgpu::ShaderModuleDescriptor desc{};
	desc.nextInChain = &source;
	return WebGPU::CDevice::GetInstance().GetDevice().CreateShaderModule(&desc);
}

wgpu::Buffer Constant(const void* data, size_t bytes)
{
	wgpu::BufferDescriptor desc{};
	desc.usage = wgpu::BufferUsage::Uniform;
	desc.size = bytes;
	desc.mappedAtCreation = true;
	auto b = WebGPU::CDevice::GetInstance().GetDevice().CreateBuffer(&desc);
	memcpy(b.GetMappedRange(), data, bytes);
	b.Unmap();
	return b;
}

wgpu::ComputePipeline StorageClearPipeline(wgpu::TextureFormat format, bool volume, bool array, const char* type, const char* storage)
{
	using Key = std::tuple<wgpu::TextureFormat, bool, bool>;
	static std::map<Key, wgpu::ComputePipeline> pipelines;
	const Key key(format, volume, array);
	auto it = pipelines.find(key);
	if (it != pipelines.end())
		return it->second;
	string code;
	code.Format("struct P { value: vec4<%s>, rect: vec4u }; @group(0) @binding(0) var<uniform> p:P; @group(0) @binding(1) var dst:texture_storage_%s<%s,write>; @compute @workgroup_size(8,8) fn cs(@builtin(global_invocation_id) id:vec3u) { if(all(id.xy < p.rect.zw)) { textureStore(dst,%s,p.value); } }",
		type, volume ? "3d" : array ? "2d_array" : "2d", storage, volume ? "vec3u(id.xy+p.rect.xy,id.z)" : array ? "id.xy+p.rect.xy,id.z" : "id.xy+p.rect.xy");
	wgpu::ComputePipelineDescriptor pipelineDesc{};
	pipelineDesc.compute.module = MakeShader(code.c_str());
	pipelineDesc.compute.entryPoint = "cs";
	return pipelines.emplace(key, WebGPU::CDevice::GetInstance().CreatePipeline(pipelineDesc)).first->second;
}

wgpu::RenderPipeline RectanglePipeline(wgpu::TextureFormat format, uint32 samples, bool color, int flags)
{
	using Key = std::tuple<wgpu::TextureFormat, uint32, bool, int>;
	static std::map<Key, wgpu::RenderPipeline> pipelines;
	static uint32 generation = 0;
	auto& device = WebGPU::CDevice::GetInstance();
	if (generation != device.GetGeneration()) { pipelines.clear(); generation = device.GetGeneration(); }
	const Key key(format, samples, color, flags);
	auto it = pipelines.find(key);
	if (it != pipelines.end()) return it->second;
	const auto shader = MakeShader(R"(
		struct Params { color: vec4f };
		@group(0) @binding(0) var<uniform> p: Params;
		@vertex fn vs(@builtin(vertex_index) i: u32) -> @builtin(position) vec4f {
			return vec4f(vec2f(f32(i & 1u) * 4.0 - 1.0, f32(i >> 1u) * 4.0 - 1.0), 0.5, 1.0);
		}
		@fragment fn fs() -> @location(0) vec4f { return p.color; }
	)");
	wgpu::RenderPipelineDescriptor desc{};
	desc.vertex.module = shader;
	desc.vertex.entryPoint = "vs";
	desc.multisample.count = samples;
	wgpu::DepthStencilState depth{};
	wgpu::FragmentState frag{};
	wgpu::ColorTargetState target{};
	if (color)
	{
		target.format = format;
		frag.module = shader;
		frag.entryPoint = "fs";
		frag.targetCount = 1;
		frag.targets = &target;
		desc.fragment = &frag;
	}
	else
	{
		depth.format = format;
		depth.depthWriteEnabled = (flags & 1) != 0;
		depth.depthCompare = wgpu::CompareFunction::Always;
		if ((flags & 2) && StencilFormat(format))
		{
			depth.stencilFront.passOp = wgpu::StencilOperation::Replace;
			depth.stencilBack = depth.stencilFront;
		}
		desc.depthStencil = &depth;
	}
	return pipelines.emplace(key, device.CreatePipeline(desc)).first->second;
}
}

void CDeviceCommandListImpl::ClearAttachment(WebGPU::CResourceView* view, const float* color, int flags, float z, uint32 value, uint32 count, const D3D11_RECT* rects)
{
	if (!view || !view->textureView) return;
	EndPass();
	wgpu::RenderPassDescriptor desc{};
	wgpu::RenderPassColorAttachment rt{};
	wgpu::RenderPassDepthStencilAttachment ds{};
	if (color)
	{
		rt.view = view->textureView;
		rt.loadOp = count ? wgpu::LoadOp::Load : wgpu::LoadOp::Clear;
		rt.storeOp = wgpu::StoreOp::Store;
		rt.clearValue = {color[0], color[1], color[2], color[3]};
		desc.colorAttachmentCount = 1;
		desc.colorAttachments = &rt;
	}
	else
	{
		ds.view = view->textureView;
		ds.depthLoadOp = !count && (flags & 1) ? wgpu::LoadOp::Clear : wgpu::LoadOp::Load;
		ds.depthStoreOp = wgpu::StoreOp::Store;
		ds.depthClearValue = z;
		if (StencilFormat(view->format))
		{
			ds.stencilLoadOp = !count && (flags & 2) ? wgpu::LoadOp::Clear : wgpu::LoadOp::Load;
			ds.stencilStoreOp = wgpu::StoreOp::Store;
			ds.stencilClearValue = value;
		}
		desc.depthStencilAttachment = &ds;
	}
	auto pass = GetEncoder().BeginRenderPass(&desc);
	if (count)
	{
		const auto& texture = static_cast<WebGPU::CTexture*>(view->resource.get())->texture;
		const uint32 w = std::max(1u, texture.GetWidth() >> view->mip), h = std::max(1u, texture.GetHeight() >> view->mip);
		auto pipeline = RectanglePipeline(view->format, texture.GetSampleCount(), color != nullptr, flags);
		if (!pipeline) { pass.End(); return; }
		pass.SetPipeline(pipeline);
		if (color)
		{
			wgpu::BindGroupEntry entry{};
			entry.buffer = Constant(color, sizeof(float) * 4);
			wgpu::BindGroupDescriptor group{};
			group.layout = pipeline.GetBindGroupLayout(0);
			group.entryCount = 1;
			group.entries = &entry;
			pass.SetBindGroup(0, WebGPU::CDevice::GetInstance().GetDevice().CreateBindGroup(&group));
		}
		else
		{
			pass.SetStencilReference(value);
			pass.SetViewport(0, 0, w, h, z, z);
		}
		for (uint32 i = 0; i < count; ++i)
		{
			const auto& r = rects[i];
			const int x = clamp_tpl<int>(r.left, 0, w), y = clamp_tpl<int>(r.top, 0, h);
			pass.SetScissorRect(x, y, clamp_tpl<int>(r.right, x, w) - x, clamp_tpl<int>(r.bottom, y, h) - y);
			pass.Draw(3);
		}
	}
	pass.End();
}

void CDeviceGraphicsCommandInterfaceImpl::ClearSurfaceImpl(D3DSurface* view, const FLOAT color[4], UINT count, const D3D11_RECT* rects)
{
	ClearAttachment(view, color, 0, 0.f, 0, count, rects);
}
void CDeviceGraphicsCommandInterfaceImpl::ClearSurfaceImpl(D3DDepthSurface* view, int flags, float depth, uint8 stencil, uint32 count, const D3D11_RECT* rects)
{
	ClearAttachment(view, nullptr, flags, depth, stencil, count, rects);
}

void CDeviceCommandListImpl::ClearStorage(WebGPU::CResourceView* view, const void* values, uint32 count, const D3D11_RECT* rects)
{
	if (!view || !view->resource) return;
	if (view->resource->GetDimension() == D3D11_RESOURCE_DIMENSION_BUFFER)
	{
		EndPass();
		auto& b = *static_cast<WebGPU::CBuffer*>(view->resource.get());
		const auto* words = static_cast<const uint32*>(values);
		if (!(words[0] | words[1] | words[2] | words[3]))
			GetEncoder().ClearBuffer(b.buffer, view->offset, view->size);
		else
		{
			const size_t components = clamp_tpl<size_t>(b.desc.StructureByteStride / 4, 1, 4);
			std::vector<uint32> fill(view->size / 4);
			for (size_t i = 0; i < fill.size(); ++i) fill[i] = words[i % components];
			Upload(b.buffer, view->offset, fill.data(), fill.size() * 4);
		}
		return;
	}
	auto* image = static_cast<WebGPU::CTexture*>(view->resource.get());
	const auto format = image->texture.GetFormat();
	const char* storage = nullptr;
	const char* type = "f32";
	switch (format)
	{
	case wgpu::TextureFormat::R32Uint: storage = "r32uint"; type = "u32"; break;
	case wgpu::TextureFormat::R32Sint: storage = "r32sint"; type = "i32"; break;
	case wgpu::TextureFormat::R32Float: storage = "r32float"; break;
	case wgpu::TextureFormat::RG32Float: storage = "rg32float"; break;
	case wgpu::TextureFormat::RGBA8Unorm: storage = "rgba8unorm"; break;
	case wgpu::TextureFormat::RGBA16Float: storage = "rgba16float"; break;
	case wgpu::TextureFormat::RGBA32Float: storage = "rgba32float"; break;
	default: CryWarning(VALIDATOR_MODULE_RENDERER, VALIDATOR_ERROR, "WebGPU storage clear: unsupported format %u", unsigned(format)); return;
	}
	EndPass();
	const bool volume = image->texture.GetDimension() == wgpu::TextureDimension::e3D;
	const bool array = !volume && view->sliceCount > 1;
	auto& device = WebGPU::CDevice::GetInstance().GetDevice();
	const auto pipeline = StorageClearPipeline(format, volume, array, type, storage);
	if (!pipeline) return;
	auto pass = GetEncoder().BeginComputePass();
	pass.SetPipeline(pipeline);
	const int w = std::max(1u, image->texture.GetWidth() >> view->mip), h = std::max(1u, image->texture.GetHeight() >> view->mip);
	const uint32 layers = volume ? std::max(1u, image->texture.GetDepthOrArrayLayers() >> view->mip) : view->sliceCount;
	for (uint32 i = 0; i < std::max(1u, count); ++i)
	{
		const int x = count ? clamp_tpl<int>(rects[i].left, 0, w) : 0, y = count ? clamp_tpl<int>(rects[i].top, 0, h) : 0;
		const uint32 width = count ? clamp_tpl<int>(rects[i].right, x, w) - x : w, height = count ? clamp_tpl<int>(rects[i].bottom, y, h) - y : h;
		uint32 params[8] = {0, 0, 0, 0, uint32(x), uint32(y), width, height};
		memcpy(params, values, 16);
		wgpu::BindGroupEntry entries[2]{};
		entries[0].buffer = Constant(params, sizeof(params));
		entries[1].binding = 1;
		entries[1].textureView = view->textureView;
		wgpu::BindGroupDescriptor group{};
		group.layout = pipeline.GetBindGroupLayout(0);
		group.entryCount = 2;
		group.entries = entries;
		pass.SetBindGroup(0, device.CreateBindGroup(&group));
		pass.DispatchWorkgroups((width + 7) / 8, (height + 7) / 8, layers);
	}
	pass.End();
}
void CDeviceComputeCommandInterfaceImpl::ClearUAVImpl(D3DUAV* view, const FLOAT values[4], UINT count, const D3D11_RECT* rects) { ClearStorage(view, values, count, rects); }
void CDeviceComputeCommandInterfaceImpl::ClearUAVImpl(D3DUAV* view, const UINT values[4], UINT count, const D3D11_RECT* rects) { ClearStorage(view, values, count, rects); }
