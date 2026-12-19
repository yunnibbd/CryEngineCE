// Copyright 2015-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "StandardGraphicsPipeline.h"

#include "ShadowMap.h"
#include "SceneGBuffer.h"
#include "SceneDepth.h"
#include "SceneForward.h"
#include "Sky.h"
#include "SceneCustom.h"
#include "AutoExposure.h"
#include "Bloom.h"
#include "HeightMapAO.h"
#include "ScreenSpaceObscurance.h"
#include "ScreenSpaceReflections.h"
#include "ScreenSpaceSSS.h"
#include "VolumetricFog.h"
#include "Fog.h"
#include "VolumetricClouds.h"
#include "Water.h"
#include "MotionBlur.h"
#include "DepthOfField.h"
#include "SunShafts.h"
#include "ToneMapping.h"
#include "PostAA.h"
#include "ComputeSkinning.h"
#include "GpuParticles.h"
#include "ClipVolumes.h"
#include "DeferredDecals.h"
#include "ShadowMask.h"
#include "TiledShading.h"
#include "ColorGrading.h"
#include "WaterRipples.h"
#include "LensOptics.h"
#include "PostEffects.h"
#include "Rain.h"
#include "Snow.h"
#include "MobileComposition.h"
#include "OmniCamera.h"
#include "TiledLightVolumes.h"
#include "DebugRenderTargets.h"
#include "MyCustomTintStage.h"
#include "UI2DStage.h"

#include "Common/TypedConstantBuffer.h"
#include "Common/Textures/TextureHelpers.h"
#include "Common/Include_HLSL_CPP_Shared.h"
#include "../Common/RenderView.h"

#include "Common/RenderDisplayContext.h"

#include "../D3DPostProcess.h"
#include "Common/ReverseDepth.h"
#include "D3D_SVO.h"

CStandardGraphicsPipeline::CStandardGraphicsPipeline(const IRenderer::SGraphicsPipelineDescription& desc, const std::string& uniqueIdentifier, const SGraphicsPipelineKey key)
	: CGraphicsPipeline(desc, uniqueIdentifier, key)
{
}

void CStandardGraphicsPipeline::Init()
{
	MEMSTAT_CONTEXT(EMemStatContextType::Other, "CStandardGraphicsPipeline::Init");

	// Register all other stages that don't need the global PSO cache
	RegisterStage<CSceneCustomStage>();
	RegisterStage<CHeightMapAOStage>();
	RegisterStage<CScreenSpaceObscuranceStage>();
	RegisterStage<CScreenSpaceReflectionsStage>();
	RegisterStage<CScreenSpaceSSSStage>();
	RegisterStage<CVolumetricCloudsStage>();
	RegisterStage<CWaterRipplesStage>();
	RegisterStage<CMotionBlurStage>();
	RegisterStage<CDepthOfFieldStage>();
	RegisterStage<CAutoExposureStage>();
	RegisterStage<CBloomStage>();
	RegisterStage<CToneMappingStage>();
	RegisterStage<CSunShaftsStage>();
	RegisterStage<CPostAAStage>();
	RegisterStage<CComputeSkinningStage>();
	RegisterStage<CComputeParticlesStage>();
	RegisterStage<CDeferredDecalsStage>();
	RegisterStage<CShadowMaskStage>();
	RegisterStage<CTiledShadingStage>();
#if CRY_PLATFORM_WEB
	if (CRendererCVars::CV_r_WebWater)
#endif
		RegisterStage<CWaterStage>(); // Has a custom PSO cache like Forward
	RegisterStage<CLensOpticsStage>();
	RegisterStage<CColorGradingStage>();
	RegisterStage<CPostEffectStage>();
	RegisterStage<CRainStage>();
	RegisterStage<CSnowStage>();
	RegisterStage<CSceneDepthStage>();
	RegisterStage<COmniCameraStage>();
	RegisterStage<CVolumetricFogStage>();
	RegisterStage<CMyCustomTintStage>();
	RegisterStage<CUI2DStage>();
	
	// Register and initialize all common stages
	CGraphicsPipeline::Init();

	// Out-of-pipeline passes for display
	m_HDRToFramePass.reset(new CStretchRectPass(this));
	m_PostToFramePass.reset(new CStretchRectPass(this));
#ifdef CRY_RENDERER_PATH_TRACING
	m_pathTracing.reset(new CPathTracingStage());
	m_pathTracingComposite.reset(new CFullscreenPass(this,CRenderPrimitive::eFlags_None));
#endif
	m_FrameToFramePass.reset(new CStretchRectPass(this));

	m_HQSubResPass[0].reset(new CStableDownsamplePass(this));
	m_HQSubResPass[1].reset(new CStableDownsamplePass(this));
	m_LQSubResPass[0].reset(new CStretchRectPass(this));
	m_LQSubResPass[1].reset(new CStretchRectPass(this));

	m_ResolvePass.reset(new CStretchRectPass(this));
	m_DownscalePass.reset(new CDownsamplePass(this));
	m_UpscalePass.reset(new CSharpeningUpsamplePass(this));
	m_AnisoVBlurPass.reset(new CAnisotropicVerticalBlurPass(this));

	m_bInitialized = true;
}

//////////////////////////////////////////////////////////////////////////
void CStandardGraphicsPipeline::Resize(int renderWidth, int renderHeight)
{
	CGraphicsPipeline::Resize(renderWidth, renderHeight);
}

//////////////////////////////////////////////////////////////////////////
void CStandardGraphicsPipeline::ShutDown()
{
	m_bInitialized = false;

	CGraphicsPipeline::ShutDown();
	CGraphicsPipeline::SetCurrentRenderView(nullptr);

	m_HDRToFramePass.reset();
	m_PostToFramePass.reset();
#ifdef CRY_RENDERER_PATH_TRACING
	m_pathTracingComposite.reset();
	m_pathTracing.reset();
#endif
	m_FrameToFramePass.reset();

	m_HQSubResPass[0].reset();
	m_HQSubResPass[1].reset();
	m_LQSubResPass[0].reset();
	m_LQSubResPass[1].reset();

	m_ResolvePass.reset();
	m_DownscalePass.reset();
	m_UpscalePass.reset();
}

//////////////////////////////////////////////////////////////////////////
void CStandardGraphicsPipeline::Update(EShaderRenderingFlags renderingFlags)
{
	FUNCTION_PROFILER_RENDERER();

	m_numInvalidDrawcalls = 0;
	GenerateMainViewConstantBuffer();

	if (!m_changedCVars.GetCVars().empty())
	{
		CGraphicsPipeline::OnCVarsChanged(m_changedCVars);
		m_changedCVars.Reset();
	}

#if DURANGO_USE_ESRAM
	if (!CRendererResources::s_ptexNormalsFitting->IsESRAMResident())
		CRendererResources::s_ptexNormalsFitting->AcquireESRAMResidency(CDeviceResource::eResCoherence_Transfer);
	if (!CRendererResources::s_ptexPerlinNoiseMap->IsESRAMResident())
		CRendererResources::s_ptexPerlinNoiseMap->AcquireESRAMResidency(CDeviceResource::eResCoherence_Transfer);
	GetCurrentRenderView()->GetDepthTarget()->AcquireESRAMResidency(CDeviceResource::eResCoherence_Uninitialize);
#endif

	m_renderingFlags = renderingFlags;
	CGraphicsPipeline::Update(renderingFlags);
#if defined(CRY_RENDERER_PATH_TRACING) && (CRY_PLATFORM_WINDOWS || CRY_PLATFORM_LINUX) && CRY_RENDERER_VULKAN >= 11
	if (m_pathTracing->CanSubmitShared())
		m_pathTracing->SubmitBeforeCompile(*GetCurrentRenderView());
#endif
}

//////////////////////////////////////////////////////////////////////////
#if defined(CRY_RENDERER_PATH_TRACING)
bool CStandardGraphicsPipeline::CompositePathTracing(CTexture* film,CTexture* nearestDepth)
{
	if (!film || !CShaderMan::s_shPostEffects) return false;
	PROFILE_LABEL_SCOPE("PATH_TRACING_HDR_COMPOSITE");
	auto& pass=*m_pathTracingComposite;
	pass.SetPrimitiveType(CRenderPrimitive::ePrim_ProceduralTriangle);
	pass.SetTechnique(CShaderMan::s_shPostEffects,CCryNameTSCRC("TextureToTexture"),0);
	pass.SetRenderTarget(0,m_pipelineResources.m_pTexHDRTarget);
	pass.SetDepthTarget(nearestDepth);
	// The procedural triangle has reverse depth zero. Only clear pixels
	// in the nearest-only depth target pass. No depth writes occur.
	pass.SetState(nearestDepth ? GS_DEPTHFUNC_EQUAL : GS_NODEPTHTEST);
	pass.SetTextureSamplerPair(0,film,EDefaultSamplerStates::LinearClamp);
	const bool success=pass.Execute();
	const int status=success ? (nearestDepth ? 2 : 1) : 0;
	if (status!=m_pathTracingCompositeStatus)
	{
		CryLogAlways("[PathTracingHybrid] Composite %s, nearest mask %u, source format %d, %dx%d",
		    success ? "ready" : "waiting for pipeline",unsigned(nearestDepth!=nullptr),
		    int(film->GetDstFormat()),film->GetWidth(),film->GetHeight());
		m_pathTracingCompositeStatus=status;
	}
	return success;
}

bool CStandardGraphicsPipeline::HasRasterWorldLighting(CRenderView& view) const
{
	// These objects require the raster light buffers and shadow data.
	for (auto list : {EFSLIST_NEAREST_OBJECTS,EFSLIST_FORWARD_OPAQUE_NEAREST,EFSLIST_TRANSP_NEAREST,
	                  EFSLIST_HALFRES_PARTICLES,EFSLIST_WATER,EFSLIST_WATER_VOLUMES,EFSLIST_DECAL,EFSLIST_SKY})
		if (!view.GetRenderItems(list).empty()) return true;
	for (auto list : {EFSLIST_FORWARD_OPAQUE,EFSLIST_TRANSP_BW,EFSLIST_TRANSP_AW})
		for (const auto& item:view.GetRenderItems(list))
			if (!CPathTracingStage::TraceWorldItem(item,list!=EFSLIST_FORWARD_OPAQUE)) return true;
	return false;
}
#endif

void CStandardGraphicsPipeline::ExecuteHDRPostProcessing()
{
	FUNCTION_PROFILER_RENDERER();
	PROFILE_LABEL_SCOPE("POST_EFFECTS_HDR");

	const auto& viewInfo = GetCurrentViewInfo(CCamera::eEye_Left);
	PostProcessUtils().m_pView = viewInfo.viewMatrix;
	PostProcessUtils().m_pProj = viewInfo.projMatrix;

	PostProcessUtils().m_pViewProj = PostProcessUtils().m_pView * PostProcessUtils().m_pProj;
	PostProcessUtils().m_pViewProj = ReverseDepthHelper::Convert(PostProcessUtils().m_pViewProj);
	PostProcessUtils().m_pViewProj.Transpose();

	if (GetStage<CRainStage>()->IsStageActive(m_renderingFlags))
		GetStage<CRainStage>()->Execute();

	// Note: MB uses m_pTexHDRTargetPrev to avoid doing another copy, so this should be right before the MB pass
	{
		m_FrameToFramePass->Execute(m_pipelineResources.m_pTexHDRTarget, m_pipelineResources.m_pTexHDRTargetPrev[GetCurrentRenderView()->GetCurrentEye()]);
	}

	if (GetStage<CDepthOfFieldStage>()->IsStageActive(m_renderingFlags))
		GetStage<CDepthOfFieldStage>()->Execute();

	if (GetStage<CMotionBlurStage>()->IsStageActive(m_renderingFlags))
		GetStage<CMotionBlurStage>()->Execute();

	if (GetStage<CSnowStage>()->IsStageActive(m_renderingFlags))
		GetStage<CSnowStage>()->Execute();

	// Half resolution downsampling
	if (GetStage<CAutoExposureStage>()->IsStageActive(m_renderingFlags) ||
	    GetStage<CBloomStage>()->IsStageActive(m_renderingFlags) ||
	    GetStage<CSunShaftsStage>()->IsStageActive(m_renderingFlags))
	{
		PROFILE_LABEL_SCOPE("HALFRES_DOWNSAMPLE_HDRTARGET");

		if (CRendererCVars::CV_r_HDRBloomQuality > 1)
			m_HQSubResPass[0]->Execute(m_pipelineResources.m_pTexHDRTarget, m_pipelineResources.m_pTexHDRTargetScaled[0][0], true);
		else
			m_LQSubResPass[0]->Execute(m_pipelineResources.m_pTexHDRTarget, m_pipelineResources.m_pTexHDRTargetScaled[0][0]);
	}

	// Quarter resolution downsampling
	if (GetStage<CAutoExposureStage>()->IsStageActive(m_renderingFlags) ||
	    GetStage<CBloomStage>()->IsStageActive(m_renderingFlags))
	{
		PROFILE_LABEL_SCOPE("QUARTER_RES_DOWNSAMPLE_HDRTARGET");

		if (CRendererCVars::CV_r_HDRBloomQuality > 0)
			m_HQSubResPass[1]->Execute(m_pipelineResources.m_pTexHDRTargetScaled[0][0], m_pipelineResources.m_pTexHDRTargetScaled[1][0], CRendererCVars::CV_r_HDRBloomQuality >= 1);
		else
			m_LQSubResPass[1]->Execute(m_pipelineResources.m_pTexHDRTargetScaled[0][0], m_pipelineResources.m_pTexHDRTargetScaled[1][0]);
	}

	// reads CRendererResources::s_ptexHDRTargetScaled[1][0]
	if (GetStage<CAutoExposureStage>()->IsStageActive(m_renderingFlags))
		GetStage<CAutoExposureStage>()->Execute();

	// reads CRendererResources::s_ptexHDRTargetScaled[1][0] and then kills it
	if (GetStage<CBloomStage>()->IsStageActive(m_renderingFlags))
		GetStage<CBloomStage>()->Execute();

	// writes m_graphicsPipelineResources.m_pTexSceneTargetR11G11B10F[0]
	if (GetStage<CLensOpticsStage>()->IsStageActive(m_renderingFlags))
		GetStage<CLensOpticsStage>()->Execute();

	// reads CRendererResources::s_ptexHDRTargetScaled[0][0]
	if (GetStage<CSunShaftsStage>()->IsStageActive(m_renderingFlags))
		GetStage<CSunShaftsStage>()->Execute();

	if (GetStage<CColorGradingStage>()->IsStageActive(m_renderingFlags))
		GetStage<CColorGradingStage>()->Execute();

	// 0 is used for disable debugging and 1 is used to just show the average and estimated luminance, and exposure values.
	if (GetStage<CToneMappingStage>()->IsDebugDrawEnabled())
		GetStage<CToneMappingStage>()->ExecuteDebug();
	else
		GetStage<CToneMappingStage>()->Execute();
}

void CStandardGraphicsPipeline::Execute()
{
	FUNCTION_PROFILER_RENDERER();

	CD3D9Renderer* pRenderer = gcpRendD3D;
	CRenderView* pRenderView = GetCurrentRenderView();
	auto& renderItemDrawer = pRenderView->GetDrawer();
	CTexture* pZTexture = pRenderView->GetDepthTarget();
#if CRY_RENDERER_WEBGPU
	// A scaled scene is resolved before the display-sized UI is composited.
	const auto* pOutput = pRenderView->GetRenderOutput();
	const auto* pDisplay = pOutput ? pOutput->GetDisplayContext() : nullptr;
	const bool drawScreenOverlays = !pDisplay || !pDisplay->IsNativeScalingEnabled();
#endif

	bool hybridRequested=false;
#ifdef CRY_RENDERER_PATH_TRACING
	hybridRequested=m_pathTracing->WantsHybrid(*pRenderView) &&
	    !GetStage<CSceneGBufferStage>()->IsGBufferVisualizationEnabled() &&
	    !GetStage<CSceneCustomStage>()->IsSelectionHighlightEnabled() &&
	    !GetStage<CToneMappingStage>()->IsDebugInfoEnabled() &&
	    !GetStage<COmniCameraStage>()->IsStageActive(m_renderingFlags);
#endif
	// Hybrid consumes the current compute-deformed stream, and can resolve
	// a producer semaphore between independent passes. Those operations
	// require the render thread's actual command order.
	m_renderPassScheduler.SetEnabled(!hybridRequested);

	PROFILE_LABEL_PUSH("GRAPHICS_PIPELINE");

	// Generate cloud volume textures for shadow mapping. Only needs view, and needs to run before ShadowMaskgen.
	GetStage<CVolumetricCloudsStage>()->ExecuteShadowGen();

	if (pRenderView->GetCurrentEye() != CCamera::eEye_Right)
	{
		// Compute algorithms
		GetStage<CComputeSkinningStage>()->Execute();

		// Revert resource states to graphics pipeline
		GetStage<CComputeParticlesStage>()->PreDraw();
		GetStage<CComputeSkinningStage>()->PreDraw();

		if (GetStage<CRainStage>()->IsRainOcclusionEnabled())
			GetStage<CRainStage>()->ExecuteRainOcclusion();
	}

	const bool debugEnabled = GetStage<CSceneCustomStage>()->IsStageActive(m_renderingFlags) &&
		!GetStage<CSceneCustomStage>()->IsDebugOverlayEnabled() &&
		GetStage<CSceneCustomStage>()->ExecuteDebugger();

	bool liveColor = false;
	bool liveDepth = false;
	bool hybridComposited=false, hybridWorldOnly=false;
#ifdef CRY_RENDERER_PATH_TRACING
	bool hybridSubmitted=false, hybridResolved=false;
#endif
	if (!debugEnabled)
	{
#ifdef CRY_RENDERER_PATH_TRACING
		// Submit this view's pose and camera before recording depth. The film
		// semaphore is consumed only at resolve, after independent graphics work.
		if (hybridRequested)
			hybridSubmitted=m_pathTracing->BeginHybrid(*pRenderView);
		else if (!m_pathTracing->WantsHybrid(*pRenderView) && m_pathTracing->CanSubmitShared() &&
		    !GetStage<CSceneGBufferStage>()->IsGBufferVisualizationEnabled() &&
		    !GetStage<CSceneCustomStage>()->IsSelectionHighlightEnabled() &&
		    !GetStage<CToneMappingStage>()->IsDebugInfoEnabled() &&
		    !GetStage<COmniCameraStage>()->IsStageActive(m_renderingFlags))
		{
			liveColor = m_pathTracing->SubmitShared(*pRenderView);
#if (CRY_PLATFORM_WINDOWS || CRY_PLATFORM_LINUX) && CRY_RENDERER_VULKAN >= 11
			if (liveColor && !gEnv->IsEditor() && !m_renderPassScheduler.IsActive() &&
			    !(m_renderingFlags & SHDF_FORWARD_MINIMAL) &&
			    pRenderView->GetType() == IRenderView::eViewType_Default && pRenderView->GetRenderOutput() &&
			    !(pRenderView->GetShaderRenderingFlags() & (SHDF_SECONDARY_VIEWPORT | SHDF_CUBEMAPGEN)) &&
			    !gcpRendD3D->GetS3DRend().IsStereoEnabled())
			{
				if (m_pathTracing->NeedsRasterDepth())
				{
					GetStage<CSceneGBufferStage>()->ExecuteMicroGBuffer();
					renderItemDrawer.WaitForDrawSubmission();
				}
				// With conservative gathering, consume the view's cleared far
				// depth. Never feed occlusion culling an old camera's depth.
				GetStage<CSceneDepthStage>()->Execute();
				liveDepth = true;
			}
#endif
		}
#endif
		if (!liveColor || !liveDepth)
		{
			GetStage<CSceneGBufferStage>()->Execute();

			// Issue split barriers for GBuffer
			CTexture* pTextures[] = {
				m_pipelineResources.m_pTexSceneNormalsMap,
				m_pipelineResources.m_pTexSceneDiffuse,
				m_pipelineResources.m_pTexSceneSpecular,
				pZTexture
			};

			CDeviceGraphicsCommandInterface* pCmdList = GetDeviceObjectFactory().GetCoreCommandList().GetGraphicsInterface();
			pCmdList->BeginResourceTransitions(CRY_ARRAY_COUNT(pTextures), pTextures, eResTransition_TextureRead);
		}
#ifdef CRY_RENDERER_PATH_TRACING
		// With no raster-lighted content, resolve after independent depth
		// commands. A failed import or shader leaves normal raster intact.
		if (hybridSubmitted && !HasRasterWorldLighting(*pRenderView))
		{
			hybridResolved=true;
			hybridComposited=CompositePathTracing(m_pathTracing->ResolveHybrid(*pRenderView),nullptr);
			hybridWorldOnly=hybridComposited;
		}
#endif
		// Shadow maps still supply raster special effects and volumetric lighting.
		if (GetStage<CShadowMapStage>()->IsStageActive(m_renderingFlags))
			GetStage<CShadowMapStage>()->Execute(liveColor);

		// Wait for Shadow Map draw jobs to finish (also required for HeightMap AO and SVOGI)
		renderItemDrawer.WaitForDrawSubmission();
#ifdef CRY_RENDERER_PATH_TRACING
		if (!liveColor && !hybridRequested && !m_pathTracing->WantsHybrid(*pRenderView))
			m_pathTracing->Execute(*pRenderView, true);
#endif
	}

	if (!debugEnabled && !liveColor)
	{
		if (GetStage<CDeferredDecalsStage>()->IsStageActive(m_renderingFlags))
			GetStage<CDeferredDecalsStage>()->Execute();

		if (GetStage<CSceneGBufferStage>()->IsGBufferVisualizationEnabled())
			GetStage<CSceneGBufferStage>()->ExecuteGBufferVisualization();

		// GBuffer modifiers
		if (GetStage<CRainStage>()->IsDeferredRainEnabled())
			GetStage<CRainStage>()->ExecuteDeferredRainGBuffer();

		if (GetStage<CSnowStage>()->IsDeferredSnowEnabled())
			GetStage<CSnowStage>()->ExecuteDeferredSnowGBuffer();

		// Generate cloud volume textures for shadow mapping.
		if (GetStage<CVolumetricCloudsStage>()->IsStageActive(m_renderingFlags))
			GetStage<CVolumetricCloudsStage>()->ExecuteShadowGen();

		// SVOGI and screen-space lighting only supply raster deferred colour.
		if (!hybridWorldOnly)
		{
#if defined(FEATURE_SVO_GI)
			if (CSvoRenderer::GetInstance()
#if CRY_PLATFORM_WINDOWS && CRY_RENDERER_DIRECT3D == 110
			    && !gcpRendD3D->GetStaticDDGI().GetAtlas()
#endif
			)
			{
				PROFILE_LABEL_SCOPE("SVOGI");

				CSvoRenderer::GetInstance()->UpdateCompute(pRenderView);
				CSvoRenderer::GetInstance()->UpdateRender(pRenderView);
			}
#endif
		}

		// Screen Space Reflections
		if (!hybridWorldOnly && GetStage<CScreenSpaceReflectionsStage>()->IsStageActive(m_renderingFlags))
			GetStage<CScreenSpaceReflectionsStage>()->Execute();

		// Height Map AO
		if (!hybridWorldOnly && GetStage<CHeightMapAOStage>()->IsStageActive(m_renderingFlags))
			GetStage<CHeightMapAOStage>()->Execute();

		// Screen Space Obscurance
		if (!hybridWorldOnly && GetStage<CScreenSpaceObscuranceStage>()->IsStageActive(m_renderingFlags))
			GetStage<CScreenSpaceObscuranceStage>()->Execute();

		if (GetStage<CTiledShadingStage>()->IsStageActive(m_renderingFlags))
			GetStage<CTiledLightVolumesStage>()->Execute();

		// Water volume caustics (before m_pTiledShadingStage->Execute())
		auto* pWaterStage = GetStage<CWaterStage>();
		if (pWaterStage)
			pWaterStage->ExecuteWaterVolumeCaustics();

		SetPipelineFlags(GetPipelineFlags() | EPipelineFlags::NO_SHADER_FOG);

#if DURANGO_USE_ESRAM
		m_pipelineResources.m_pTexLinearDepthScaled[0]->ForfeitESRAMResidency(CDeviceResource::eResCoherence_Transfer);
		m_pipelineResources.m_pTexHDRTarget->AcquireESRAMResidency(CDeviceResource::eResCoherence_Uninitialize);
		UpdatePerPassResourceSet();
		UpdateRenderPasses();
#endif

		// Deferred shading
		{
			PROFILE_LABEL_SCOPE("DEFERRED_LIGHTING");

			GetStage<CClipVolumesStage>()->GenerateClipVolumeInfo();
			GetStage<CClipVolumesStage>()->Prepare();
			GetStage<CClipVolumesStage>()->Execute();

			if (GetStage<CTiledShadingStage>()->IsStageActive(m_renderingFlags))
			{
				GetStage<CShadowMaskStage>()->Prepare();
				GetStage<CShadowMaskStage>()->Execute();

				bool shadedNearest=false;
#ifdef CRY_RENDERER_PATH_TRACING
				CTexture* pendingFilm=nullptr;
				CTexture* pendingMask=nullptr;
				if (hybridSubmitted && !hybridResolved)
				{
					// The nearest mask and its tiled lighting have no dependency on the
					// traced HDR film. Record them before the film semaphore wait.
					hybridResolved=true;
					CTexture* mask=GetStage<CSceneGBufferStage>()->ExecutePathTracingNearestMask();
					const bool hasNearest=!pRenderView->GetRenderItems(EFSLIST_NEAREST_OBJECTS).empty();
					const bool deferredNearest=CRenderer::CV_r_DeferredShadingTiled<CTiledShadingStage::eDeferredMode_Disabled && hasNearest;
					pendingMask=deferredNearest ? mask : nullptr;
					const bool shadeBeforeFilm=mask && (deferredNearest || !hasNearest) && CRenderer::CV_r_DeferredShadingTiledDebug!=2;
					const bool nearestReady=shadeBeforeFilm && GetStage<CTiledShadingStage>()->ExecutePathTracingNearest(mask);
					pendingFilm=m_pathTracing->ResolveHybrid(*pRenderView);
					if (pendingFilm)
					{
						if (mask && (!shadeBeforeFilm || nearestReady) && CompositePathTracing(pendingFilm,pendingMask))
						{
							// The hybrid shader still generates the transparent
							// light list but shades only the nearest pixels.
							shadedNearest=shadeBeforeFilm ? nearestReady : GetStage<CTiledShadingStage>()->ExecutePathTracingNearest(mask);
							hybridComposited=shadedNearest;
						}
						if (deferredNearest && !mask) pendingFilm=nullptr;
					}
				}
#endif
				if (!hybridWorldOnly && !shadedNearest) GetStage<CTiledShadingStage>()->Execute();

				if (!hybridWorldOnly && GetStage<CScreenSpaceSSSStage>()->IsStageActive(m_renderingFlags))
					GetStage<CScreenSpaceSSSStage>()->Execute(m_pipelineResources.m_pTexSceneTargetR11G11B10F[0]);
#ifdef CRY_RENDERER_PATH_TRACING
				// Until the new lighting permutation is built, the existing
				// deferred pass provides correct nearest colour and the film
				// replaces its world pixels afterwards.
				if (pendingFilm && !shadedNearest)
					hybridComposited=CompositePathTracing(pendingFilm,pendingMask);
#endif
			}
		}

#ifdef CRY_RENDERER_PATH_TRACING
		if (hybridSubmitted && !hybridResolved)
		{
			hybridResolved=true;
			// Resolve after independent deferred work. Preserve the exact
			// nearest opaque silhouette. Forward effects follow the HDR film.
			const bool deferredNearest=CRenderer::CV_r_DeferredShadingTiled<CTiledShadingStage::eDeferredMode_Disabled &&
			    !pRenderView->GetRenderItems(EFSLIST_NEAREST_OBJECTS).empty();
			CTexture* mask=deferredNearest ? GetStage<CSceneGBufferStage>()->ExecutePathTracingNearestMask() : nullptr;
			CTexture* film=m_pathTracing->ResolveHybrid(*pRenderView);
			if (film && (!deferredNearest || mask))
				hybridComposited=CompositePathTracing(film,mask);
			else if (film && m_pathTracingCompositeStatus!=3)
			{
				CryLogAlways("[PathTracingHybrid] Nearest depth mask unavailable");
				m_pathTracingCompositeStatus=3;
			}
		}
#endif
		{
			PROFILE_LABEL_SCOPE("FORWARD Z");

			GetStage<CSceneForwardStage>()->ExecuteOpaque(hybridComposited);

			// Opaque forward passes
			if (!hybridComposited && GetStage<CSkyStage>()->IsStageActive(m_renderingFlags))
				GetStage<CSkyStage>()->Execute(m_pipelineResources.m_pTexHDRTarget, pZTexture);
		}

		// Deferred ocean caustics
		if (pWaterStage && pWaterStage->IsDeferredOceanCausticsEnabled())
			pWaterStage->ExecuteDeferredOceanCaustics();
		{
			// Fog
			if (GetStage<CVolumetricFogStage>()->IsStageActive(m_renderingFlags))
				GetStage<CVolumetricFogStage>()->Execute();

			if (GetStage<CFogStage>()->IsStageActive(m_renderingFlags))
				GetStage<CFogStage>()->Execute();

			SetPipelineFlags(GetPipelineFlags() & ~EPipelineFlags::NO_SHADER_FOG);

			// Clouds
			if (GetStage<CVolumetricCloudsStage>()->IsStageActive(m_renderingFlags))
				GetStage<CVolumetricCloudsStage>()->Execute();

			// Water fog volumes
			if (pWaterStage)
				pWaterStage->ExecuteWaterFogVolumeBeforeTransparent();
		}

		{
			PROFILE_LABEL_SCOPE("FORWARD T");

			// Transparent (below water)
			GetStage<CSceneForwardStage>()->ExecuteTransparentBelowWater(hybridComposited);
			// Ocean and water volumes
			if (pWaterStage)
				pWaterStage->Execute();
			// Transparent (above water)
			GetStage<CSceneForwardStage>()->ExecuteTransparentAboveWater(hybridComposited);

			if (GetStage<CSceneForwardStage>()->IsTransparentDepthFixupEnabled())
				GetStage<CSceneForwardStage>()->ExecuteTransparentDepthFixup();

			// Half-res particles
			if (GetStage<CSceneForwardStage>()->IsTransparentLoResEnabled())
				GetStage<CSceneForwardStage>()->ExecuteTransparentLoRes(1 + crymath::clamp<int>(CRendererCVars::CV_r_ParticlesHalfResAmount, 0, 1));
		}
	}

	// Insert fence which is used on consoles to prevent overwriting video memory
	pRenderer->InsertParticleVideoDataFence(pRenderer->GetRenderFrameID());

	if (pRenderView->GetCurrentEye() == CCamera::eEye_Right ||
	    !pRenderer->GetS3DRend().IsStereoEnabled() ||
	    !pRenderer->GetS3DRend().RequiresSequentialSubmission())
	{
		GetStage<CComputeParticlesStage>()->PostDraw();
	}

	if (debugEnabled)
	{
		// The launcher renders the empty frontend through the scene-debugger path
		// until a level is loaded. UI2D is a screen overlay and must still be
		// presented on that path; otherwise a package-free FairyGUI frontend builds
		// valid frames that are never consumed and the launcher remains black.
#if CRY_RENDERER_WEBGPU
		if (drawScreenOverlays)
#endif
			ExecuteScreenOverlays();
		return;
	}

#ifdef CRY_RENDERER_PATH_TRACING
	if (hybridRequested && !hybridComposited && m_pathTracingCompositeStatus>0 && m_pathTracingCompositeStatus<3)
	{
		CryLogAlways("[PathTracingHybrid] Raster feedback while preparing current view");
		m_pathTracingCompositeStatus=-1;
	}
#endif
	if (!liveColor && GetStage<CSnowStage>()->IsDeferredSnowDisplacementEnabled())
		GetStage<CSnowStage>()->ExecuteDeferredSnowDisplacement();

	if (!liveColor && !(m_renderingFlags & SHDF_CUBEMAPGEN))
	{
		// HDR and LDR post-processing
		{
			// CRendererResources::s_ptexHDRTarget -> CRendererResources::s_ptexDisplayTarget (Tonemapping)
			ExecuteHDRPostProcessing();

			GetStage<CMyCustomTintStage>()->Execute(ColorF(1.0f, 0.2f, 0.2f, 1.0f));

			// CRendererResources::s_ptexDisplayTarget
			GetStage<CSceneForwardStage>()->ExecuteAfterPostProcessHDR();

#if DURANGO_USE_ESRAM
			m_pipelineResources.m_pTexHDRTarget->ForfeitESRAMResidency(CDeviceResource::eResCoherence_Abandon);
			m_pipelineResources.m_pTexLinearDepth->ForfeitESRAMResidency(CDeviceResource::eResCoherence_Abandon);
			UpdatePerPassResourceSet();
			UpdateRenderPasses();
#endif

			// CRendererResources::s_ptexDisplayTarget -> CRenderOutput->m_pColorTarget (PostAA)
			// Post effects disabled, copy diffuse to color target
			if (GetStage<CPostEffectStage>()->IsStageActive(m_renderingFlags))
				GetStage<CPostEffectStage>()->Execute();
			else
				m_PostToFramePass->Execute(m_pipelineResources.m_pTexDisplayTargetDst, pRenderView->GetRenderOutput()->GetColorTarget());

			// CRenderOutput->m_pColorTarget
			GetStage<CSceneForwardStage>()->ExecuteAfterPostProcessLDR();
#if CRY_RENDERER_WEBGPU
			if (drawScreenOverlays)
#endif
				ExecuteScreenOverlays();
		}

		if (GetStage<CSceneCustomStage>()->IsSelectionHighlightEnabled())
		{
			GetStage<CSceneCustomStage>()->ExecuteHelpers();
			GetStage<CSceneCustomStage>()->ExecuteSelectionHighlight();
		}

		// Display tone mapping debugging information on the screen
		if (GetStage<CToneMappingStage>()->IsDebugInfoEnabled())
			GetStage<CToneMappingStage>()->DisplayDebugInfo();
	}
	else if (!liveColor)
	{
		// Raw HDR copy
		m_HDRToFramePass->Execute(m_pipelineResources.m_pTexHDRTarget, pRenderView->GetRenderOutput()->GetColorTarget());

#if DURANGO_USE_ESRAM
		m_pipelineResources.m_pTexHDRTarget->ForfeitESRAMResidency(CDeviceResource::eResCoherence_Abandon);
		m_pipelineResources.m_pTexLinearDepth->ForfeitESRAMResidency(CDeviceResource::eResCoherence_Abandon);
		UpdatePerPassResourceSet();
		UpdateRenderPasses();
#endif
	}

	if (GetStage<COmniCameraStage>()->IsStageActive(m_renderingFlags))
		GetStage<COmniCameraStage>()->Execute();

	if (GetStage<CVolumetricFogStage>()->IsStageActive(m_renderingFlags))
		GetStage<CVolumetricFogStage>()->ResetFrame();

	PROFILE_LABEL_POP("GRAPHICS_PIPELINE");

	m_renderPassScheduler.SetEnabled(false);
	m_renderPassScheduler.Execute(this);
#ifdef CRY_RENDERER_PATH_TRACING
	// Resolve a completed linear-light snapshot to the LDR scene before the
	// display overlays. Keep raster feedback while moving or waiting for pass 1.
	if (!m_pathTracing->WantsHybrid(*pRenderView))
	{
		if (CTexture* image = liveColor ? m_pathTracing->ResolveShared() : m_pathTracing->Execute(*pRenderView))
			m_PostToFramePass->Execute(image, pRenderView->GetRenderOutput()->GetColorTarget());
	}
	if (liveColor)
	{
		// An early live submission can complete before the post-compile
		// transparency sort. The forward passes normally join that job.
		// This path skips them, so join before the view's lists are recycled.
		pRenderView->WaitForOptimizeTransparentRenderItemsResolvesJob();
		ExecuteScreenOverlays();
	}
#endif

#if DURANGO_USE_ESRAM
	m_pipelineResources.m_pTexSceneNormalsMap->ForfeitESRAMResidency(CDeviceResource::eResCoherence_Abandon);
	pZTexture->ForfeitESRAMResidency(CDeviceResource::eResCoherence_Abandon);
#endif
	if (CRendererCVars::CV_r_PipelineResourceDiscardAfterFrame > 1)
	{
		m_pipelineResources.Discard();
	}
}

bool CStandardGraphicsPipeline::HasPendingScreenOverlays(uint64 displayContext) const
{
	const IUIRenderer* const pUIRenderer = GetUIRenderer();
	return pUIRenderer != nullptr && pUIRenderer->HasPendingFrames(displayContext);
}

void CStandardGraphicsPipeline::ExecuteScreenOverlays()
{
	GetStage<CUI2DStage>()->Execute();
}
