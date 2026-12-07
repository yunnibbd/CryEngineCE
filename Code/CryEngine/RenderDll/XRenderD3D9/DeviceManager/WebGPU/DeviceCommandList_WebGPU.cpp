// Copyright 2016-2021 Crytek GmbH / Crytek Group. All rights reserved.
#include "StdAfx.h"
#include "DevicePipeline_WebGPU.h"

namespace
{
bool HasStencil(wgpu::TextureFormat format)
{
	return format == wgpu::TextureFormat::Depth24PlusStencil8 || format == wgpu::TextureFormat::Depth32FloatStencil8;
}

const wgpu::Device& NativeDevice() { return WebGPU::CDevice::GetInstance().GetDevice(); }
}

wgpu::CommandEncoder& CDeviceCommandListImpl::GetEncoder()
{
	if (!m_sharedState.encoder)
		m_sharedState.encoder = NativeDevice().CreateCommandEncoder();
	return m_sharedState.encoder;
}

void CDeviceCommandListImpl::EndPass()
{
	if (m_sharedState.renderPass)
	{
		m_sharedState.renderPass.End();
		m_sharedState.renderPass = nullptr;
		m_sharedState.passGraphicsPipeline = nullptr;
		m_sharedState.stages[eHWSC_Vertex].boundGroup = nullptr;
		m_sharedState.stages[eHWSC_Pixel].boundGroup = nullptr;
		m_sharedState.boundStreams = {};
		m_sharedState.boundIndices = {};
		m_sharedState.viewportDirty = m_sharedState.scissorDirty = m_sharedState.stencilDirty = true;
	}
	if (m_sharedState.computePass)
	{
		m_sharedState.computePass.End();
		m_sharedState.computePass = nullptr;
		m_sharedState.passComputePipeline = nullptr;
		m_sharedState.stages[eHWSC_Compute].boundGroup = nullptr;
	}
}

void CDeviceCommandListImpl::Submit()
{
	if (!m_sharedState.encoder) return;
	EndPass();
	auto& device = WebGPU::CDevice::GetInstance();
	for (auto& page : m_uploadPages)
	{
		if (!page.data.empty())
			device.GetQueue().WriteBuffer(page.buffer, 0, page.data.data(), page.data.size());
		page.data.clear();
	}
	device.Submit(m_sharedState.encoder.Finish());
	auto& pool = GetDeviceObjectFactory().GetCoreCommandList().m_freeUploadPages;
	for (auto& page : m_uploadPages)
		if (page.capacity <= 512 * 1024 && pool.size() < 16)
			pool.emplace_back(std::move(page));
	m_uploadPages.clear();
	m_sharedState.encoder = nullptr;
	for (auto& map : m_pendingReadbacks)
		map();
	m_pendingReadbacks.clear();
}

void CDeviceCommandListImpl::QueueTextureReadback(const wgpu::TexelCopyTextureInfo& source,
	const wgpu::TexelCopyBufferInfo& target, const wgpu::Extent3D& extent, std::function<void()> map)
{
	EndPass();
	GetEncoder().CopyTextureToBuffer(&source, &target, &extent);
	m_pendingReadbacks.push_back(std::move(map));
}

uint8* CDeviceCommandListImpl::AllocateUpload(size_t size, size_t alignment, wgpu::Buffer& buffer, uint64_t& offset)
{
	const size_t padded = (size + 3) & ~size_t(3);
	auto it = std::find_if(m_uploadPages.begin(), m_uploadPages.end(), [&](const SUploadPage& page)
	{
		const size_t begin = (page.data.size() + alignment - 1) & ~(alignment - 1);
		return begin <= page.capacity && padded <= page.capacity - begin;
	});
	if (it == m_uploadPages.end())
	{
		auto& pool = GetDeviceObjectFactory().GetCoreCommandList().m_freeUploadPages;
		if (!pool.empty() && pool.back().capacity >= padded)
		{
			m_uploadPages.emplace_back(std::move(pool.back()));
			pool.pop_back();
		}
		else
		{
			wgpu::BufferDescriptor desc{};
			desc.size = std::max<size_t>(512 * 1024, padded);
			desc.usage = wgpu::BufferUsage::CopySrc | wgpu::BufferUsage::CopyDst;
			m_uploadPages.push_back({ NativeDevice().CreateBuffer(&desc), {}, size_t(desc.size) });
		}
		it = m_uploadPages.end() - 1;
	}
	offset = (it->data.size() + alignment - 1) & ~(alignment - 1);
	it->data.resize(offset + padded);
	buffer = it->buffer;
	return it->data.data() + offset;
}

void CDeviceCommandListImpl::ReleaseLevelResources()
{
	ResetImpl();
	m_bindGroups.groups.clear();
	m_bindGroups.order.clear();
	m_bindings.clear();
	m_freeUploadPages.clear();
	m_uploadPages.clear();
}

void CDeviceCommandListImpl::Upload(const wgpu::Buffer& buffer, uint64_t offset, const void* data, size_t size)
{
	if (!m_sharedState.encoder)
	{
		WebGPU::CDevice::GetInstance().GetQueue().WriteBuffer(buffer, offset, data, size);
		return;
	}
	// Record each destination write between its dependent draws. Submit fills the source pages first.
	wgpu::Buffer staging;
	uint64_t begin;
	memcpy(AllocateUpload(size, 4, staging, begin), data, size);
	EndPass();
	GetEncoder().CopyBufferToBuffer(staging, begin, buffer, offset, size);
}

void CDeviceCommandListImpl::ResetImpl()
{
	Submit();
	m_sharedState = SWebGPUCommandState{};
}
void CDeviceCommandListImpl::LockToThreadImpl() { GetEncoder(); }
void CDeviceCommandListImpl::CloseImpl() { EndPass(); }
void CDeviceCommandListImpl::ClearStateImpl(bool) const {} // All native pass state is restored when encoding a draw.
void CDeviceCommandListImpl::SetProfilerMarker(const char* label) { m_sharedState.marker = label; }
void CDeviceCommandListImpl::BeginProfilerEvent(const char* label)
{
	m_sharedState.profilerScopes.emplace_back(label);
	SetProfilerMarker(label);
}
void CDeviceCommandListImpl::EndProfilerEvent(const char*)
{
	auto& scopes = m_sharedState.profilerScopes;
	if (!scopes.empty()) scopes.pop_back();
	SetProfilerMarker(scopes.empty() ? "" : scopes.back().c_str());
}

void CDeviceCommandListImpl::SetResourceSet(uint32 slot, const CDeviceResourceSet* set, uint32 mask)
{
	for (uint32 i = 0; i < eHWSC_Num; ++i)
	{
		if (!(mask & BIT(i))) continue;
		auto& stage = m_sharedState.stages[i];
		auto& entries = stage.slots[slot];
		entries.clear();
		if (set)
			for (const auto& binding : static_cast<const WebGPU::CResourceSet*>(set)->resources)
				if (binding.stages & BIT(i))
					entries.push_back(binding.entry);
		stage.dirty = true;
	}
}

void CDeviceCommandListImpl::SetResource(uint32 slot, uint32 mask, const wgpu::BindGroupEntry& entry)
{
	for (uint32 i = 0; i < eHWSC_Num; ++i)
	{
		if (!(mask & BIT(i))) continue;
		auto& stage = m_sharedState.stages[i];
		stage.slots[slot].assign(1, entry);
		stage.dirty = true;
	}
}

void CDeviceCommandListImpl::SetConstantBuffer(uint32 slot, const CConstantBuffer* buffer, uint32 binding, uint32 mask)
{
	buffer_size_t offset, size;
	auto* native = buffer ? buffer->GetD3D(&offset, &size) : nullptr;
	wgpu::BindGroupEntry entry{};
	entry.binding = binding;
	if (native)
	{
		entry.buffer = native->buffer;
		entry.offset = offset;
		entry.size = size;
	}
	SetResource(slot, mask, entry);
}

void CDeviceCommandListImpl::SetStorageBuffer(uint32 slot, const CDeviceBuffer* buffer, uint32 binding, uint32 mask, ResourceViewHandle handle)
{
	wgpu::BindGroupEntry entry{};
	entry.binding = 128 + binding;
	if (auto* view = buffer ? buffer->LookupSRV(handle) : nullptr)
	{
		entry.buffer = static_cast<WebGPU::CBuffer*>(view->resource.get())->buffer;
		entry.offset = view->offset;
		entry.size = view->size;
	}
	SetResource(slot, mask, entry);
}

bool CDeviceCommandListImpl::BindStage(EHWShaderClass shaderStage, const WebGPU::CShaderLibrary::SVariant& variant, uint32 group)
{
	auto& stage = m_sharedState.stages[shaderStage];
	if (stage.dirty || !stage.group)
	{
		m_bindings.clear();
		const bool compute = shaderStage == eHWSC_Compute;
		const auto graphicsPipeline = compute ? nullptr : m_sharedState.activePipeline.Get();
		const auto computePipeline = compute ? m_sharedState.computePSO->pipeline.Get() : nullptr;
		size_t hash = group;
		const auto combine = [&hash](size_t value) { hash ^= value + 0x9e3779b9 + (hash << 6) + (hash >> 2); };
		combine(reinterpret_cast<uintptr_t>(graphicsPipeline));
		combine(reinterpret_cast<uintptr_t>(computePipeline));
		for (const auto& binding : variant.bindings)
		{
			const wgpu::BindGroupEntry* bound = nullptr;
			for (const auto& slot : stage.slots)
			{
				auto it = std::find_if(slot.begin(), slot.end(), [&](const wgpu::BindGroupEntry& entry) { return entry.binding == binding.binding; });
				if (it != slot.end()) { bound = &*it; break; }
			}
			if (!bound || !(bound->buffer || bound->sampler || bound->textureView))
			{
				CryWarning(VALIDATOR_MODULE_RENDERER, VALIDATOR_WARNING, "WebGPU %s/%s: unbound %s at %u", variant.material.c_str(), variant.entry.c_str(), binding.resourceType.c_str(), binding.binding);
				return false;
			}
			const uint64 size = binding.resourceType == "UniformBuffer" ?
				std::min<uint64_t>(bound->size, WebGPU::CDevice::GetInstance().GetCapabilities().maxUniformBufferBindingSize) : bound->size;
			m_bindings.push_back({ bound, size });
			combine(bound->binding);
			combine(reinterpret_cast<uintptr_t>(bound->buffer.Get()));
			combine(reinterpret_cast<uintptr_t>(bound->textureView.Get()));
			combine(reinterpret_cast<uintptr_t>(bound->sampler.Get()));
			combine(bound->offset);
			combine(size);
		}
		stage.group = GetCachedBindGroup(compute, group, hash);
		stage.dirty = false;
	}
	if (!stage.group)
		return false;
	if (stage.group.Get() != stage.boundGroup.Get())
	{
		if (shaderStage == eHWSC_Compute) m_sharedState.computePass.SetBindGroup(group, stage.group);
		else m_sharedState.renderPass.SetBindGroup(group, stage.group);
		stage.boundGroup = stage.group;
	}
	return true;
}

wgpu::BindGroup CDeviceCommandListImpl::GetCachedBindGroup(bool compute, uint32 group, size_t hash)
{
	auto& cache = GetDeviceObjectFactory().GetCoreCommandList().m_bindGroups;
	auto it = cache.groups.find(hash);
	const bool found = it != cache.groups.end();
	if (!found)
	{
		constexpr size_t maxGroups = 4096;
		if (cache.groups.size() < maxGroups)
		{
			it = cache.groups.try_emplace(hash).first;
			it->second.lastUse = cache.order.insert(cache.order.end(), hash);
		}
		else
		{
			// Reuse the least recently bound group's storage once the cache is full.
			auto node = cache.groups.extract(cache.order.back());
			node.key() = hash;
			cache.order.back() = hash;
			it = cache.groups.insert(std::move(node)).position;
		}
	}
	auto& cached = it->second;
	cache.order.splice(cache.order.begin(), cache.order, cached.lastUse);
	const auto graphics = compute ? nullptr : m_sharedState.activePipeline.Get();
	const auto cs = compute ? m_sharedState.computePSO->pipeline.Get() : nullptr;
	if (found && cached.group && cached.index == group && cached.graphics.Get() == graphics &&
	    cached.compute.Get() == cs && cached.entries.size() == m_bindings.size() &&
	    std::equal(m_bindings.begin(), m_bindings.end(), cached.entries.begin(), [](const SBinding& a, const wgpu::BindGroupEntry& b)
		{
			const auto& e = *a.entry;
			return e.binding == b.binding && e.buffer.Get() == b.buffer.Get() && e.textureView.Get() == b.textureView.Get() &&
				e.sampler.Get() == b.sampler.Get() && e.offset == b.offset && a.size == b.size;
		}))
		return cached.group;
	cached.graphics = compute ? nullptr : m_sharedState.activePipeline;
	cached.compute = compute ? m_sharedState.computePSO->pipeline : nullptr;
	cached.index = group;
	cached.entries.clear();
	for (const auto& binding : m_bindings)
	{
		cached.entries.push_back(*binding.entry);
		cached.entries.back().size = binding.size;
	}
	wgpu::BindGroupDescriptor desc{};
	desc.layout = compute ? cached.compute.GetBindGroupLayout(group) : cached.graphics.GetBindGroupLayout(group);
	desc.entryCount = cached.entries.size();
	desc.entries = cached.entries.data();
	cached.group = NativeDevice().CreateBindGroup(&desc);
	return cached.group;
}

bool CDeviceCommandListImpl::BeginGraphics()
{
	auto& state = m_sharedState;
	if (state.renderPass) return true;
	const auto* targets = state.targets;
	if (!targets) return false;
	EndPass();
	std::array<wgpu::RenderPassColorAttachment, CDeviceRenderPassDesc::MaxRendertargetCount> colors{};
	WebGPU::CResourceView* extentView = targets->m_pDepthStencilView;
	for (int i = 0; i < targets->m_RenderTargetCount; ++i)
	{
		auto* view = targets->m_RenderTargetViews[i];
		if (!view) continue;
		extentView = view;
		colors[i].view = view->textureView;
		colors[i].loadOp = wgpu::LoadOp::Load;
		colors[i].storeOp = wgpu::StoreOp::Store;
	}
	if (!extentView) return false;
	const auto& texture = static_cast<WebGPU::CTexture*>(extentView->resource.get())->texture;
	state.width = std::max(1u, texture.GetWidth() >> extentView->mip);
	state.height = std::max(1u, texture.GetHeight() >> extentView->mip);
	wgpu::RenderPassDescriptor desc{};
	desc.label = state.marker.c_str();
	desc.colorAttachmentCount = targets->m_RenderTargetCount;
	desc.colorAttachments = colors.data();
	wgpu::RenderPassDepthStencilAttachment depth{};
	if (auto* view = targets->m_pDepthStencilView)
	{
		depth.view = view->textureView;
		depth.depthLoadOp = wgpu::LoadOp::Load;
		depth.depthStoreOp = wgpu::StoreOp::Store;
		depth.depthClearValue = 0.0f;
		if (HasStencil(view->format))
		{
			depth.stencilLoadOp = wgpu::LoadOp::Load;
			depth.stencilStoreOp = wgpu::StoreOp::Store;
		}
		desc.depthStencilAttachment = &depth;
	}
	if (state.query) desc.occlusionQuerySet = state.query->queries;
	state.renderPass = GetEncoder().BeginRenderPass(&desc);
	return bool(state.renderPass);
}

bool CDeviceCommandListImpl::PrepareDraw()
{
	auto& s = m_sharedState;
	const auto* pso = s.graphicsPSO;
	if (!pso || !pso->IsValid() || !BeginGraphics()) return false;
	auto& pass = s.renderPass;
	const auto pipeline = pso->GetPipeline(s.depthBias, s.slopeBias, s.biasClamp, s.indexFormat);
	if (!pipeline) return false;
	if (pipeline.Get() != s.activePipeline.Get())
	{
		s.activePipeline = pipeline;
		s.stages[eHWSC_Vertex].dirty = s.stages[eHWSC_Pixel].dirty = true;
	}
	if (pipeline.Get() != s.passGraphicsPipeline.Get())
	{
		pass.SetPipeline(pipeline);
		s.passGraphicsPipeline = pipeline;
	}
	const bool psResources = pso->ps && !pso->ps->bindings.empty();
	if ((!pso->vs->bindings.empty() || psResources) && !BindStage(eHWSC_Vertex, *pso->vs, 0)) return false;
	if (psResources && !BindStage(eHWSC_Pixel, *pso->ps, 1)) return false;
	for (size_t i = 0; i < pso->vertexSlots.size(); ++i)
	{
		const auto& stream = s.streams[pso->vertexSlots[i]];
		if (!stream.buffer) return false;
		auto& bound = s.boundStreams[i];
		if (bound.buffer.Get() != stream.buffer.Get() || bound.offset != stream.offset)
		{
			pass.SetVertexBuffer(i, stream.buffer, stream.offset);
			bound = stream;
		}
	}
	if (s.indices.buffer && (s.boundIndices.buffer.Get() != s.indices.buffer.Get() ||
	                         s.boundIndices.offset != s.indices.offset || s.boundIndexFormat != s.indexFormat))
	{
		pass.SetIndexBuffer(s.indices.buffer, s.indexFormat, s.indices.offset);
		s.boundIndices = s.indices;
		s.boundIndexFormat = s.indexFormat;
	}
	if (s.hasViewport && s.viewportDirty)
	{
		const auto& vp = s.viewport;
		pass.SetViewport(vp.TopLeftX, vp.TopLeftY, vp.Width, vp.Height, vp.MinDepth, vp.MaxDepth);
		s.viewportDirty = false;
	}
	if (s.hasScissor && s.scissorDirty)
	{
		const auto& r = s.scissor;
		const uint32 x = clamp_tpl<int>(r.left, 0, s.width), y = clamp_tpl<int>(r.top, 0, s.height);
		const uint32 w = clamp_tpl<int>(r.right, x, s.width) - x, h = clamp_tpl<int>(r.bottom, y, s.height) - y;
		pass.SetScissorRect(x, y, w, h);
		s.scissorDirty = false;
	}
	if (s.stencilDirty)
	{
		pass.SetStencilReference(s.stencil);
		s.stencilDirty = false;
	}
	return true;
}

void CDeviceGraphicsCommandInterfaceImpl::BeginRenderPassImpl(const CDeviceRenderPass& pass, const D3DRectangle& area)
{
	EndPass();
	m_sharedState.targets = &pass;
	m_sharedState.scissor = area;
	m_sharedState.hasScissor = true;
	m_sharedState.scissorDirty = true;
}
void CDeviceGraphicsCommandInterfaceImpl::EndRenderPassImpl(const CDeviceRenderPass&) { EndPass(); m_sharedState.targets = nullptr; }
void CDeviceGraphicsCommandInterfaceImpl::SetViewportsImpl(uint32 count, const D3DViewPort* values)
{
	m_sharedState.hasViewport = count != 0;
	m_sharedState.viewportDirty = true;
	if (count) m_sharedState.viewport = values[0];
}
void CDeviceGraphicsCommandInterfaceImpl::SetScissorRectsImpl(uint32 count, const D3DRectangle* values)
{
	m_sharedState.hasScissor = count != 0;
	m_sharedState.scissorDirty = true;
	if (count) m_sharedState.scissor = values[0];
}
void CDeviceGraphicsCommandInterfaceImpl::SetPipelineStateImpl(const CDeviceGraphicsPSO* pso)
{
	m_sharedState.graphicsPSO = static_cast<const WebGPU::CGraphicsPSO*>(pso);
	m_sharedState.stages[eHWSC_Vertex].dirty = m_sharedState.stages[eHWSC_Pixel].dirty = true;
}
void CDeviceComputeCommandInterfaceImpl::SetPipelineStateImpl(const CDeviceComputePSO* pso)
{
	m_sharedState.computePSO = static_cast<const WebGPU::CComputePSO*>(pso);
	m_sharedState.stages[eHWSC_Compute].dirty = true;
}
void CDeviceGraphicsCommandInterfaceImpl::SetResourceLayoutImpl(const CDeviceResourceLayout*)
{
	m_sharedState.stages[eHWSC_Vertex] = {};
	m_sharedState.stages[eHWSC_Pixel] = {};
}
void CDeviceComputeCommandInterfaceImpl::SetResourceLayoutImpl(const CDeviceResourceLayout*) { m_sharedState.stages[eHWSC_Compute] = {}; }
void CDeviceGraphicsCommandInterfaceImpl::SetResourcesImpl(uint32 slot, const CDeviceResourceSet* set) { SetResourceSet(slot, set, EShaderStage_Vertex | EShaderStage_Pixel); }
void CDeviceComputeCommandInterfaceImpl::SetResourcesImpl(uint32 slot, const CDeviceResourceSet* set) { SetResourceSet(slot, set, EShaderStage_Compute); }
void CDeviceGraphicsCommandInterfaceImpl::SetInlineConstantBufferImpl(uint32 slot, const CConstantBuffer* buffer, EConstantBufferShaderSlot reg, EHWShaderClass stage) { SetConstantBuffer(slot, buffer, reg, BIT(stage)); }
void CDeviceGraphicsCommandInterfaceImpl::SetInlineConstantBufferImpl(uint32 slot, const CConstantBuffer* buffer, EConstantBufferShaderSlot reg, EShaderStage stages) { SetConstantBuffer(slot, buffer, reg, stages); }
void CDeviceComputeCommandInterfaceImpl::SetInlineConstantBufferImpl(uint32 slot, const CConstantBuffer* buffer, EConstantBufferShaderSlot reg) { SetConstantBuffer(slot, buffer, reg, EShaderStage_Compute); }
void CDeviceGraphicsCommandInterfaceImpl::SetInlineShaderResourceImpl(uint32 slot, const CDeviceBuffer* buffer, EShaderResourceShaderSlot reg, EHWShaderClass stage, ResourceViewHandle view) { SetStorageBuffer(slot, buffer, reg, BIT(stage), view); }
void CDeviceGraphicsCommandInterfaceImpl::SetInlineShaderResourceImpl(uint32 slot, const CDeviceBuffer* buffer, EShaderResourceShaderSlot reg, EShaderStage stages, ResourceViewHandle view) { SetStorageBuffer(slot, buffer, reg, stages, view); }
void CDeviceComputeCommandInterfaceImpl::SetInlineShaderResourceImpl(uint32 slot, const CDeviceBuffer* buffer, EShaderResourceShaderSlot reg, ResourceViewHandle view) { SetStorageBuffer(slot, buffer, reg, EShaderStage_Compute, view); }
void CDeviceGraphicsCommandInterfaceImpl::SetVertexBuffersImpl(uint32 count, uint32, const CDeviceInputStream* streams)
{
	for (uint32 i = 0; i < count; ++i)
	{
		buffer_size_t offset;
		auto* buffer = gcpRendD3D->m_DevBufMan.GetD3D(streams[i].hStream, &offset);
		if (streams[i].nSlot < m_sharedState.streams.size() && buffer)
			m_sharedState.streams[streams[i].nSlot] = {buffer->buffer, offset};
	}
}
void CDeviceGraphicsCommandInterfaceImpl::SetIndexBufferImpl(const CDeviceInputStream* stream)
{
	buffer_size_t offset;
	auto* buffer = gcpRendD3D->m_DevBufMan.GetD3D(stream->hStream, &offset);
	m_sharedState.indices = buffer ? SWebGPUStream{buffer->buffer, offset} : SWebGPUStream{};
#if defined(SUPPORT_FLEXIBLE_INDEXBUFFER)
	m_sharedState.indexFormat = stream->nStride == DXGI_FORMAT_R32_UINT ? wgpu::IndexFormat::Uint32 : wgpu::IndexFormat::Uint16;
#endif
}

void CDeviceGraphicsCommandInterfaceImpl::SetStencilRefImpl(uint8 value)
{
	if (m_sharedState.stencil != value)
	{
		m_sharedState.stencil = value;
		m_sharedState.stencilDirty = true;
	}
}
void CDeviceGraphicsCommandInterfaceImpl::SetDepthBiasImpl(float bias, float slope, float clamp)
{
	m_sharedState.depthBias = bias;
	m_sharedState.slopeBias = slope;
	m_sharedState.biasClamp = clamp;
}
void CDeviceGraphicsCommandInterfaceImpl::DrawImpl(uint32 n, uint32 instances, uint32 first, uint32 firstInstance)
{
	if (n && instances && PrepareDraw()) m_sharedState.renderPass.Draw(n, instances, first, firstInstance);
}
void CDeviceGraphicsCommandInterfaceImpl::DrawIndexedImpl(uint32 n, uint32 instances, uint32 first, int base, uint32 firstInstance)
{
	if (n && instances && m_sharedState.indices.buffer && PrepareDraw()) m_sharedState.renderPass.DrawIndexed(n, instances, first, base, firstInstance);
}
void CDeviceComputeCommandInterfaceImpl::DispatchImpl(uint32 x, uint32 y, uint32 z)
{
	auto& s = m_sharedState;
	if (!s.computePSO || !x || !y || !z) return;
	if (!s.computePass)
	{
		EndPass();
		wgpu::ComputePassDescriptor desc{};
		desc.label = s.marker.c_str();
		s.computePass = GetEncoder().BeginComputePass(&desc);
	}
	if (s.computePSO->pipeline.Get() != s.passComputePipeline.Get())
	{
		s.computePass.SetPipeline(s.computePSO->pipeline);
		s.passComputePipeline = s.computePSO->pipeline;
	}
	if (s.computePSO->cs->bindings.empty() || BindStage(eHWSC_Compute, *s.computePSO->cs, 0))
		s.computePass.DispatchWorkgroups(x, y, z);
}

void CDeviceGraphicsCommandInterfaceImpl::BeginOcclusionQueryImpl(D3DOcclusionQuery* query)
{
	EndPass();
	m_sharedState.query = query;
	query->ready = false;
	++query->generation;
	if (BeginGraphics()) m_sharedState.renderPass.BeginOcclusionQuery(0);
}
void CDeviceGraphicsCommandInterfaceImpl::EndOcclusionQueryImpl(D3DOcclusionQuery* query)
{
	if (m_sharedState.query != query || !m_sharedState.renderPass) return;
	m_sharedState.renderPass.EndOcclusionQuery();
	EndPass();
	m_sharedState.query = nullptr;
	wgpu::BufferDescriptor desc{};
	desc.size = sizeof(uint64);
	desc.usage = wgpu::BufferUsage::QueryResolve | wgpu::BufferUsage::CopySrc;
	auto resolve = NativeDevice().CreateBuffer(&desc);
	desc.usage = wgpu::BufferUsage::CopyDst | wgpu::BufferUsage::MapRead;
	auto result = NativeDevice().CreateBuffer(&desc);
	GetEncoder().ResolveQuerySet(query->queries, 0, 1, resolve, 0);
	GetEncoder().CopyBufferToBuffer(resolve, 0, result, 0, desc.size);
	Submit();
	_smart_ptr<D3DOcclusionQuery> owner = query;
	const uint32 generation = query->generation;
	result.MapAsync(wgpu::MapMode::Read, 0, desc.size, wgpu::CallbackMode::AllowSpontaneous,
		[owner, result, generation](wgpu::MapAsyncStatus status, wgpu::StringView)
		{
			if (status != wgpu::MapAsyncStatus::Success) return;
			if (owner->generation == generation)
			{
				memcpy(&owner->samples, result.GetConstMappedRange(), sizeof(owner->samples));
				owner->ready = true;
			}
			result.Unmap();
		});
}

// WebGPU derives usage transitions from the resources actually referenced by each pass.
void CDeviceGraphicsCommandInterfaceImpl::PrepareUAVsForUseImpl(uint32, CDeviceBuffer**, bool) const {}
void CDeviceGraphicsCommandInterfaceImpl::PrepareRenderPassForUseImpl(CDeviceRenderPass&) const {}
void CDeviceGraphicsCommandInterfaceImpl::PrepareResourceForUseImpl(uint32, CTexture*, const ResourceViewHandle, EShaderStage) const {}
void CDeviceGraphicsCommandInterfaceImpl::PrepareResourcesForUseImpl(uint32, CDeviceResourceSet*) const {}
void CDeviceGraphicsCommandInterfaceImpl::PrepareInlineConstantBufferForUseImpl(uint32, CConstantBuffer*, EConstantBufferShaderSlot, EHWShaderClass) const {}
void CDeviceGraphicsCommandInterfaceImpl::PrepareInlineConstantBufferForUseImpl(uint32, CConstantBuffer*, EConstantBufferShaderSlot, EShaderStage) const {}
void CDeviceGraphicsCommandInterfaceImpl::PrepareInlineShaderResourceForUseImpl(uint32, CDeviceBuffer*, EShaderResourceShaderSlot, EHWShaderClass) const {}
void CDeviceGraphicsCommandInterfaceImpl::PrepareInlineShaderResourceForUseImpl(uint32, CDeviceBuffer*, EShaderResourceShaderSlot, EShaderStage) const {}
void CDeviceGraphicsCommandInterfaceImpl::PrepareVertexBuffersForUseImpl(uint32, uint32, const CDeviceInputStream*) const {}
void CDeviceGraphicsCommandInterfaceImpl::PrepareIndexBufferForUseImpl(const CDeviceInputStream*) const {}
void CDeviceGraphicsCommandInterfaceImpl::BeginResourceTransitionsImpl(uint32, CTexture**, EResourceTransitionType) {}
void CDeviceComputeCommandInterfaceImpl::PrepareUAVsForUseImpl(uint32, CDeviceBuffer**) const {}
void CDeviceComputeCommandInterfaceImpl::PrepareResourcesForUseImpl(uint32, CDeviceResourceSet*) const {}
void CDeviceComputeCommandInterfaceImpl::PrepareInlineConstantBufferForUseImpl(uint32, CConstantBuffer*, EConstantBufferShaderSlot) const {}
void CDeviceComputeCommandInterfaceImpl::PrepareInlineShaderResourceForUseImpl(uint32, CDeviceBuffer*, EShaderResourceShaderSlot) const {}
