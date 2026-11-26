#pragma once

#include "Common/GraphicsPipelineStage.h"
#include "Common/PrimitiveRenderPass.h"
#include "../../Common/UI2D/UI2DRenderer.h"

#include <CryRenderer/VertexFormats.h>

#include <vector>
#include <unordered_map>

class CUI2DStage final : public CGraphicsPipelineStage
{
public:
	static const EGraphicsPipelineStage StageID = eStage_UI2D;

	explicit CUI2DStage(CGraphicsPipeline& graphicsPipeline)
		: CGraphicsPipelineStage(graphicsPipeline) {}
	~CUI2DStage() override;

	void Init() override;
	void Execute();

private:
	bool EnsureBuffers(uint32 vertexCount, uint32 indexCount);
	bool EnsureStencilTarget(uint32 width, uint32 height);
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
	void ResetDeviceResources();
	void ReleaseTextures();
	void ReleaseBuffers();
	static ETEX_Format GetRenderTargetFormat(EUIColorSpace colorSpace);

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
	uint32 m_stencilWidth = 0;
	uint32 m_stencilHeight = 0;
	uint32 m_deviceGeneration = 0;
	uint64 m_executionSerial = 0;
	uint64 m_renderTargetNameSerial = 0;
	std::unordered_map<TUITextureHandle, CTexture*> m_textures;
	std::unordered_map<TUIRenderTargetHandle, SRenderTargetEntry> m_renderTargets;
	std::vector<SRetiredRenderTarget> m_retiredRenderTargets;
};
