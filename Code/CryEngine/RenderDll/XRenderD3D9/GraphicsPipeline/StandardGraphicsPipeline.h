// Copyright 2015-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include "Common/GraphicsPipeline.h"
#include "Common/GraphicsPipelineStateSet.h"
#include "Common/Include_HLSL_CPP_Shared.h"
#ifdef CRY_RENDERER_PATH_TRACING
#include "PathTracingStage.h"
#endif

class CShadowMapStage;
class CSceneGBufferStage;
class CSceneForwardStage;
class CSkyStage;
class CAutoExposureStage;
class CBloomStage;
class CHeightMapAOStage;
class CScreenSpaceObscuranceStage;
class CScreenSpaceReflectionsStage;
class CScreenSpaceSSSStage;
class CVolumetricFogStage;
class CFogStage;
class CVolumetricCloudsStage;
class CWaterStage;
class CWaterRipplesStage;
class CMotionBlurStage;
class CDepthOfFieldStage;
class CToneMappingStage;
class CSunShaftsStage;
class CPostAAStage;
class CClipVolumesStage;
class CDeferredDecalsStage;
class CShadowMaskStage;
class CComputeSkinningStage;
class CComputeParticlesStage;
class CTiledLightVolumesStage;
class CTiledShadingStage;
class CColorGradingStage;
class CSceneCustomStage;
class CLensOpticsStage;
class CPostEffectStage;
class CRainStage;
class CSnowStage;
class COmniCameraStage;
class CSceneDepthStage;
class CMobileCompositionStage;
class CDebugRenderTargetsStage;
class CCamera;

struct SRenderViewInfo;

class CStandardGraphicsPipeline : public CGraphicsPipeline
{
public:
	CStandardGraphicsPipeline(const IRenderer::SGraphicsPipelineDescription& desc, const std::string& uniqueIdentifier, const SGraphicsPipelineKey key);

	void         Init() final;
	void         Resize(int renderWidth, int renderHeight) final;
	void         Update(EShaderRenderingFlags renderingFlags) final;
	void         Execute() final;
	bool         HasPendingScreenOverlays(uint64 displayContext) const final;
	void         ExecuteScreenOverlays() final;
	void         ShutDown() final;

private:
#ifdef CRY_RENDERER_PATH_TRACING
	std::unique_ptr<CPathTracingStage> m_pathTracing;
	std::unique_ptr<CFullscreenPass> m_pathTracingComposite;
	bool CompositePathTracing(CTexture* film, CTexture* nearestDepth);
	bool HasRasterWorldLighting(CRenderView& view) const;
	int m_pathTracingCompositeStatus=-1;
#endif
	std::unique_ptr<CStretchRectPass>      m_HDRToFramePass;
	std::unique_ptr<CStretchRectPass>      m_PostToFramePass;
	std::unique_ptr<CStretchRectPass>      m_FrameToFramePass;

	std::unique_ptr<CStableDownsamplePass> m_HQSubResPass[2];
	std::unique_ptr<CStretchRectPass>      m_LQSubResPass[2];

private:
	void ExecuteHDRPostProcessing();
};
