// Copyright 2016-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include <functional>
#include <list>
#include <unordered_map>

class CDeviceGraphicsCommandInterfaceImpl;
class CDeviceComputeCommandInterfaceImpl;
class CDeviceNvidiaCommandInterfaceImpl;

class CDeviceCopyCommandInterfaceImpl;
class CDeviceRenderPass;
namespace WebGPU { class CGraphicsPSO; class CComputePSO; }

struct SWebGPUStageBindings
{
	std::array<std::vector<wgpu::BindGroupEntry>, EResourceLayoutSlot_Num> slots;
	wgpu::BindGroup group;
	wgpu::BindGroup boundGroup;
	bool dirty = true;
};

struct SWebGPUStream
{
	wgpu::Buffer buffer;
	uint64 offset = 0;
};

struct SWebGPUCommandState
{
	std::vector<string> profilerScopes;
	string marker;
	wgpu::CommandEncoder encoder;
	wgpu::RenderPassEncoder renderPass;
	wgpu::ComputePassEncoder computePass;
	const CDeviceRenderPass* targets = nullptr;
	const WebGPU::CGraphicsPSO* graphicsPSO = nullptr;
	wgpu::RenderPipeline activePipeline;
	wgpu::RenderPipeline passGraphicsPipeline;
	float depthBias = 0, slopeBias = 0, biasClamp = 0;
	const WebGPU::CComputePSO* computePSO = nullptr;
	wgpu::ComputePipeline passComputePipeline;
	std::array<SWebGPUStageBindings, eHWSC_Num> stages;
	std::array<SWebGPUStream, 16> streams;
	std::array<SWebGPUStream, 16> boundStreams;
	SWebGPUStream indices;
	SWebGPUStream boundIndices;
	wgpu::IndexFormat indexFormat = wgpu::IndexFormat::Uint16;
	wgpu::IndexFormat boundIndexFormat = wgpu::IndexFormat::Undefined;
	D3DRectangle scissor = {};
	D3DViewPort viewport = {};
	uint32 width = 0, height = 0, stencil = 0;
	D3DOcclusionQuery* query = nullptr;
	bool hasViewport = false, hasScissor = false;
	bool viewportDirty = true, scissorDirty = true, stencilDirty = true;
};

struct SWebGPUEmptyState {};

class TMP_RENDER_API CDeviceCommandListImpl : public CDeviceCommandListCommon<SWebGPUCommandState, SWebGPUEmptyState, SWebGPUEmptyState>
{
public:
	inline CDeviceGraphicsCommandInterfaceImpl* GetGraphicsInterfaceImpl()
	{
		return reinterpret_cast<CDeviceGraphicsCommandInterfaceImpl*>(this);
	}

	inline CDeviceComputeCommandInterfaceImpl* GetComputeInterfaceImpl()
	{
		return reinterpret_cast<CDeviceComputeCommandInterfaceImpl*>(this);
	}

	inline CDeviceNvidiaCommandInterfaceImpl* GetNvidiaCommandInterfaceImpl()
	{
		return nullptr;
	}

	inline CDeviceCopyCommandInterfaceImpl* GetCopyInterfaceImpl()
	{
		return reinterpret_cast<CDeviceCopyCommandInterfaceImpl*>(this);
	}

	void SetProfilerMarker(const char* label);
	void BeginProfilerEvent(const char* label);
	void EndProfilerEvent(const char* label);

	void Submit();
	void Upload(const wgpu::Buffer& buffer, uint64_t offset, const void* data, size_t size);
	void QueueTextureReadback(const wgpu::TexelCopyTextureInfo& source, const wgpu::TexelCopyBufferInfo& target,
	                         const wgpu::Extent3D& extent, std::function<void()> map);
	void ReleaseLevelResources();

protected:
	void ClearStateImpl(bool bOutputMergerOnly) const;

	void ResetImpl();
	void LockToThreadImpl();
	void CloseImpl();

	wgpu::CommandEncoder& GetEncoder();
	uint8* AllocateUpload(size_t size, size_t alignment, wgpu::Buffer& buffer, uint64_t& offset);
	void EndPass();
	void SetResourceSet(uint32 slot, const CDeviceResourceSet* set, uint32 stageMask);
	void SetConstantBuffer(uint32 slot, const CConstantBuffer* buffer, uint32 binding, uint32 stageMask);
	void SetStorageBuffer(uint32 slot, const CDeviceBuffer* buffer, uint32 binding, uint32 stageMask, ResourceViewHandle view);
	void SetResource(uint32 slot, uint32 stageMask, const wgpu::BindGroupEntry& entry);
	bool BindStage(EHWShaderClass stage, const WebGPU::CShaderLibrary::SVariant& variant, uint32 group);
	bool BeginGraphics();
	bool PrepareDraw();
	void ClearAttachment(WebGPU::CResourceView* view, const float* color, int flags, float depth, uint32 stencil, uint32 count, const D3D11_RECT* rects);
	void ClearStorage(WebGPU::CResourceView* view, const void* values, uint32 count, const D3D11_RECT* rects);

private:
	struct SUploadPage
	{
		wgpu::Buffer buffer;
		std::vector<uint8> data;
		size_t capacity = 0;
	};
	struct SCachedGroup
	{
		wgpu::RenderPipeline graphics;
		wgpu::ComputePipeline compute;
		std::list<size_t>::iterator lastUse;
		uint32 index = 0;
		std::vector<wgpu::BindGroupEntry> entries;
		wgpu::BindGroup group;
	};
	struct SBindGroupCache
	{
		std::list<size_t> order;
		std::unordered_map<size_t, SCachedGroup> groups;
	};
	struct SBinding
	{
		const wgpu::BindGroupEntry* entry;
		uint64 size;
	};
	std::vector<SUploadPage> m_uploadPages;
	std::vector<std::function<void()>> m_pendingReadbacks;
	wgpu::BindGroup GetCachedBindGroup(bool compute, uint32 group, size_t hash);
	// The core list owns the device-wide caches. Recording lists own their unsubmitted pages.
	std::vector<SUploadPage> m_freeUploadPages;
	SBindGroupCache m_bindGroups;
	std::vector<SBinding> m_bindings;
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
