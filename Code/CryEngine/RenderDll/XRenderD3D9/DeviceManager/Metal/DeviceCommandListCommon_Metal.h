// Copyright 2016-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include "DeviceCommandList_Metal.h"

class CDeviceGraphicsCommandInterfaceImpl;
class CDeviceComputeCommandInterfaceImpl;
class CDeviceCopyCommandInterfaceImpl;
class CDeviceNvidiaCommandInterfaceImpl;
class CDeviceRenderPass;
namespace NCryMetal { class CGraphicsPSO; class CComputePSO; }

struct SMetalVertexStream
{
	MTL::Buffer* pBuffer = nullptr;
	NS::UInteger offset = 0;
};

struct SMetalCommandState
{
	const CDeviceRenderPass* pPass = nullptr;
	const NCryMetal::CGraphicsPSO* pGraphicsPipeline = nullptr;
	const NCryMetal::CComputePSO* pComputePipeline = nullptr;
	MTL::RenderCommandEncoder* pRenderEncoder = nullptr;
	NS::SharedPtr<MTL::ComputeCommandEncoder> pComputeEncoder;
	D3DViewPort viewport = {};
	D3DRectangle scissor = {};
	std::array<SMetalVertexStream, 16> vertices;
	SMetalVertexStream indices;
	MTL::IndexType indexType = MTL::IndexTypeUInt16;
	D3DOcclusionQuery* pQuery = nullptr;
	uint32 stencil = 0;
	float depthBias = 0, slopeBias = 0, biasClamp = 0;
	bool hasViewport = false, hasScissor = false;
	bool dynamicDepthBias = false;
	bool graphicsStateDirty = true;
};

struct SMetalEmptyState {};

class TMP_RENDER_API CDeviceCommandListImpl : public CDeviceCommandListCommon<SMetalCommandState, SMetalEmptyState, SMetalEmptyState>
{
	friend class CDeviceTimestampGroup;
public:
	CDeviceGraphicsCommandInterfaceImpl* GetGraphicsInterfaceImpl() { return reinterpret_cast<CDeviceGraphicsCommandInterfaceImpl*>(this); }
	CDeviceComputeCommandInterfaceImpl* GetComputeInterfaceImpl() { return reinterpret_cast<CDeviceComputeCommandInterfaceImpl*>(this); }
	CDeviceCopyCommandInterfaceImpl* GetCopyInterfaceImpl() { return reinterpret_cast<CDeviceCopyCommandInterfaceImpl*>(this); }
	CDeviceNvidiaCommandInterfaceImpl* GetNvidiaCommandInterfaceImpl() { return nullptr; }

	void SetProfilerMarker(const char* label);
	void BeginProfilerEvent(const char* label);
	void EndProfilerEvent(const char* label);
	NS::SharedPtr<MTL::CommandBuffer> Submit(const MTL::Drawable* pDrawable = nullptr);
	MTL::BlitCommandEncoder* BeginBlit();
	void EndBlit();
	void Upload(MTL::Buffer* pBuffer, NS::UInteger offset, const void* pData, NS::UInteger size);

protected:
	void ResetImpl();
	void LockToThreadImpl();
	void CloseImpl();
	void ClearStateImpl(bool bOutputMergerOnly) const;
	void EndPass();
	MTL::CommandBuffer* GetCommandBuffer();
	bool BeginGraphics();
	bool PrepareDraw();

	void SetResources(uint32 bindSlot, const CDeviceResourceSet* pResources, uint32 stages);
	void SetConstantBuffer(uint32 bindSlot, const CConstantBuffer* pBuffer, uint32 shaderReg, uint32 stages);
	void SetStorageBuffer(uint32 bindSlot, const CDeviceBuffer* pBuffer, uint32 shaderReg, uint32 stages, ResourceViewHandle view);
	void SetBinding(uint32 bindSlot, const NCryMetal::SResourceBinding& binding, uint32 stages);
	void ClearBindings(uint32 stages);
	void ClearAttachment(NCryMetal::CResourceView* pView, const float* pColor, int flags, float depth,
	                     uint8 stencil, uint32 count, const D3D11_RECT* pRects);
	void ClearStorage(D3DUAV* pView, const void* pValues, uint32 count, const D3D11_RECT* pRects);

	template<class Encoder>
	bool BindStage(Encoder* pEncoder, EHWShaderClass stage, const NCryMetal::CShaderLibrary::SVariant& shader);
	std::vector<_smart_ptr<D3DOcclusionQuery>> m_queries;
private:
	NCryMetal::CCommandList m_commandList;
	std::array<std::array<std::vector<NCryMetal::SResourceBinding>, EResourceLayoutSlot_Num>, eHWSC_Num> m_bindings;
	std::array<const NCryMetal::CShaderLibrary::SVariant*, eHWSC_Num> m_boundShaders = {};
	NS::SharedPtr<MTL::BlitCommandEncoder> m_pBlitEncoder;
};

class CDeviceGraphicsCommandInterfaceImpl : public CDeviceCommandListImpl
{
protected:
	void PrepareUAVsForUseImpl(uint32 viewCount, CDeviceBuffer** pViews, bool bCompute) const;
	void PrepareRenderPassForUseImpl(CDeviceRenderPass& renderPass) const;
	void PrepareResourceForUseImpl(uint32 bindSlot, CTexture* pTexture, const ResourceViewHandle TextureView, ::EShaderStage srvUsage) const;
	void PrepareResourcesForUseImpl(uint32 bindSlot, CDeviceResourceSet* pResources) const;
	void PrepareInlineConstantBufferForUseImpl(uint32 bindSlot, CConstantBuffer* pBuffer, EConstantBufferShaderSlot shaderSlot, EHWShaderClass shaderClass) const;
	void PrepareInlineConstantBufferForUseImpl(uint32 bindSlot, CConstantBuffer* pBuffer, EConstantBufferShaderSlot shaderSlot, ::EShaderStage shaderStages) const;
	void PrepareInlineShaderResourceForUseImpl(uint32 bindSlot, CDeviceBuffer* pBuffer, EShaderResourceShaderSlot shaderSlot, EHWShaderClass shaderClass) const;
	void PrepareInlineShaderResourceForUseImpl(uint32 bindSlot, CDeviceBuffer* pBuffer, EShaderResourceShaderSlot shaderSlot, ::EShaderStage shaderStages) const;
	void PrepareVertexBuffersForUseImpl(uint32 numStreams, uint32 lastStreamSlot, const CDeviceInputStream* vertexStreams) const;
	void PrepareIndexBufferForUseImpl(const CDeviceInputStream* indexStream) const;
	void BeginResourceTransitionsImpl(uint32 numTextures, CTexture** pTextures, EResourceTransitionType type);

	void BeginRenderPassImpl(const CDeviceRenderPass& renderPass, const D3DRectangle& renderArea);
	void EndRenderPassImpl(const CDeviceRenderPass& renderPass);
	void SetViewportsImpl(uint32 vpCount, const D3DViewPort* pViewports);
	void SetScissorRectsImpl(uint32 rcCount, const D3DRectangle* pRects);
	void SetPipelineStateImpl(const CDeviceGraphicsPSO* pDevicePSO);
	void SetResourceLayoutImpl(const CDeviceResourceLayout* pResourceLayout);
	void SetResourcesImpl(uint32 bindSlot, const CDeviceResourceSet* pResources);
	void SetInlineConstantBufferImpl(uint32 bindSlot, const CConstantBuffer* pBuffer, EConstantBufferShaderSlot shaderSlot, EHWShaderClass shaderClass);
	void SetInlineConstantBufferImpl(uint32 bindSlot, const CConstantBuffer* pBuffer, EConstantBufferShaderSlot shaderSlot, ::EShaderStage shaderStages);
	void SetInlineShaderResourceImpl(uint32 bindSlot, const CDeviceBuffer* pBuffer, EShaderResourceShaderSlot shaderSlot, EHWShaderClass shaderClass, ResourceViewHandle resourceViewID);
	void SetInlineShaderResourceImpl(uint32 bindSlot, const CDeviceBuffer* pBuffer, EShaderResourceShaderSlot shaderSlot, ::EShaderStage shaderStages, ResourceViewHandle resourceViewID);
	void SetVertexBuffersImpl(uint32 numStreams, uint32 lastStreamSlot, const CDeviceInputStream* vertexStreams);
	void SetIndexBufferImpl(const CDeviceInputStream* indexStream);       // NOTE: Take care with PSO strip cut/restart value and 32/16 bit indices
	void SetInlineConstantsImpl(uint32 bindSlot, uint32 constantCount, float* pConstants);
	void SetStencilRefImpl(uint8 stencilRefValue);
	void SetDepthBiasImpl(float constBias, float slopeBias, float biasClamp);
	void SetDepthBoundsImpl(float fMin, float fMax);

	void DrawImpl(uint32 VertexCountPerInstance, uint32 InstanceCount, uint32 StartVertexLocation, uint32 StartInstanceLocation);
	void DrawIndexedImpl(uint32 IndexCountPerInstance, uint32 InstanceCount, uint32 StartIndexLocation, int BaseVertexLocation, uint32 StartInstanceLocation);

	void ClearSurfaceImpl(D3DSurface* pView, const FLOAT Color[4], UINT NumRects, const D3D11_RECT* pRects);
	void ClearSurfaceImpl(D3DDepthSurface* pView, int clearFlags, float depth, uint8 stencil, uint32 numRects, const D3D11_RECT* pRects);

	void DiscardContentsImpl(D3DResource* pResource, uint32 numRects, const D3D11_RECT* pRects);
	void DiscardContentsImpl(D3DBaseView* pView, uint32 numRects, const D3D11_RECT* pRects);

	void BeginOcclusionQueryImpl(D3DOcclusionQuery* pQuery);
	void EndOcclusionQueryImpl(D3DOcclusionQuery* pQuery);
};

class CDeviceComputeCommandInterfaceImpl : public CDeviceCommandListImpl
{
protected:
	void PrepareUAVsForUseImpl(uint32 viewCount, CDeviceBuffer** pViews) const;
	void PrepareResourcesForUseImpl(uint32 bindSlot, CDeviceResourceSet* pResources) const;
	void PrepareInlineConstantBufferForUseImpl(uint32 bindSlot, CConstantBuffer* pBuffer, EConstantBufferShaderSlot shaderSlot) const;
	void PrepareInlineShaderResourceForUseImpl(uint32 bindSlot, CDeviceBuffer* pBuffer, EShaderResourceShaderSlot shaderSlot) const;

	void SetPipelineStateImpl(const CDeviceComputePSO* pDevicePSO);
	void SetResourceLayoutImpl(const CDeviceResourceLayout* pResourceLayout);
	void SetResourcesImpl(uint32 bindSlot, const CDeviceResourceSet* pResources);
	void SetInlineConstantBufferImpl(uint32 bindSlot, const CConstantBuffer* pBuffer, EConstantBufferShaderSlot shaderSlot);
	void SetInlineShaderResourceImpl(uint32 bindSlot, const CDeviceBuffer* pBuffer, EShaderResourceShaderSlot shaderSlot, ResourceViewHandle resourceViewID);
	void SetInlineConstantsImpl(uint32 bindSlot, uint32 constantCount, float* pConstants);

	void DispatchImpl(uint32 X, uint32 Y, uint32 Z);

	void ClearUAVImpl(D3DUAV* pView, const FLOAT Values[4], UINT NumRects, const D3D11_RECT* pRects);
	void ClearUAVImpl(D3DUAV* pView, const UINT Values[4], UINT NumRects, const D3D11_RECT* pRects);

	void DiscardUAVContentsImpl(D3DResource* pResource, uint32 numRects, const D3D11_RECT* pRects);
	void DiscardUAVContentsImpl(D3DBaseView* pView, uint32 numRects, const D3D11_RECT* pRects);
};

class TMP_RENDER_API CDeviceCopyCommandInterfaceImpl : public CDeviceCommandListImpl
{
protected:
	void CopyImpl(D3DResource*    pSrc, D3DResource*    pDst);

	void CopyImpl(CDeviceBuffer*  pSrc, CDeviceBuffer*  pDst);
	void CopyImpl(D3DBuffer*      pSrc, D3DBuffer*      pDst);
	void CopyImpl(CDeviceTexture* pSrc, CDeviceTexture* pDst);
	void CopyImpl(CDeviceTexture* pSrc, D3DTexture*     pDst);
	void CopyImpl(D3DTexture*     pSrc, D3DTexture*     pDst);
	void CopyImpl(D3DTexture*     pSrc, CDeviceTexture* pDst);

	void CopyImpl(CDeviceBuffer*  pSrc, CDeviceBuffer*  pDst, const SResourceRegionMapping& regionMapping);
	void CopyImpl(D3DBuffer*      pSrc, D3DBuffer*      pDst, const SResourceRegionMapping& regionMapping);
	void CopyImpl(CDeviceTexture* pSrc, CDeviceTexture* pDst, const SResourceRegionMapping& regionMapping);
	void CopyImpl(D3DTexture*     pSrc, CDeviceTexture* pDst, const SResourceRegionMapping& regionMapping);
	void CopyImpl(D3DTexture*     pSrc, D3DTexture*     pDst, const SResourceRegionMapping& regionMapping);

	void CopyImpl(const void* pSrc, CConstantBuffer* pDst, const SResourceMemoryAlignment& memoryLayout);
	void CopyImpl(const void* pSrc, CDeviceBuffer*   pDst, const SResourceMemoryAlignment& memoryLayout);
	void CopyImpl(const void* pSrc, CDeviceTexture*  pDst, const SResourceMemoryAlignment& memoryLayout);

	void CopyImpl(const void* pSrc, CConstantBuffer* pDst, const SResourceMemoryMapping& memoryMapping);
	void CopyImpl(const void* pSrc, CDeviceBuffer*   pDst, const SResourceMemoryMapping& memoryMapping);
	void CopyImpl(const void* pSrc, CDeviceTexture*  pDst, const SResourceMemoryMapping& memoryMapping);

	void CopyImpl(CDeviceBuffer*  pSrc, void* pDst, const SResourceMemoryAlignment& memoryLayout);
	void CopyImpl(CDeviceTexture* pSrc, void* pDst, const SResourceMemoryAlignment& memoryLayout);

	void CopyImpl(CDeviceBuffer*  pSrc, void* pDst, const SResourceMemoryMapping& memoryMapping);
	void CopyImpl(CDeviceTexture* pSrc, void* pDst, const SResourceMemoryMapping& memoryMapping);
};

class CDeviceNvidiaCommandInterfaceImpl : public CDeviceCommandListImpl
{
};
