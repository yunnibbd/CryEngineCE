#pragma once

#include "Common/GraphicsPipelineStage.h"
#include "Common/PrimitiveRenderPass.h"
#include "../../Common/UI2D/UI2DRenderer.h"

#include <CryRenderer/VertexFormats.h>
#include <memory>

#include <vector>
#include <unordered_map>

class CUI2DStage final : public CGraphicsPipelineStage
{
public:
	static const EGraphicsPipelineStage StageID = eStage_UI2D;

	explicit CUI2DStage(CGraphicsPipeline& graphicsPipeline);
	~CUI2DStage() override;

	void Init() override;
	void Execute();
	void ResetDeviceResources();

private:
	bool EnsureBuffers(uint32 vertexCount, uint32 indexCount);
	bool EnsureStencilTarget(CTexture*& target, uint32 width, uint32 height, const char* name);
	void ExecuteFrame(CUI2DRenderer& renderer, TUIFrameHandle frame,
		const CUI2DFramePool::SReadView& view);
	uint64 GetRenderState(EUIBlendMode blendMode) const;
	CTexture* ResolveTexture(TUITextureHandle handle) const;
	void ProcessTextureChanges(CUI2DRenderer& renderer);
	void ProcessRenderTargetChanges(CUI2DRenderer& renderer);
	void RetireRenderTarget(CTexture* pTexture, const SUIRenderTargetDesc& desc);
	CTexture* AcquireRenderTarget(TUIRenderTargetHandle handle,
		const SUIRenderTargetDesc& desc);
	void CollectRetiredRenderTargets(bool force);
	void ReleaseTextures();
	void ReleaseBuffers();
	static ETEX_Format GetRenderTargetFormat(EUIColorSpace colorSpace);
	CTexture* CreateEffectTarget(const char* name, uint32 width, uint32 height, ETEX_Format format);
	CTexture* BlurBackdrop(CTexture* source, uint32 width, uint32 height, float radius);
	struct SBackdrop;
	struct SRetainedLayer
	{
		_smart_ptr<CTexture> texture;
		uint64 signature = 0;
		uint64 touched = 0;
		uint64 refreshed = 0;
		uint32 request = 0;
	};
	SRetainedLayer* AcquireRetainedLayer(uint64 id, uint32 width, uint32 height, ETEX_Format format);

	struct SRenderTargetEntry
	{
		TUITextureHandle texture = 0;
		SUIRenderTargetDesc desc;
		CTexture* pTexture = nullptr;
	};
	struct SRetiredRenderTarget
	{
		CTexture* pTexture = nullptr;
		SUIRenderTargetDesc desc;
		DeviceFenceHandle fence = 0;
		uint64 readyAfterSerial = 0;
	};

	CPrimitiveRenderPass m_renderPass;
	std::vector<CRenderPrimitive> m_primitives;
	std::vector<SVF_TP3F_C4B_T2F> m_vertices;
	buffer_handle_t m_vertexBuffer = ~0u;
	buffer_handle_t m_indexBuffer = ~0u;
	uint32 m_vertexCapacity = 0;
	uint32 m_indexCapacity = 0;
	CShader* m_pShader = nullptr;
	CTexture* m_pStencilTarget = nullptr;
	CTexture* m_pLayerStencilTarget = nullptr;
	std::unique_ptr<SBackdrop> m_backdrop;
	std::unordered_map<uint64, SRetainedLayer> m_retainedLayers;
	uint32 m_deviceGeneration = 0;
	uint64 m_executionSerial = 0;
	uint64 m_renderTargetNameSerial = 0;
	std::unordered_map<TUITextureHandle, CTexture*> m_textures;
	std::unordered_map<TUIRenderTargetHandle, SRenderTargetEntry> m_renderTargets;
	std::vector<SRetiredRenderTarget> m_retiredRenderTargets;
};
