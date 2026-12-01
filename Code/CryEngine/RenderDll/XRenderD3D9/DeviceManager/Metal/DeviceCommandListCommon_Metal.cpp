// Copyright 2016-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "DevicePipeline_Metal.h"

namespace
{
constexpr uint32 GraphicsStages = EShaderStage_Vertex | EShaderStage_Pixel;
}

MTL::CommandBuffer* CDeviceCommandListImpl::GetCommandBuffer()
{
	auto* pCommand = m_commandList.GetMetalCommandBuffer();
	if (!pCommand && m_commandList.Begin(NCryMetal::CDevice::GetInstance()))
		pCommand = m_commandList.GetMetalCommandBuffer();
	return pCommand;
}

void CDeviceCommandListImpl::EndPass()
{
	m_commandList.EndRenderPass();
	m_sharedState.pRenderEncoder = nullptr;
	m_sharedState.graphicsStateDirty = true;
	if (m_sharedState.pComputeEncoder)
	{
		m_sharedState.pComputeEncoder->endEncoding();
		m_sharedState.pComputeEncoder.reset();
	}
	EndBlit();
	m_boundShaders.fill(nullptr);
}

NS::SharedPtr<MTL::CommandBuffer> CDeviceCommandListImpl::Submit(const MTL::Drawable* pDrawable)
{
	EndPass();
	auto* pCommand = pDrawable ? GetCommandBuffer() : m_commandList.GetMetalCommandBuffer();
	if (!pCommand)
		return {};
	if (!m_queries.empty())
	{
		pCommand->addCompletedHandler([queries = std::move(m_queries)](MTL::CommandBuffer* pCompleted)
		{
			const bool bComplete = pCompleted->status() == MTL::CommandBufferStatusCompleted;
			for (const auto& query : queries)
				query->available.store(bComplete, std::memory_order_release);
		});
		m_queries.clear();
	}
	return m_commandList.Submit(pDrawable);
}

MTL::BlitCommandEncoder* CDeviceCommandListImpl::BeginBlit()
{
	if (m_pBlitEncoder)
		return m_pBlitEncoder.get();
	EndPass();
	if (auto* pCommand = GetCommandBuffer())
	{
		auto pool = NS::TransferPtr(NS::AutoreleasePool::alloc()->init());
		m_pBlitEncoder = NS::RetainPtr(pCommand->blitCommandEncoder());
	}
	return m_pBlitEncoder.get();
}

void CDeviceCommandListImpl::EndBlit()
{
	if (m_pBlitEncoder)
	{
		m_pBlitEncoder->endEncoding();
		m_pBlitEncoder.reset();
	}
}

void CDeviceCommandListImpl::Upload(MTL::Buffer* pBuffer, NS::UInteger offset, const void* pData, NS::UInteger size)
{
	if (!pBuffer || !pData || !size || offset > pBuffer->length() || size > pBuffer->length() - offset)
		return;
	auto* pDevice = NCryMetal::CDevice::GetInstance().GetMetalDevice();
	auto staging = NS::TransferPtr(pDevice->newBuffer(pData, size, MTL::ResourceStorageModeShared | MTL::ResourceCPUCacheModeWriteCombined));
	if (staging)
		if (auto* pBlit = BeginBlit())
			pBlit->copyFromBuffer(staging.get(), 0, pBuffer, offset, size);
}

void CDeviceCommandListImpl::ResetImpl()
{
	// Reset the cached bindings while keeping work already recorded for submission.
	EndPass();
	m_sharedState = {};
	ClearBindings(~0u);
}

void CDeviceCommandListImpl::LockToThreadImpl() {}
void CDeviceCommandListImpl::CloseImpl() { EndPass(); }
void CDeviceCommandListImpl::ClearStateImpl(bool) const {}

void CDeviceCommandListImpl::SetProfilerMarker(const char* label)
{
	if (m_sharedState.pRenderEncoder && label)
	{
		auto pool = NS::TransferPtr(NS::AutoreleasePool::alloc()->init());
		m_sharedState.pRenderEncoder->insertDebugSignpost(NS::String::string(label, NS::UTF8StringEncoding));
	}
}

void CDeviceCommandListImpl::BeginProfilerEvent(const char* label) { SetProfilerMarker(label); }
void CDeviceCommandListImpl::EndProfilerEvent(const char*) {}

void CDeviceCommandListImpl::ClearBindings(uint32 stages)
{
	for (uint32 i = 0; i < eHWSC_Num; ++i)
	{
		if (!(stages & BIT(i)))
			continue;
		for (auto& slot : m_bindings[i])
			slot.clear();
		m_boundShaders[i] = nullptr;
	}
}

void CDeviceCommandListImpl::SetResources(uint32 slot, const CDeviceResourceSet* pResources, uint32 stages)
{
	if (slot >= EResourceLayoutSlot_Num)
		return;
	const auto* pSet = static_cast<const NCryMetal::CResourceSet*>(pResources);
	for (uint32 i = 0; i < eHWSC_Num; ++i)
	{
		if (!(stages & BIT(i)))
			continue;
		auto& values = m_bindings[i][slot];
		values.clear();
		if (pSet)
			for (const auto& binding : pSet->resources)
				if (binding.stages & BIT(i))
					values.push_back(binding);
		m_boundShaders[i] = nullptr;
	}
}

void CDeviceCommandListImpl::SetBinding(uint32 slot, const NCryMetal::SResourceBinding& binding, uint32 stages)
{
	if (slot >= EResourceLayoutSlot_Num)
		return;
	for (uint32 i = 0; i < eHWSC_Num; ++i)
	{
		if (!(stages & BIT(i)))
			continue;
		m_bindings[i][slot].assign(1, binding);
		m_boundShaders[i] = nullptr;
	}
}

void CDeviceCommandListImpl::SetConstantBuffer(uint32 slot, const CConstantBuffer* pBuffer, uint32 shaderRegister, uint32 stages)
{
	NCryMetal::SResourceBinding binding;
	binding.shaderRegister = shaderRegister;
	buffer_size_t offset, size;
	if (auto* pNative = pBuffer ? pBuffer->GetD3D(&offset, &size) : nullptr)
	{
		binding.buffer = pNative->buffer;
		binding.offset = offset;
	}
	SetBinding(slot, binding, stages);
}

void CDeviceCommandListImpl::SetStorageBuffer(uint32 slot, const CDeviceBuffer* pBuffer, uint32 shaderRegister, uint32 stages, ResourceViewHandle view)
{
	NCryMetal::SResourceBinding binding;
	binding.shaderRegister = shaderRegister + 128;
	if (auto* pView = pBuffer ? pBuffer->LookupSRV(view) : nullptr)
	{
		binding.buffer = static_cast<NCryMetal::CBuffer*>(pView->resource.get())->buffer;
		binding.texture = pView->texture;
		binding.offset = pView->offset;
	}
	SetBinding(slot, binding, stages);
}

template<class Encoder>
bool CDeviceCommandListImpl::BindStage(Encoder* pEncoder, EHWShaderClass stage, const NCryMetal::CShaderLibrary::SVariant& shader)
{
	if (m_boundShaders[stage] == &shader)
		return true;
	for (const auto& location : shader.bindings)
	{
		const NCryMetal::SResourceBinding* pBinding = nullptr;
		for (const auto& slot : m_bindings[stage])
		{
			auto found = std::find_if(slot.begin(), slot.end(), [&location](const auto& item)
			{
				return item.shaderRegister == location.shaderRegister;
			});
			if (found != slot.end())
				pBinding = &*found;
		}
		if (!pBinding)
			return false;
		const auto index = location.metalIndex;
		using Type = NCryMetal::CShaderLibrary::EResourceType;
		if (location.type == Type::Buffer && pBinding->buffer)
		{
			if constexpr (std::is_same_v<Encoder, MTL::ComputeCommandEncoder>)
				pEncoder->setBuffer(pBinding->buffer.get(), pBinding->offset, index);
			else if (stage == eHWSC_Vertex)
				pEncoder->setVertexBuffer(pBinding->buffer.get(), pBinding->offset, index);
			else
				pEncoder->setFragmentBuffer(pBinding->buffer.get(), pBinding->offset, index);
		}
		else if (location.type == Type::Texture && pBinding->texture)
		{
			if constexpr (std::is_same_v<Encoder, MTL::ComputeCommandEncoder>)
				pEncoder->setTexture(pBinding->texture.get(), index);
			else if (stage == eHWSC_Vertex)
				pEncoder->setVertexTexture(pBinding->texture.get(), index);
			else
				pEncoder->setFragmentTexture(pBinding->texture.get(), index);
		}
		else if (location.type == Type::Sampler && pBinding->sampler)
		{
			if constexpr (std::is_same_v<Encoder, MTL::ComputeCommandEncoder>)
				pEncoder->setSamplerState(pBinding->sampler.get(), index);
			else if (stage == eHWSC_Vertex)
				pEncoder->setVertexSamplerState(pBinding->sampler.get(), index);
			else
				pEncoder->setFragmentSamplerState(pBinding->sampler.get(), index);
		}
		else
			return false;
	}
	m_boundShaders[stage] = &shader;
	return true;
}

bool CDeviceCommandListImpl::BeginGraphics()
{
	if (m_sharedState.pRenderEncoder)
		return true;
	const auto* pPass = m_sharedState.pPass;
	if (!pPass || !pPass->IsValid())
		return false;
	EndPass();
	if (!GetCommandBuffer())
		return false;

	auto pool = NS::TransferPtr(NS::AutoreleasePool::alloc()->init());
	auto* pDesc = MTL::RenderPassDescriptor::renderPassDescriptor();
	for (int i = 0; i < pPass->m_RenderTargetCount; ++i)
	{
		if (auto* pView = pPass->m_RenderTargetViews[i])
		{
			auto* pColor = pDesc->colorAttachments()->object(i);
			pColor->setTexture(pView->texture.get());
			pColor->setLoadAction(MTL::LoadActionLoad);
			pColor->setStoreAction(MTL::StoreActionStore);
		}
	}
	if (auto* pView = pPass->m_pDepthStencilView)
	{
		auto* pDepth = pDesc->depthAttachment();
		pDepth->setTexture(pView->texture.get());
		pDepth->setLoadAction(MTL::LoadActionLoad);
		pDepth->setStoreAction(MTL::StoreActionStore);
		if (pView->texture->pixelFormat() == MTL::PixelFormatDepth32Float_Stencil8)
		{
			auto* pStencil = pDesc->stencilAttachment();
			pStencil->setTexture(pView->texture.get());
			pStencil->setLoadAction(MTL::LoadActionLoad);
			pStencil->setStoreAction(MTL::StoreActionStore);
		}
	}
	if (auto* pQuery = m_sharedState.pQuery)
		pDesc->setVisibilityResultBuffer(pQuery->visibility.get());
	auto* pEncoder = m_commandList.BeginRenderPass(pDesc);
	m_sharedState.pRenderEncoder = pEncoder;
	if (pEncoder && m_sharedState.pQuery)
		pEncoder->setVisibilityResultMode(MTL::VisibilityResultModeCounting, 0);
	return pEncoder != nullptr;
}

bool CDeviceCommandListImpl::PrepareDraw()
{
	const auto* pPipeline = m_sharedState.pGraphicsPipeline;
	if (!pPipeline || !pPipeline->pipeline || !BeginGraphics())
		return false;
	auto* pEncoder = m_sharedState.pRenderEncoder;
	if (m_sharedState.graphicsStateDirty)
	{
		pEncoder->setRenderPipelineState(pPipeline->pipeline.get());
		if (pPipeline->depthStencil)
			pEncoder->setDepthStencilState(pPipeline->depthStencil.get());
		pEncoder->setCullMode(pPipeline->cullMode);
		pEncoder->setFrontFacingWinding(pPipeline->winding);
		pEncoder->setDepthClipMode(pPipeline->depthClip);
		pEncoder->setTriangleFillMode(pPipeline->fillMode);
		pEncoder->setStencilReferenceValue(m_sharedState.stencil);
		pEncoder->setDepthBias(m_sharedState.dynamicDepthBias ? m_sharedState.depthBias : pPipeline->depthBias,
			m_sharedState.dynamicDepthBias ? m_sharedState.slopeBias : pPipeline->slopeBias,
			m_sharedState.dynamicDepthBias ? m_sharedState.biasClamp : pPipeline->biasClamp);
		if (m_sharedState.hasViewport)
		{
			const auto& v = m_sharedState.viewport;
			pEncoder->setViewport(MTL::Viewport{ v.TopLeftX, v.TopLeftY, v.Width, v.Height, v.MinDepth, v.MaxDepth });
		}
		if (m_sharedState.hasScissor)
		{
			const auto& r = m_sharedState.scissor;
			const auto left = std::max<LONG>(r.left, 0);
			const auto top = std::max<LONG>(r.top, 0);
			pEncoder->setScissorRect(MTL::ScissorRect{
				static_cast<NS::UInteger>(left), static_cast<NS::UInteger>(top),
				static_cast<NS::UInteger>(std::max<LONG>(0, r.right - left)), static_cast<NS::UInteger>(std::max<LONG>(0, r.bottom - top))
			});
		}
		for (size_t i = 0; i < pPipeline->vertexSlots.size(); ++i)
		{
			const auto& stream = m_sharedState.vertices[pPipeline->vertexSlots[i]];
			if (!stream.pBuffer)
				return false;
			pEncoder->setVertexBuffer(stream.pBuffer, stream.offset, NCryMetal::FirstVertexBufferIndex + i);
		}
		m_sharedState.graphicsStateDirty = false;
	}
	return BindStage(pEncoder, eHWSC_Vertex, *pPipeline->pVertex)
		&& (!pPipeline->pPixel || BindStage(pEncoder, eHWSC_Pixel, *pPipeline->pPixel));
}

void CDeviceGraphicsCommandInterfaceImpl::BeginRenderPassImpl(const CDeviceRenderPass& pass, const D3DRectangle& area)
{
	EndPass();
	m_sharedState.pPass = &pass;
	m_sharedState.scissor = area;
	m_sharedState.hasScissor = true;
}

void CDeviceGraphicsCommandInterfaceImpl::EndRenderPassImpl(const CDeviceRenderPass&)
{
	EndPass();
	m_sharedState.pPass = nullptr;
}

void CDeviceGraphicsCommandInterfaceImpl::SetViewportsImpl(uint32 count, const D3DViewPort* pViewport)
{
	m_sharedState.graphicsStateDirty = true;
	m_sharedState.hasViewport = count != 0;
	if (count)
		m_sharedState.viewport = pViewport[0];
}

void CDeviceGraphicsCommandInterfaceImpl::SetScissorRectsImpl(uint32 count, const D3DRectangle* pRects)
{
	m_sharedState.graphicsStateDirty = true;
	m_sharedState.hasScissor = count != 0;
	if (count)
		m_sharedState.scissor = pRects[0];
}

void CDeviceGraphicsCommandInterfaceImpl::SetPipelineStateImpl(const CDeviceGraphicsPSO* pso)
{
	m_sharedState.graphicsStateDirty = true;
	m_sharedState.pGraphicsPipeline = static_cast<const NCryMetal::CGraphicsPSO*>(pso);
	m_sharedState.dynamicDepthBias = false;
}

void CDeviceComputeCommandInterfaceImpl::SetPipelineStateImpl(const CDeviceComputePSO* pso)
{
	m_sharedState.pComputePipeline = static_cast<const NCryMetal::CComputePSO*>(pso);
}

void CDeviceGraphicsCommandInterfaceImpl::SetResourceLayoutImpl(const CDeviceResourceLayout*) { ClearBindings(GraphicsStages); }
void CDeviceComputeCommandInterfaceImpl::SetResourceLayoutImpl(const CDeviceResourceLayout*) { ClearBindings(EShaderStage_Compute); }
void CDeviceGraphicsCommandInterfaceImpl::SetResourcesImpl(uint32 slot, const CDeviceResourceSet* pSet) { SetResources(slot, pSet, GraphicsStages); }
void CDeviceComputeCommandInterfaceImpl::SetResourcesImpl(uint32 slot, const CDeviceResourceSet* pSet) { SetResources(slot, pSet, EShaderStage_Compute); }
void CDeviceGraphicsCommandInterfaceImpl::SetInlineConstantBufferImpl(uint32 slot, const CConstantBuffer* pBuffer, EConstantBufferShaderSlot reg, EHWShaderClass stage) { SetConstantBuffer(slot, pBuffer, reg, BIT(stage)); }
void CDeviceGraphicsCommandInterfaceImpl::SetInlineConstantBufferImpl(uint32 slot, const CConstantBuffer* pBuffer, EConstantBufferShaderSlot reg, EShaderStage stages) { SetConstantBuffer(slot, pBuffer, reg, stages); }
void CDeviceComputeCommandInterfaceImpl::SetInlineConstantBufferImpl(uint32 slot, const CConstantBuffer* pBuffer, EConstantBufferShaderSlot reg) { SetConstantBuffer(slot, pBuffer, reg, EShaderStage_Compute); }
void CDeviceGraphicsCommandInterfaceImpl::SetInlineShaderResourceImpl(uint32 slot, const CDeviceBuffer* pBuffer, EShaderResourceShaderSlot reg, EHWShaderClass stage, ResourceViewHandle view) { SetStorageBuffer(slot, pBuffer, reg, BIT(stage), view); }
void CDeviceGraphicsCommandInterfaceImpl::SetInlineShaderResourceImpl(uint32 slot, const CDeviceBuffer* pBuffer, EShaderResourceShaderSlot reg, EShaderStage stages, ResourceViewHandle view) { SetStorageBuffer(slot, pBuffer, reg, stages, view); }
void CDeviceComputeCommandInterfaceImpl::SetInlineShaderResourceImpl(uint32 slot, const CDeviceBuffer* pBuffer, EShaderResourceShaderSlot reg, ResourceViewHandle view) { SetStorageBuffer(slot, pBuffer, reg, EShaderStage_Compute, view); }

void CDeviceGraphicsCommandInterfaceImpl::SetVertexBuffersImpl(uint32 count, uint32, const CDeviceInputStream* pStreams)
{
	m_sharedState.graphicsStateDirty = true;
	for (uint32 i = 0; i < count; ++i)
	{
		buffer_size_t offset;
		auto* pBuffer = gcpRendD3D->m_DevBufMan.GetD3D(pStreams[i].hStream, &offset);
		if (pStreams[i].nSlot < m_sharedState.vertices.size())
			m_sharedState.vertices[pStreams[i].nSlot] = pBuffer ? SMetalVertexStream{ pBuffer->buffer.get(), offset } : SMetalVertexStream{};
	}
}

void CDeviceGraphicsCommandInterfaceImpl::SetIndexBufferImpl(const CDeviceInputStream* pStream)
{
	buffer_size_t offset;
	auto* pBuffer = gcpRendD3D->m_DevBufMan.GetD3D(pStream->hStream, &offset);
	m_sharedState.indices = pBuffer ? SMetalVertexStream{ pBuffer->buffer.get(), offset } : SMetalVertexStream{};
#if defined(SUPPORT_FLEXIBLE_INDEXBUFFER)
	m_sharedState.indexType = pStream->nStride == DXGI_FORMAT_R32_UINT ? MTL::IndexTypeUInt32 : MTL::IndexTypeUInt16;
#endif
}

void CDeviceGraphicsCommandInterfaceImpl::SetStencilRefImpl(uint8 value)
{
	m_sharedState.graphicsStateDirty |= m_sharedState.stencil != value;
	m_sharedState.stencil = value;
}
void CDeviceGraphicsCommandInterfaceImpl::SetDepthBiasImpl(float bias, float slope, float clamp)
{
	m_sharedState.depthBias = bias;
	m_sharedState.slopeBias = slope;
	m_sharedState.biasClamp = clamp;
	m_sharedState.dynamicDepthBias = true;
	m_sharedState.graphicsStateDirty = true;
}

void CDeviceGraphicsCommandInterfaceImpl::DrawImpl(uint32 count, uint32 instances, uint32 first, uint32 firstInstance)
{
	if (count && instances && PrepareDraw())
		m_sharedState.pRenderEncoder->drawPrimitives(m_sharedState.pGraphicsPipeline->topology, first, count, instances, firstInstance);
}

void CDeviceGraphicsCommandInterfaceImpl::DrawIndexedImpl(uint32 count, uint32 instances, uint32 first, int base, uint32 firstInstance)
{
	const auto& stream = m_sharedState.indices;
	if (count && instances && stream.pBuffer && PrepareDraw())
	{
		const NS::UInteger indexSize = m_sharedState.indexType == MTL::IndexTypeUInt16 ? 2 : 4;
		m_sharedState.pRenderEncoder->drawIndexedPrimitives(m_sharedState.pGraphicsPipeline->topology, count,
			m_sharedState.indexType, stream.pBuffer, stream.offset + first * indexSize, instances, base, firstInstance);
	}
}

void CDeviceComputeCommandInterfaceImpl::DispatchImpl(uint32 x, uint32 y, uint32 z)
{
	const auto* pPipeline = m_sharedState.pComputePipeline;
	if (!pPipeline || !pPipeline->pipeline || !x || !y || !z)
		return;
	if (!m_sharedState.pComputeEncoder)
	{
		EndPass();
		if (auto* pCommand = GetCommandBuffer())
		{
			auto pool = NS::TransferPtr(NS::AutoreleasePool::alloc()->init());
			m_sharedState.pComputeEncoder = NS::RetainPtr(pCommand->computeCommandEncoder());
		}
	}
	auto* pEncoder = m_sharedState.pComputeEncoder.get();
	if (!pEncoder || !BindStage(pEncoder, eHWSC_Compute, *pPipeline->pCompute))
		return;
	pEncoder->setComputePipelineState(pPipeline->pipeline.get());
	pEncoder->dispatchThreadgroups(MTL::Size(x, y, z), pPipeline->pCompute->groupSize);
}

void CDeviceGraphicsCommandInterfaceImpl::BeginOcclusionQueryImpl(D3DOcclusionQuery* pQuery)
{
	if (!pQuery || !pQuery->visibility)
		return;
	EndPass();
	pQuery->available.store(false, std::memory_order_relaxed);
	m_sharedState.pQuery = pQuery;
}

void CDeviceGraphicsCommandInterfaceImpl::EndOcclusionQueryImpl(D3DOcclusionQuery* pQuery)
{
	if (pQuery && m_sharedState.pQuery == pQuery)
	{
		EndPass();
		m_sharedState.pQuery = nullptr;
		m_queries.emplace_back(pQuery);
	}
}

// Default Metal resource hazard tracking covers transitions between these encoders.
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
