// Copyright 2017-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "MobileComposition.h"
#include "GraphicsPipeline/ClipVolumes.h"
#include "GraphicsPipeline/TiledLightVolumes.h"
#if CRY_PLATFORM_ANDROID && CRY_RENDERER_VULKAN
#include "ShadowMap.h"
#include "ShadowMask.h"
#endif

#include <Common/RenderDisplayContext.h>

void CMobileCompositionStage::Init()
{
#if CRY_PLATFORM_ANDROID
	m_pOceanNormal = CTexture::ForNamePtr("%ENGINE%/EngineAssets/Textures/oceanwaves_ddn.tif", FT_DONT_STREAM | FT_TEX_NORMAL_MAP, eTF_Unknown);
	m_pOceanFoam = CTexture::ForNamePtr("%ENGINE%/EngineAssets/Shading/WaterFoam.tif", FT_DONT_STREAM, eTF_Unknown);
#endif
}

void CMobileCompositionStage::ExecuteDeferredLighting()
{
	auto* tiledLights = m_graphicsPipeline.GetStage<CTiledLightVolumesStage>();
	if (!tiledLights)
		return;

	CTexture* pBestProbeDiffuse  = CRendererResources::s_ptexDefaultProbeCM;
	CTexture* pBestProbeSpecular = CRendererResources::s_ptexDefaultProbeCM;
	CTexture* pZTexture = RenderView()->GetDepthTarget();

	// Find largest probe
	{
		auto& envProbes = m_graphicsPipeline.GetCurrentRenderView()->GetLightsArray(eDLT_DeferredCubemap);
		float bestRadius = 0;

		auto stp = envProbes.end();
		auto itr = envProbes.begin();

		while (itr != stp)
		{
			float currRadius = itr->m_fRadius;
			if (bestRadius < currRadius)
			{
				bestRadius = currRadius;
				pBestProbeDiffuse  = static_cast<CTexture*>(itr->m_pDiffuseCubemap);
				pBestProbeSpecular = static_cast<CTexture*>(itr->m_pSpecularCubemap);
			}

			itr++;
		}
	}

#if CRY_PLATFORM_ANDROID
	m_pOceanEnvironment = CTexture::IsTextureExist(pBestProbeSpecular) ? pBestProbeSpecular : CRendererResources::s_ptexDefaultProbeCM;
#endif

#if !(CRY_PLATFORM_ANDROID && CRY_RENDERER_VULKAN)
	m_passDepthDownsample2.Execute(pZTexture, m_graphicsPipelineResources.m_pTexLinearDepthScaled[0], nullptr, true, true);
	m_passDepthDownsample4.Execute(m_graphicsPipelineResources.m_pTexLinearDepthScaled[0], m_graphicsPipelineResources.m_pTexLinearDepthScaled[1], nullptr, false, false);
	m_passDepthDownsample8.Execute(m_graphicsPipelineResources.m_pTexLinearDepthScaled[1], m_graphicsPipelineResources.m_pTexLinearDepthScaled[2], nullptr, false, false);
#endif

	{
		PROFILE_LABEL_SCOPE("MOBILE_LIGHTING");

		static const CCryNameTSCRC lightingTechnique("LightingMobile");
		CCryNameTSCRC technique = lightingTechnique;

		const uint64 rtMask = (CRenderer::CV_r_GraphicsPipelineMobile == 1) ? g_HWSR_MaskBit[HWSR_SAMPLE0] : 0;
		CFullscreenPass* pLighting = &m_passLighting;
#if CRY_PLATFORM_ANDROID && CRY_RENDERER_VULKAN
		auto* pShadowMap = m_graphicsPipeline.GetStage<CShadowMapStage>();
		auto* pShadowMask = m_graphicsPipeline.GetStage<CShadowMaskStage>();
		CRenderView* pRenderView = RenderView();
		const int shadowMaskMode = CRendererCVars::CV_r_ShadowsMask;
		if ((shadowMaskMode == 1 || shadowMaskMode == 2)
			&& pShadowMap->IsStageActive(static_cast<EShaderRenderingFlags>(m_graphicsPipeline.GetRenderFlags()))
			&& (!pRenderView->GetShadowFrustumsByType(CRenderView::eShadowFrustumRenderType_SunDynamic).empty()
				|| !pRenderView->GetShadowFrustumsByType(CRenderView::eShadowFrustumRenderType_SunCached).empty()))
		{
			pShadowMap->Execute();
			pRenderView->GetDrawer().WaitForDrawSubmission();
			pShadowMask->Prepare();
			pShadowMask->Execute();
			static const CCryNameTSCRC sunLightingTechnique("LightingMobileSun");
			technique = sunLightingTechnique;
			pLighting = &m_passSunLighting;
			pLighting->SetTexture(4, m_graphicsPipelineResources.m_pTexShadowMask);
		}
#endif

		pLighting->SetPrimitiveFlags(CRenderPrimitive::eFlags_None);
		pLighting->SetTechnique(CShaderMan::s_ShaderMobileComposition, technique, rtMask);
		pLighting->SetRequireWorldPos(true);
		pLighting->SetRenderTarget(0, m_graphicsPipelineResources.m_pTexHDRTarget);
		pLighting->SetState(GS_NODEPTHTEST);
		pLighting->SetRequirePerViewConstantBuffer(true);

		pLighting->SetSampler(0, EDefaultSamplerStates::TrilinearClamp);

		pLighting->SetTexture(0, pZTexture);
		pLighting->SetTexture(1, m_graphicsPipelineResources.m_pTexSceneNormalsMap);
		pLighting->SetTexture(2, m_graphicsPipelineResources.m_pTexSceneDiffuse);
		pLighting->SetTexture(3, m_graphicsPipelineResources.m_pTexSceneSpecular);
		pLighting->SetTexture(7, pBestProbeDiffuse);
		pLighting->SetTexture(8, pBestProbeSpecular);

		pLighting->SetBuffer(16, tiledLights->GetTiledOpaqueLightMaskBuffer());
		pLighting->SetBuffer(17, tiledLights->GetLightShadeInfoBuffer());
		pLighting->SetTexture(18, tiledLights->GetProjectedLightAtlas());

		pLighting->Execute();
	}
}

#if CRY_PLATFORM_ANDROID
bool CMobileCompositionStage::HasVisibleOcean() const
{
	CRenderView* pRenderView = RenderView();
	if (pRenderView->IsRecursive())
		return false;

	const auto& waterItems = pRenderView->GetRenderItems(EFSLIST_WATER);
	return std::any_of(waterItems.begin(), waterItems.end(), [](const SRendItem& item)
	{
		return item.pElem && item.pElem->mfGetType() == eDATA_WaterOcean;
	});
}

void CMobileCompositionStage::ExecuteOcean()
{
	PROFILE_LABEL_SCOPE("MOBILE_OCEAN");

	Vec4 oceanAnimation, oceanGrid;
	gEnv->p3DEngine->GetOceanAnimationParams(oceanAnimation, oceanGrid);
	Vec3 fogColor, fogDensity;
	gEnv->p3DEngine->GetGlobalParameter(E3DPARAM_OCEANFOG_COLOR, fogColor);
	gEnv->p3DEngine->GetGlobalParameter(E3DPARAM_OCEANFOG_DENSITY, fogDensity);
	fogColor = fogColor.CompMul(gEnv->p3DEngine->GetSunColor());

	static const CCryNameTSCRC technique("OceanMobile");
	m_passOcean.SetPrimitiveFlags(CRenderPrimitive::eFlags_ReflectShaderConstants_PS);
	m_passOcean.SetTechnique(CShaderMan::s_ShaderMobileComposition, technique, 0);
	m_passOcean.SetRequireWorldPos(true);
	m_passOcean.SetRequirePerViewConstantBuffer(true);
	m_passOcean.SetRenderTarget(0, m_graphicsPipelineResources.m_pTexHDRTarget);
	m_passOcean.SetState(GS_NODEPTHTEST | GS_BLSRC_ONE | GS_BLDST_ONEMINUSSRCALPHA);
	m_passOcean.SetTexture(0, RenderView()->GetDepthTarget());
	m_passOcean.SetSampler(0, EDefaultSamplerStates::TrilinearClamp);
	m_passOcean.SetSampler(1, EDefaultSamplerStates::TrilinearWrap);
	m_passOcean.SetTexture(4, CTexture::IsTextureExist(m_pOceanNormal) ? m_pOceanNormal.get() : CRendererResources::s_ptexFlatBump);
	m_passOcean.SetTexture(5, CTexture::IsTextureExist(m_pOceanFoam) ? m_pOceanFoam.get() : CRendererResources::s_ptexBlack);
	m_passOcean.SetTexture(8, m_pOceanEnvironment);

	const float phase = m_graphicsPipeline.GetAnimationTime().GetSeconds() * oceanAnimation.y;
	static const CCryNameR oceanParamsName("MobileOceanParams");
	static const CCryNameR windParamsName("MobileOceanWind");
	static const CCryNameR fogParamsName("MobileOceanFog");
	m_passOcean.BeginConstantUpdate();
	m_passOcean.SetConstant(oceanParamsName, Vec4(oceanGrid.w, oceanGrid.x, oceanAnimation.w, 0.0f));
	m_passOcean.SetConstant(windParamsName, Vec4(oceanGrid.y * phase, oceanGrid.z * phase, 0.0f, 0.0f));
	m_passOcean.SetConstant(fogParamsName, Vec4(fogColor, max(fogDensity.x, 0.0001f)));
	m_passOcean.Execute();
}
#endif

#if CRY_PLATFORM_ANDROID && CRY_RENDERER_VULKAN
CTexture* CMobileCompositionStage::UpdateExposure(const Vec4 hdrParams[5])
{
	PROFILE_LABEL_SCOPE("MOBILE_EXPOSURE");

	CTexture* pPrevious = CRendererResources::s_ptexHDRAdaptedLuminanceCur[m_exposureTextureIndex];
	m_exposureTextureIndex ^= 1;
	CTexture* pCurrent = CRendererResources::s_ptexHDRAdaptedLuminanceCur[m_exposureTextureIndex];

	static CCryNameTSCRC technique("ExposureMobile");
	static CCryNameR paramsName("MobileExposureParams");
	static CCryNameR meteringName("MobileExposureMetering");
	const bool legacy = CRenderer::CV_r_HDREyeAdaptationMode == 2;
	const bool fullGBuffer = CRenderer::CV_r_GraphicsPipelineMobile == 2;
	m_passExposure.SetPrimitiveFlags(CRenderPrimitive::eFlags_ReflectShaderConstants_PS);
	m_passExposure.SetTechnique(CShaderMan::s_ShaderMobileComposition, technique, 0);
	m_passExposure.SetRenderTarget(0, pCurrent);
	m_passExposure.SetState(GS_NODEPTHTEST);
	m_passExposure.SetTextureSamplerPair(0, m_graphicsPipelineResources.m_pTexHDRTarget, EDefaultSamplerStates::LinearClamp);
	m_passExposure.SetTexture(2, pPrevious);
	m_passExposure.SetTexture(3, fullGBuffer ? m_graphicsPipelineResources.m_pTexSceneNormalsMap : CRendererResources::s_ptexBlack);
	m_passExposure.SetTexture(4, fullGBuffer ? m_graphicsPipelineResources.m_pTexSceneDiffuse : CRendererResources::s_ptexBlack);
	m_passExposure.SetTexture(5, fullGBuffer ? m_graphicsPipelineResources.m_pTexSceneSpecular : CRendererResources::s_ptexBlack);

	const bool reset = !m_hasExposure || RenderView()->GetCamera(CCamera::eEye_Left).IsJustActivated()
	                   || gcpRendD3D->m_nDisableTemporalEffects != 0;
	const float blend = reset ? 1.0f : 1.0f - expf(-CRenderer::CV_r_HDREyeAdaptationSpeed * iTimer->GetFrameTime());
	m_passExposure.BeginConstantUpdate();
	m_passExposure.SetConstant(paramsName, hdrParams[legacy ? 4 : 3], eHWSC_Pixel);
	m_passExposure.SetConstant(meteringName, Vec4(legacy ? 1.0f : 0.0f, fullGBuffer ? 1.0f : 0.0f, blend, RENDERER_LIGHT_UNIT_SCALE), eHWSC_Pixel);
	m_passExposure.Execute();
	m_hasExposure = true;
	return pCurrent;
}
#endif

void CMobileCompositionStage::ExecutePostProcessing(CTexture* pOutput)
{
	PROFILE_LABEL_SCOPE("MOBILE_TONEMAP");
#if CRY_PLATFORM_ANDROID && CRY_RENDERER_VULKAN
	Vec4 hdrParams[5];
	gEnv->p3DEngine->GetHDRSetupParams(hdrParams);
	CTexture* pExposure = UpdateExposure(hdrParams);
	static CCryNameTSCRC tech("TonemappingMobileAndroid");
	m_passTonemappingTAA.SetPrimitiveFlags(CRenderPrimitive::eFlags_ReflectShaderConstants_PS);
#else
	static CCryNameTSCRC tech("TonemappingMobile");
	m_passTonemappingTAA.SetPrimitiveFlags(CRenderPrimitive::eFlags_None);
#endif
	m_passTonemappingTAA.SetTechnique(CShaderMan::s_ShaderMobileComposition, tech, 0);
	m_passTonemappingTAA.SetRenderTarget(0, pOutput);
	m_passTonemappingTAA.SetState(GS_NODEPTHTEST);

	m_passTonemappingTAA.SetTextureSamplerPair(0, m_graphicsPipelineResources.m_pTexHDRTarget, EDefaultSamplerStates::PointClamp);
	m_passTonemappingTAA.SetTextureSamplerPair(1, CRendererResources::s_ptexVignettingMap, EDefaultSamplerStates::LinearClamp);
#if CRY_PLATFORM_ANDROID && CRY_RENDERER_VULKAN
	m_passTonemappingTAA.SetTexture(2, pExposure);
	static const CCryNameR filmCurveName("MobileHDRFilmCurve");
	static const CCryNameR colorBalanceName("MobileHDRColorBalance");
	m_passTonemappingTAA.BeginConstantUpdate();
	m_passTonemappingTAA.SetConstant(filmCurveName, hdrParams[0], eHWSC_Pixel);
	m_passTonemappingTAA.SetConstant(colorBalanceName, hdrParams[2], eHWSC_Pixel);
#endif

	m_passTonemappingTAA.Execute();
}
