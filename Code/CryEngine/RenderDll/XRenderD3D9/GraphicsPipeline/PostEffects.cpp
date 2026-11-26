// Copyright 2016-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "PostEffects.h"

#include "D3DPostProcess.h"
#include "Common/ReverseDepth.h"
#include "SceneCustom.h"

#include <Common/RenderDisplayContext.h>

//////////////////////////////////////////////////////////////////////////

CPostEffectContext::CPostEffectContext()
{

}

CPostEffectContext::~CPostEffectContext()
{

}

void CPostEffectContext::Setup(CPostEffectsMgr* pPostEffectsMgr)
{
	// This is nullptr on shutdown (which happens when chain-loading)
	m_pPostEffectsMgr = pPostEffectsMgr;

	CD3D9Renderer* const RESTRICT_POINTER rd = gcpRendD3D;
	const auto shaderType = eST_PostProcess;
	SShaderProfile* const pSP = &(rd->m_cEF.m_ShaderProfiles[shaderType]);
	const uint64 quality = g_HWSR_MaskBit[HWSR_QUALITY];
	const uint64 quality1 = g_HWSR_MaskBit[HWSR_QUALITY1];
	int nQuality = (int)pSP->GetShaderQuality();

	m_shaderRTMask = 0;

	switch (nQuality)
	{
	case eSQ_Medium:
		m_shaderRTMask |= quality;
		break;
	case eSQ_High:
		m_shaderRTMask |= quality1;
		break;
	case eSQ_VeryHigh:
		m_shaderRTMask |= (quality | quality1);
		break;
	}

	m_bUseAltBackBuffer = false;
}

void CPostEffectContext::EnableAltBackBuffer(bool enable)
{
	m_bUseAltBackBuffer = enable;
}

uint64 CPostEffectContext::GetShaderRTMask() const
{
	return m_shaderRTMask;
}

CTexture* CPostEffectContext::GetSrcBackBufferTexture() const
{
	return GetRenderView()->GetGraphicsPipeline()->GetPipelineResources().m_pTexDisplayTargetSrc;
}

CTexture* CPostEffectContext::GetDstBackBufferTexture() const
{
	if (!m_bUseAltBackBuffer)
		return GetRenderView()->GetColorTarget();

	return GetRenderView()->GetGraphicsPipeline()->GetPipelineResources().m_pTexDisplayTargetDst;
}

CTexture* CPostEffectContext::GetDstDepthStencilTexture() const
{
	return GetRenderView()->GetDepthTarget();
}

CPostEffect* CPostEffectContext::GetPostEffect(EPostEffectID nID) const
{
	CRY_ASSERT(m_pPostEffectsMgr);
	return m_pPostEffectsMgr->GetEffect(nID);
}

const CEffectParam* CPostEffectContext::GetEffectParamByName(const char* pszParam) const
{
	CRY_ASSERT(m_pPostEffectsMgr);
	return m_pPostEffectsMgr->GetByName(pszParam);
}

//////////////////////////////////////////////////////////////////////////

void CPostEffectStage::Init()
{
	m_pPostMgr = PostEffectMgr();

	// TODO: all commented ones
	//	m_postEffectArray[EPostEffectID::SunShafts           ] = stl::make_unique<CSunShaftsPass           >();
	//	m_postEffectArray[EPostEffectID::MotionBlur          ] = stl::make_unique<CMotionBlurPass          >();
	//	m_postEffectArray[EPostEffectID::ColorGrading        ] = stl::make_unique<CColorGradingPass        >();
	//	m_postEffectArray[EPostEffectID::DepthOfField        ] = stl::make_unique<CDepthOfFieldPass        >();
	    m_postEffectArray[EPostEffectID::HUDSilhouettes      ] = stl::make_unique<CHudSilhouettesPass      >(&m_graphicsPipeline);
	//	m_postEffectArray[EPostEffectID::PostAA              ] = stl::make_unique<CPostAAPass              >();
	    m_postEffectArray[EPostEffectID::UnderwaterGodRays   ] = stl::make_unique<CUnderwaterGodRaysPass   >(&m_graphicsPipeline);
	//	m_postEffectArray[EPostEffectID::VolumetricScattering] = stl::make_unique<CVolumetricScatteringPass>();
	    m_postEffectArray[EPostEffectID::Sharpening          ] = stl::make_unique<CSharpeningPass          >(&m_graphicsPipeline);
	    m_postEffectArray[EPostEffectID::Blurring            ] = stl::make_unique<CBlurringPass            >(&m_graphicsPipeline);
	    m_postEffectArray[EPostEffectID::UberGamePostProcess ] = stl::make_unique<CUberGamePostEffectPass  >(&m_graphicsPipeline);
	//	m_postEffectArray[EPostEffectID::NightVision         ] = stl::make_unique<CNightVisionPass         >();
	//	m_postEffectArray[EPostEffectID::SonarVision         ] = stl::make_unique<CSonarVisionPass         >();
	//	m_postEffectArray[EPostEffectID::ThermalVision       ] = stl::make_unique<CThermalVisionPass       >();
	    m_postEffectArray[EPostEffectID::FlashBang           ] = stl::make_unique<CFlashBangPass           >(&m_graphicsPipeline);
	//	m_postEffectArray[EPostEffectID::ImageGhosting       ] = stl::make_unique<CImageGhostingPass       >();
	//	m_postEffectArray[EPostEffectID::NanoGlass           ] = stl::make_unique<CNanoGlassPass           >();
	//	m_postEffectArray[EPostEffectID::RainDrops           ] = stl::make_unique<CRainDropsPass           >();
	    m_postEffectArray[EPostEffectID::WaterDroplets       ] = stl::make_unique<CWaterDropletsPass       >(&m_graphicsPipeline);
	    m_postEffectArray[EPostEffectID::WaterFlow           ] = stl::make_unique<CWaterFlowPass           >(&m_graphicsPipeline);
	    m_postEffectArray[EPostEffectID::ScreenBlood         ] = stl::make_unique<CScreenBloodPass         >(&m_graphicsPipeline);
	//	m_postEffectArray[EPostEffectID::ScreenFrost         ] = stl::make_unique<CScreenFrostPass         >();
	    m_postEffectArray[EPostEffectID::KillCamera          ] = stl::make_unique<CKillCameraPass          >(&m_graphicsPipeline);
	//	m_postEffectArray[EPostEffectID::AlienInterference   ] = stl::make_unique<CAlienInterferencePass   >();
	    m_postEffectArray[EPostEffectID::PostStereo          ] = stl::make_unique<CPostStereoPass          >(&m_graphicsPipeline);
	    m_postEffectArray[EPostEffectID::ScreenFader         ] = stl::make_unique<CScreenFaderPass         >(&m_graphicsPipeline);
	//	m_postEffectArray[EPostEffectID::Post3DRenderer      ] = stl::make_unique<CPost3DRendererPass      >();

	m_context.Setup(m_pPostMgr);

	for (auto& pPostEffect : m_postEffectArray)
	{
		if (pPostEffect)
		{
			pPostEffect->Init(&m_context);
		}
	}

	if (m_pPostMgr)
	{
		for (CPostEffectItor pItor = m_pPostMgr->GetEffects().begin(), pItorEnd = m_pPostMgr->GetEffects().end(); pItor != pItorEnd; ++pItor)
		{
			CPostEffect* pCurrEffect = (*pItor);
			pCurrEffect->SetCurrentContext(&m_context);
		}
	}
}

void CPostEffectStage::Resize(int outputWidth, int outputHeight)
{
	for (auto& pPostEffect : m_postEffectArray)
	{
		if (pPostEffect)
		{
			pPostEffect->Resize(outputWidth, outputHeight);
		}
	}
}

void CPostEffectStage::OnCVarsChanged(const CCVarUpdateRecorder& cvarUpdater)
{
}

void CPostEffectStage::Update()
{
	CRenderView* pRenderView = RenderView();
	m_context.SetRenderView(pRenderView);

	for (auto& pPostEffect : m_postEffectArray)
	{
		if (pPostEffect)
		{
			pPostEffect->Update();
		}
	}

	for (CPostEffectItor pItor = m_pPostMgr->GetEffects().begin(), pItorEnd = m_pPostMgr->GetEffects().end(); pItor != pItorEnd; ++pItor)
	{
		CPostEffect* pCurrEffect = (*pItor);
		pCurrEffect->SetCurrentContext(&m_context);

		if (pCurrEffect->GetRenderFlags() & PSP_REQUIRES_UPDATE)
		{
			pCurrEffect->Update();
		}
	}
}

void CPostEffectStage::Execute()
{
	FUNCTION_PROFILER_RENDERER();

	// TODO: each viewport would need to have its own post effect manager when we will support multi-viewport.
	if (CRenderer::CV_r_PostProcessReset)
	{
		CRenderer::CV_r_PostProcessReset = 0;

		m_pPostMgr->Reset();
	}

	PROFILE_LABEL_SCOPE("POST_EFFECTS_LDR");

	// TODO: port to new graphics pipeline after all post effects are ported to new graphics pipeline.
	m_pPostMgr->Begin();

	m_context.EnableAltBackBuffer(true);

	const auto& viewInfo = RenderView()->GetViewInfo(CCamera::eEye_Left);
	std::shared_ptr<CGraphicsPipeline> pGP = RenderView()->GetGraphicsPipeline();

#ifndef _RELEASE
	CPostEffectDebugVec& activeEffects = m_pPostMgr->GetActiveEffectsDebug();
	CPostEffectDebugVec& activeParams = m_pPostMgr->GetActiveEffectsParamsDebug();
#endif

	for (CPostEffectItor pItor = m_pPostMgr->GetEffects().begin(), pItorEnd = m_pPostMgr->GetEffects().end(); pItor != pItorEnd; ++pItor)
	{
		CPostEffect* pCurrEffect = (*pItor);
		if (pCurrEffect->Preprocess(viewInfo))
		{
			const auto id = pCurrEffect->GetID();

			// TODO: Do this on the last effect, not after AA (because effects after AA use ptexDisplayTarget)
			if (id >= EPostEffectID::PostAA)
				m_context.EnableAltBackBuffer(false);

#if DURANGO_USE_ESRAM
			if (id > EPostEffectID::PostAA)
				m_context.GetSrcBackBufferTexture()->AcquireESRAMResidency(CDeviceResource::eResCoherence_Uninitialize);
#endif
			

			uint32 nRenderFlags = pCurrEffect->GetRenderFlags();
			if (nRenderFlags & PSP_UPDATE_BACKBUFFER)
			{
				CTexture* pDstTex = m_context.GetSrcBackBufferTexture();
				CTexture* pSrcTex = m_context.GetDstBackBufferTexture();

				m_passCopyScreenToTex.Execute(pSrcTex, pDstTex);
			}

#ifndef _RELEASE
			SPostEffectsDebugInfo* pDebugInfo = nullptr;
			for (uint32 i = 0, nNumEffects = activeEffects.size(); i < nNumEffects; ++i)
			{
				if ((pDebugInfo = &activeEffects[i]) && pDebugInfo->pEffect == pCurrEffect)
				{
					pDebugInfo->fTimeOut = POSTSEFFECTS_DEBUGINFO_TIMEOUT;
					break;
				}
				pDebugInfo = nullptr;
			}
			if (pDebugInfo == nullptr)
			{
				activeEffects.push_back(SPostEffectsDebugInfo(pCurrEffect));
			}
#endif

			auto& pPostEffect = m_postEffectArray[id];
			if (pPostEffect)
			{
				pPostEffect->Execute();
			}
			else
			{
				pCurrEffect->Execute();
			}
		}
	}

#if DURANGO_USE_ESRAM
	m_context.GetSrcBackBufferTexture()->ForfeitESRAMResidency(CDeviceResource::eResCoherence_Abandon);
#endif

	// display debug info.
#ifndef _RELEASE
	if (!activeEffects.empty() && CRenderer::CV_r_PostProcess >= 2) // Debug output for active post effects
	{
		if (CRenderer::CV_r_PostProcess >= 2)
		{
			float nPosY = 20.0f;
			IRenderAuxText::Draw2dText(30.0f, nPosY += 15.0f, Vec3(0, 1, 0), "Active post effects:");

			for (uint32 i = 0, nNumEffects = activeEffects.size(); i < nNumEffects; ++i)
			{
				SPostEffectsDebugInfo& debugInfo = activeEffects[i];
				if (debugInfo.fTimeOut > 0.0f)
				{
					IRenderAuxText::Draw2dText(30.0f, nPosY += 10.0f, Vec3(1), debugInfo.pEffect->GetName());
				}
				debugInfo.fTimeOut -= gEnv->pTimer->GetFrameTime();
			}
		}

		if (CRenderer::CV_r_PostProcess == 3)
		{
			StringEffectMap* pEffectsParamsUpdated = m_pPostMgr->GetDebugParamsUsedInFrame();
			if (pEffectsParamsUpdated)
			{
				if (!pEffectsParamsUpdated->empty())
				{
					StringEffectMapItor pEnd = pEffectsParamsUpdated->end();
					for (StringEffectMapItor pItor = pEffectsParamsUpdated->begin(); pItor != pEnd; ++pItor)
					{
						SPostEffectsDebugInfo* pDebugInfo = NULL;
						for (uint32 p = 0, nNumParams = activeParams.size(); p < nNumParams; ++p)
						{
							if ((pDebugInfo = &activeParams[p]) && pDebugInfo->szParamName == (pItor->first))
							{
								pDebugInfo->fTimeOut = POSTSEFFECTS_DEBUGINFO_TIMEOUT;
								break;
							}
							pDebugInfo = NULL;
						}
						if (pDebugInfo == NULL)
							activeParams.push_back(SPostEffectsDebugInfo((pItor->first), (pItor->second != 0) ? pItor->second->GetParam() : 0.0f));
					}
					pEffectsParamsUpdated->clear();
				}

				float nPosX = 250.0f, nPosY = 5.0f;

				IRenderAuxText::Draw2dText(nPosX, nPosY += 15.0f, Vec3(0, 1, 0), "Frame parameters:");

				for (uint32 p = 0, nNumParams = activeParams.size(); p < nNumParams; ++p)
				{
					SPostEffectsDebugInfo& debugInfo = activeParams[p];
					if (debugInfo.fTimeOut > 0.0f)
					{
						char pNameAndValue[128];
						cry_sprintf(pNameAndValue, "%s: %.4f\n", debugInfo.szParamName.c_str(), debugInfo.fParamVal);
						IRenderAuxText::Draw2dText(nPosX, nPosY += 10.0f, Vec3(1), pNameAndValue);
					}
					debugInfo.fTimeOut -= gEnv->pTimer->GetFrameTime();
				}
			}
		}
	}
#endif

	// TODO: port to new graphics pipeline after all post effects are ported to new graphics pipeline.
	m_pPostMgr->End(RenderView());
}

CUnderwaterGodRaysPass::~CUnderwaterGodRaysPass()
{
	SAFE_RELEASE(m_pWavesTex);
	SAFE_RELEASE(m_pCausticsTex);
	SAFE_RELEASE(m_pUnderwaterBumpTex);
}

void CUnderwaterGodRaysPass::Init(CPostEffectContext* p)
{
	m_pContext = p;

	CRY_ASSERT(m_pWavesTex == nullptr);
	m_pWavesTex = CTexture::ForName("%ENGINE%/EngineAssets/Textures/oceanwaves_ddn.tif", FT_DONT_STREAM, eTF_Unknown);

	CRY_ASSERT(m_pCausticsTex == nullptr);
	m_pCausticsTex = CTexture::ForName("%ENGINE%/EngineAssets/Textures/caustics_sampler.dds", FT_DONT_STREAM, eTF_Unknown);

	CRY_ASSERT(m_pUnderwaterBumpTex == nullptr);
	m_pUnderwaterBumpTex = CTexture::ForName("%ENGINE%/EngineAssets/Textures/screen_noisy_bump.dds", FT_DONT_STREAM, eTF_Unknown);
}

void CUnderwaterGodRaysPass::Execute()
{
	const CEffectParam* pAmount = m_pContext->GetEffectParamByName("UnderwaterGodRays_Amount");
	CRY_ASSERT(pAmount != nullptr);

	if (!pAmount)
	{
		return;
	}

	PROFILE_LABEL_SCOPE("UNDERWATER_GODRAYS");

	static CCryNameR param0Name("PB_GodRaysParamsVS");
	static CCryNameR param1Name("PB_GodRaysParamsPS");
	
	CGraphicsPipelineResources& pipelineResources = m_pContext->GetRenderView()->GetGraphicsPipeline()->GetPipelineResources();

	// render god-rays into low-res render target for less fillrate hit.
	{
		CClearSurfacePass::Execute(pipelineResources.m_pTexDisplayTargetScaled[1], Clr_Transparent);

		const float fAmount = pAmount->GetParam();
		const float fWatLevel = SPostEffectsUtils::m_fWaterLevel;

		uint64 rtMask = m_pContext->GetShaderRTMask();

		// TODO: move to context's shader RT mask.
		{
			rtMask |= g_HWSR_MaskBit[HWSR_REVERSE_DEPTH];
		}

		CTexture* pSrcBackBufferTexture = m_pContext->GetSrcBackBufferTexture();

		for (int32 r = 0; r < SliceCount; ++r)
		{
			auto& pass = m_passUnderwaterGodRaysGen[r];

			if (pass.IsDirty(rtMask, pSrcBackBufferTexture->GetID()))
			{
				static CCryNameTSCRC techName("UnderwaterGodRays");
				pass.SetTechnique(CShaderMan::s_shPostEffects, techName, rtMask);
				pass.SetState(GS_BLSRC_ONE | GS_BLDST_ONE | GS_NODEPTHTEST);

				pass.SetRenderTarget(0, pipelineResources.m_pTexDisplayTargetScaled[1]);

				pass.SetTexture(0, pSrcBackBufferTexture);
				pass.SetTexture(1, m_pWavesTex);
				pass.SetTexture(2, m_pCausticsTex);

				pass.SetSampler(0, EDefaultSamplerStates::LinearClamp);
				pass.SetSampler(1, EDefaultSamplerStates::TrilinearWrap);

				pass.SetRequirePerViewConstantBuffer(true);
			}

			pass.BeginConstantUpdate();

			const Vec4 pParams = Vec4(fWatLevel, fAmount, (float)r, 1.0f / (float)SliceCount);
			pass.SetConstant(param0Name, pParams, eHWSC_Vertex);
			pass.SetConstant(param1Name, pParams, eHWSC_Pixel);

			pass.Execute();
		}
	}

	// render god-rays into screen.
	{
		auto& pass = m_passUnderwaterGodRaysFinal;
		CTexture* pSrcTex = m_pContext->GetSrcBackBufferTexture();
		CTexture* pDstTex = m_pContext->GetDstBackBufferTexture();

		if (pass.IsDirty(pDstTex->GetID(), pSrcTex->GetID()))
		{
			static CCryNameTSCRC techName("UnderwaterGodRaysFinal");
			pass.SetPrimitiveFlags(CRenderPrimitive::eFlags_ReflectShaderConstants_PS);
			pass.SetPrimitiveType(CRenderPrimitive::ePrim_ProceduralTriangle);
			pass.SetTechnique(CShaderMan::s_shPostEffects, techName, 0);
			pass.SetState(GS_NODEPTHTEST);

			pass.SetRenderTarget(0, pDstTex);

			pass.SetTexture(0, pSrcTex);
			pass.SetTexture(1, m_pUnderwaterBumpTex);
			pass.SetTexture(2, pipelineResources.m_pTexDisplayTargetScaled[1]);

			pass.SetSampler(0, EDefaultSamplerStates::TrilinearClamp);
			pass.SetSampler(1, EDefaultSamplerStates::TrilinearWrap);
		}

		pass.BeginConstantUpdate();

		Vec4 pParams = Vec4(CRenderer::CV_r_water_godrays_distortion, 0, 0, 0);
		pass.SetConstant(param1Name, pParams);

		pass.Execute();
	}
}

//////////////////////////////////////////////////////////////////////////

CWaterDropletsPass::~CWaterDropletsPass()
{
	SAFE_RELEASE(m_pWaterDropletsBumpTex);
}

void CWaterDropletsPass::Init(CPostEffectContext* p)
{
	m_pContext = p;

	CRY_ASSERT(m_pWaterDropletsBumpTex == nullptr);
	m_pWaterDropletsBumpTex = CTexture::ForName("%ENGINE%/EngineAssets/Textures/water_droplets.dds", FT_DONT_STREAM, eTF_Unknown);
}

void CWaterDropletsPass::Execute()
{
	const CEffectParam* pAmount = m_pContext->GetEffectParamByName("WaterDroplets_Amount");
	CRY_ASSERT(pAmount != nullptr);

	if (!pAmount)
	{
		return;
	}

	auto& pass = m_passWaterDroplets;

	CTexture* pSrcTex = m_pContext->GetSrcBackBufferTexture();
	CTexture* pDstTex = m_pContext->GetDstBackBufferTexture();

	if (pass.IsDirty(pDstTex->GetID(), pSrcTex->GetID()))
	{
		static CCryNameTSCRC techName("WaterDroplets");
		pass.SetPrimitiveFlags(CRenderPrimitive::eFlags_ReflectShaderConstants_PS);
		pass.SetTechnique(CShaderMan::s_shPostEffectsGame, techName, 0);
		pass.SetState(GS_NODEPTHTEST);

		pass.SetRenderTarget(0, pDstTex);

		pass.SetTexture(0, pSrcTex);
		pass.SetTexture(1, m_pWaterDropletsBumpTex);

		pass.SetSampler(0, EDefaultSamplerStates::PointClamp);
		pass.SetSampler(1, EDefaultSamplerStates::TrilinearWrap);

		pass.SetRequirePerViewConstantBuffer(true);
	}

	pass.BeginConstantUpdate();

	const float fUserAmount = pAmount->GetParam();
	const float fAtten = 1.0f; //clamp_tpl<float>(fabs( gRenDev->GetRCamera().vOrigin.z - SPostEffectsUtils::m_fWaterLevel ), 0.0f, 1.0f);
	Vec4 vParams = Vec4(1, 1, 1, min(fUserAmount, 1.0f) * fAtten);
	static CCryNameR pParamName("waterDropletsParams");
	pass.SetConstant(pParamName, vParams);

	pass.Execute();
}

//////////////////////////////////////////////////////////////////////////

CWaterFlowPass::~CWaterFlowPass()
{
	SAFE_RELEASE(m_pWaterFlowBumpTex);
}

void CWaterFlowPass::Init(CPostEffectContext* p)
{
	m_pContext = p;

	CRY_ASSERT(m_pWaterFlowBumpTex == nullptr);
	m_pWaterFlowBumpTex = CTexture::ForName("%ENGINE%/EngineAssets/Textures/perlinNoiseNormal_ddn.tif", FT_DONT_STREAM, eTF_Unknown);
}

void CWaterFlowPass::Execute()
{
	const CEffectParam* pAmount = m_pContext->GetEffectParamByName("WaterFlow_Amount");
	CRY_ASSERT(pAmount != nullptr);

	if (!pAmount)
	{
		return;
	}

	auto& pass = m_passWaterFlow;

	CTexture* pSrcTex = m_pContext->GetSrcBackBufferTexture();
	CTexture* pDstTex = m_pContext->GetDstBackBufferTexture();

	if (pass.IsDirty(pDstTex->GetID(), pSrcTex->GetID()))
	{
		static CCryNameTSCRC techName("WaterFlow");
		pass.SetPrimitiveFlags(CRenderPrimitive::eFlags_ReflectShaderConstants_PS);
		pass.SetTechnique(CShaderMan::s_shPostEffectsGame, techName, 0);
		pass.SetState(GS_NODEPTHTEST);

		pass.SetRenderTarget(0, pDstTex);

		pass.SetTexture(0, pSrcTex);
		pass.SetTexture(1, m_pWaterFlowBumpTex);

		pass.SetSampler(0, EDefaultSamplerStates::PointClamp);
		pass.SetSampler(1, EDefaultSamplerStates::TrilinearWrap);

		pass.SetRequirePerViewConstantBuffer(true);
	}

	pass.BeginConstantUpdate();

	const float fAmount = pAmount->GetParam();
	Vec4 vParams = Vec4(1, 1, 1, fAmount);
	static CCryNameR pParamName("waterFlowParams");
	pass.SetConstant(pParamName, vParams);

	pass.Execute();
}

//////////////////////////////////////////////////////////////////////////

void CSharpeningPass::Init(CPostEffectContext* p)
{
	m_pContext = p;
}

void CSharpeningPass::Execute()
{
	const CEffectParam* pAmount = m_pContext->GetEffectParamByName("FilterSharpening_Amount");
	CRY_ASSERT(pAmount != nullptr);

	if (!pAmount)
	{
		return;
	}

	PROFILE_LABEL_SCOPE("SHARPENING");

	CGraphicsPipelineResources& pipelineResources = m_pContext->GetRenderView()->GetGraphicsPipeline()->GetPipelineResources();

	CTexture* pSrcTex = m_pContext->GetSrcBackBufferTexture();
	CTexture* pDstTex = m_pContext->GetDstBackBufferTexture();

	const f32 fSharpenAmount = max(pAmount->GetParam(), CRenderer::CV_r_Sharpening + 1.0f);
	if (fSharpenAmount > 1e-6f)
	{
		m_passStrechRect.Execute(pSrcTex, pipelineResources.m_pTexDisplayTargetScaled[0]);
	}

	auto& pass = m_passSharpeningAndChromaticAberration;

	if (pass.IsDirty(pDstTex->GetID(), pSrcTex->GetID(), pipelineResources.m_pTexDisplayTargetScaled[0]->GetID()))
	{
		static CCryNameTSCRC techName("CA_Sharpening");
		pass.SetPrimitiveFlags(CRenderPrimitive::eFlags_ReflectShaderConstants_PS);
		pass.SetPrimitiveType(CRenderPrimitive::ePrim_ProceduralTriangle);
		pass.SetTechnique(CShaderMan::s_shPostEffects, techName, 0);
		pass.SetState(GS_NODEPTHTEST);

		pass.SetRenderTarget(0, pDstTex);

		pass.SetTexture(0, pSrcTex);
		pass.SetTexture(1, pipelineResources.m_pTexDisplayTargetScaled[0]);

		pass.SetSampler(0, EDefaultSamplerStates::PointClamp);
		pass.SetSampler(1, EDefaultSamplerStates::LinearClamp);

		pass.SetRequirePerViewConstantBuffer(true);
	}

	pass.BeginConstantUpdate();

	Vec4 pParams = Vec4(CRenderer::CV_r_ChromaticAberration, 0, 0, fSharpenAmount);
	static CCryNameR pParamName("psParams");
	pass.SetConstant(pParamName, pParams);

	pass.Execute();
}

//////////////////////////////////////////////////////////////////////////

void CBlurringPass::Init(CPostEffectContext* p)
{
	m_pContext = p;
}

void CBlurringPass::Execute()
{
	const CEffectParam* pAmount = m_pContext->GetEffectParamByName("FilterBlurring_Amount");
	CRY_ASSERT(pAmount != nullptr);

	if (!pAmount)
	{
		return;
	}

	PROFILE_LABEL_SCOPE("BLURRING");

	CGraphicsPipelineResources& pipelineResources = m_pContext->GetRenderView()->GetGraphicsPipeline()->GetPipelineResources();

	auto& pass = m_passBlurring;

	float fAmount = pAmount->GetParam();
	fAmount = clamp_tpl<float>(fAmount, 0.0f, 1.0f);

	// maximum blur amount to have nice results
	const float fMaxBlurAmount = 5.0f;

	CTexture* pSrcTex = m_pContext->GetSrcBackBufferTexture();
	CTexture* pDstTex = m_pContext->GetDstBackBufferTexture();

	m_passStrechRect.Execute(pSrcTex, pipelineResources.m_pTexDisplayTargetScaledTemp[0]);
	m_passGaussianBlur.Execute(pipelineResources.m_pTexDisplayTargetScaledTemp[0], pipelineResources.m_pTexDisplayTargetScaled[0], 1.0f, LERP(0.0f, fMaxBlurAmount, fAmount));

	if (pass.IsDirty(pDstTex->GetID(), pSrcTex->GetID(), pipelineResources.m_pTexDisplayTargetScaled[0]->GetID()))
	{
		static CCryNameTSCRC techName("BlurInterpolation");
		pass.SetPrimitiveFlags(CRenderPrimitive::eFlags_ReflectShaderConstants_PS);
		pass.SetPrimitiveType(CRenderPrimitive::ePrim_ProceduralTriangle);
		pass.SetTechnique(CShaderMan::s_shPostEffects, techName, 0);
		pass.SetState(GS_NODEPTHTEST);

		pass.SetRenderTarget(0, pDstTex);

		pass.SetTexture(0, pipelineResources.m_pTexDisplayTargetScaled[0]);
		pass.SetTexture(1, pSrcTex);

		pass.SetSampler(0, EDefaultSamplerStates::PointClamp);
		pass.SetSampler(1, EDefaultSamplerStates::LinearClamp);
	}

	pass.BeginConstantUpdate();

	Vec4 vParams(0, 0, 0, fAmount * fAmount);
	static CCryNameR pParamName("psParams");
	pass.SetConstant(pParamName, vParams);

	pass.Execute();
}

//////////////////////////////////////////////////////////////////////////

void CUberGamePostEffectPass::Init(CPostEffectContext* p)
{
	m_pContext = p;
}

void CUberGamePostEffectPass::Execute()
{
	const auto* pPostEffect = m_pContext->GetPostEffect(EPostEffectID::UberGamePostProcess);
	if (pPostEffect)
	{
		PROFILE_LABEL_SCOPE("UBER_GAME_POSTPROCESS");

		const auto& gamePostEffect = *static_cast<const CUberGamePostProcess*>(pPostEffect);

		uint64 rtMask = 0;
		uint8 postEffectMask = gamePostEffect.m_nCurrPostEffectsMask;
		if (postEffectMask & CUberGamePostProcess::ePE_ChromaShift)
		{
			rtMask |= g_HWSR_MaskBit[HWSR_SAMPLE0];
		}
		if (postEffectMask & CUberGamePostProcess::ePE_SyncArtifacts)
		{
			rtMask |= g_HWSR_MaskBit[HWSR_SAMPLE2];
		}

		CTexture* pMaskTex = const_cast<CTexture*>(static_cast<CParamTexture*>(gamePostEffect.m_pMask)->GetParamTexture());
		uint64 renderState = GS_NODEPTHTEST;
		{
			// Blend with backbuffer when user sets a mask
			if (pMaskTex)
			{
				renderState |= GS_BLSRC_SRCALPHA | GS_BLDST_ONEMINUSSRCALPHA;
			}

			pMaskTex = (pMaskTex != nullptr) ? pMaskTex : CRendererResources::s_ptexWhite;
		}

		auto& pass = m_passRadialBlurAndChromaShift;
		CTexture* pSrcTex = m_pContext->GetSrcBackBufferTexture();
		CTexture* pDstTex = m_pContext->GetDstBackBufferTexture();

		if (pass.IsDirty(pDstTex->GetID(), pSrcTex->GetID(), pMaskTex->GetID(), postEffectMask))
		{
			static CCryNameTSCRC techName("UberGamePostProcess");
			pass.SetPrimitiveFlags(CRenderPrimitive::eFlags_ReflectShaderConstants_PS);
			pass.SetPrimitiveType(CRenderPrimitive::ePrim_ProceduralTriangle);
			pass.SetTechnique(CShaderMan::s_shPostEffectsGame, techName, rtMask);
			pass.SetState(renderState);

			pass.SetRenderTarget(0, pDstTex);

			pass.SetTexture(0, pSrcTex);
			pass.SetTexture(2, pMaskTex);

			pass.SetSampler(0, EDefaultSamplerStates::LinearClamp);

			pass.SetRequirePerViewConstantBuffer(true);
		}

		pass.BeginConstantUpdate();

		Vec4 cColor = gamePostEffect.m_pColorTint->GetParamVec4();
		static CCryNameR pParamNamePS0("UberPostParams0");
		static CCryNameR pParamNamePS1("UberPostParams1");
		static CCryNameR pParamNamePS2("UberPostParams2");
		static CCryNameR pParamNamePS3("UberPostParams3");
		static CCryNameR pParamNamePS4("UberPostParams4");
		static CCryNameR pParamNamePS5("UberPostParams5");

		Vec4 vParamsPS[6] =
		{
			Vec4(gamePostEffect.m_pVSyncAmount->GetParam(), gamePostEffect.m_pInterlationAmount->GetParam(),           gamePostEffect.m_pInterlationTilling->GetParam(), gamePostEffect.m_pInterlationRotation->GetParam()),
			//Vec4(gamePostEffect.m_pVSyncFreq->GetParam(), 1.0f + max(0.0f, gamePostEffect.m_pPixelationScale->GetParam()*0.25f), gamePostEffect.m_pNoise->GetParam()*0.25f, gamePostEffect.m_pChromaShiftAmount->GetParam() + gamePostEffect.m_pFilterChromaShiftAmount->GetParam()),
			Vec4(gamePostEffect.m_pVSyncFreq->GetParam(),   1.0f,                                                      gamePostEffect.m_pNoise->GetParam() * 0.25f,      gamePostEffect.m_pChromaShiftAmount->GetParam() + gamePostEffect.m_pFilterChromaShiftAmount->GetParam()),
			Vec4(min(1.0f,                                  gamePostEffect.m_pGrainAmount->GetParam() * 0.1f * 0.25f), gamePostEffect.m_pGrainTile->GetParam(),          gamePostEffect.m_pSyncWavePhase->GetParam(),                                                             gamePostEffect.m_pSyncWaveFreq->GetParam()),
			Vec4(cColor.x,                                  cColor.y,                                                  cColor.z,                                         min(1.0f,                                                                                                gamePostEffect.m_pSyncWaveAmplitude->GetParam() * 0.01f)),
			Vec4(cry_random(0.0f,                           1.0f),                                                     cry_random(0.0f,                                  1.0f),                                                                                                   cry_random(0.0f,                                           1.0f),cry_random(0.0f, 1.0f)),
			Vec4(0,                                         0,                                                         0,                                                0),
		};

		pass.SetConstant(pParamNamePS0, vParamsPS[0]);
		pass.SetConstant(pParamNamePS1, vParamsPS[1]);
		pass.SetConstant(pParamNamePS2, vParamsPS[2]);
		pass.SetConstant(pParamNamePS3, vParamsPS[3]);
		pass.SetConstant(pParamNamePS4, vParamsPS[4]);
		pass.SetConstant(pParamNamePS5, vParamsPS[5]);

		pass.Execute();
	}
}

//////////////////////////////////////////////////////////////////////////

void CFlashBangPass::Init(CPostEffectContext* p)
{
	m_pContext = p;
}

void CFlashBangPass::Execute()
{
	// TODO: each viewport would need to have its own post effect instance when we will support multi-viewport.
	auto* pPostEffect = const_cast<CPostEffect*>(m_pContext->GetPostEffect(EPostEffectID::FlashBang));
	if (pPostEffect)
	{
		CTexture* pSrcTex = m_pContext->GetSrcBackBufferTexture();

		auto& postEffect = *static_cast<CFlashBang*>(pPostEffect);

		const float fTimeDuration = postEffect.m_pTime->GetParam();
		const float fDifractionAmount = postEffect.m_pDifractionAmount->GetParam();
		const float fBlindTime = postEffect.m_pBlindAmount->GetParam();

		if (!postEffect.m_fSpawnTime)
		{
			postEffect.m_fSpawnTime = gEnv->pTimer->GetCurrTime();

			// Create temporary ghost image and capture screen
			SAFE_DELETE(postEffect.m_pGhostImage);

			const int flags = FT_USAGE_RENDERTARGET | FT_NOMIPS;
			postEffect.m_pGhostImage = new SDynTexture(pSrcTex->GetWidth() >> 1, pSrcTex->GetHeight() >> 1, Clr_Transparent, eTF_R8G8B8A8, eTT_2D, flags, "GhostImageTempRT");
			postEffect.m_pGhostImage->Update(pSrcTex->GetWidth() >> 1, pSrcTex->GetHeight() >> 1);

			if (postEffect.m_pGhostImage && postEffect.m_pGhostImage->m_pTexture)
			{
				m_passStrechRect.Execute(pSrcTex, postEffect.m_pGhostImage->m_pTexture);
			}
		}

		// Update current time
		const float fCurrTime = (gEnv->pTimer->GetCurrTime() - postEffect.m_fSpawnTime) / fTimeDuration;

		// Effect finished
		if (fCurrTime > 1.0f)
		{
			postEffect.m_fSpawnTime = 0.0f;
			postEffect.m_pActive->SetParam(0.0f);

			SAFE_DELETE(postEffect.m_pGhostImage);

			return;
		}

		// make sure to update dynamic texture if required
		if (postEffect.m_pGhostImage && !postEffect.m_pGhostImage->m_pTexture)
		{
			postEffect.m_pGhostImage->Update(pSrcTex->GetWidth() >> 1, pSrcTex->GetHeight() >> 1);
		}

		if (!postEffect.m_pGhostImage || !postEffect.m_pGhostImage->m_pTexture)
		{
			return;
		}

		auto& pass = m_passFlashBang;

		CTexture* pDstTex = m_pContext->GetDstBackBufferTexture();

		if (pass.IsDirty(pDstTex->GetID(), pSrcTex->GetID(), postEffect.m_pGhostImage->m_pTexture->GetID()))
		{
			static CCryNameTSCRC techName("FlashBang");
			pass.SetPrimitiveFlags(CRenderPrimitive::eFlags_ReflectShaderConstants_PS);
			pass.SetPrimitiveType(CRenderPrimitive::ePrim_ProceduralTriangle);
			pass.SetTechnique(CShaderMan::s_shPostEffectsGame, techName, 0);
			pass.SetState(GS_NODEPTHTEST);

			pass.SetRenderTarget(0, pDstTex);

			pass.SetTexture(0, pSrcTex);
			pass.SetTexture(1, postEffect.m_pGhostImage->m_pTexture);

			pass.SetSampler(0, EDefaultSamplerStates::PointClamp);
			pass.SetSampler(1, EDefaultSamplerStates::LinearClamp);
		}

		pass.BeginConstantUpdate();

		const float fLuminance = 1.0f - fCurrTime;  //PostProcessUtils().InterpolateCubic(0.0f, 1.0f, 0.0f, 1.0f, fCurrTime);
		Vec4 vParams = Vec4(fLuminance, fLuminance * fDifractionAmount, 3.0f * fLuminance * fBlindTime, fLuminance);
		static CCryNameR pParamName("vFlashBangParams");
		pass.SetConstant(pParamName, vParams);

		pass.Execute();
	}
}

//////////////////////////////////////////////////////////////////////////

void CPostStereoPass::Init(CPostEffectContext* p)
{
	m_pContext = p;

	m_samplerLinearMirror = GetDeviceObjectFactory().GetOrCreateSamplerStateHandle(
		SSamplerState(FILTER_LINEAR, eSamplerAddressMode_Mirror, eSamplerAddressMode_Mirror, eSamplerAddressMode_Mirror, 0x0));
}

void CPostStereoPass::Execute()
{
	CD3D9Renderer* const RESTRICT_POINTER rd = gcpRendD3D;
	CD3DStereoRenderer* const RESTRICT_POINTER rendS3D = &(gcpRendD3D.GetS3DRend());
	CGraphicsPipelineResources& pipelineResources = m_pContext->GetRenderView()->GetGraphicsPipeline()->GetPipelineResources();

	if (!rendS3D->IsPostStereoEnabled())
	{
		return;
	}

	PROFILE_LABEL_SCOPE("POST_STEREO");

	CTexture* pSrcBackBufferTexture = m_pContext->GetSrcBackBufferTexture();

	// Mask near geometry (weapon)
	CTexture* pTmpMaskTex = pipelineResources.m_pTexSceneNormalsBent; // non-msaaed target
	CRY_ASSERT(pTmpMaskTex);
	CRY_ASSERT(pTmpMaskTex->GetWidth() == pSrcBackBufferTexture->GetWidth());
	CRY_ASSERT(pTmpMaskTex->GetHeight() == pSrcBackBufferTexture->GetHeight());
	CTexture* pZTexture = m_pContext->GetRenderView()->GetDepthTarget();

	const bool bReverseDepth = true;

	{
		PROFILE_LABEL_SCOPE("NEAR_MASK");

		CClearSurfacePass::Execute(pTmpMaskTex, Clr_Neutral);

		auto& pass = m_passNearMask;

		if (pass.IsDirty(pTmpMaskTex->GetID()))
		{
			static CCryNameTSCRC techName("StereoNearMask");
			pass.SetPrimitiveFlags(CRenderPrimitive::eFlags_None);
			pass.SetTechnique(CShaderMan::s_shPostEffects, techName, 0);

			int64 nRS = GS_DEPTHFUNC_LEQUAL;
			nRS = bReverseDepth ? ReverseDepthHelper::ConvertDepthFunc(nRS) : nRS;
			pass.SetState(nRS);

			pass.SetRenderTarget(0, pTmpMaskTex);
			pass.SetDepthTarget(pZTexture);
		}

		const float clipZ = CRenderer::CV_r_DrawNearZRange;
		pass.SetRequireWorldPos(true, clipZ);

		pass.BeginConstantUpdate();

		pass.Execute();
	}

	{
		auto& pass = m_passPostStereo;

		auto* leftDc  = rendS3D->GetEyeDisplayContext(CCamera::eEye_Left).first;
		auto* rightDc = rendS3D->GetEyeDisplayContext(CCamera::eEye_Right).first;
		if (!leftDc || !rightDc)
			return;

		auto* pLeftEyeTex = leftDc->GetCurrentBackBuffer();
		auto* pRightEyeTex = rightDc->GetCurrentBackBuffer();

		if (pass.IsDirty(pLeftEyeTex->GetID(), pRightEyeTex->GetID(), pSrcBackBufferTexture->GetID()))
		{
			static CCryNameTSCRC techName("PostStereo");
			pass.SetPrimitiveFlags(CRenderPrimitive::eFlags_ReflectShaderConstants_PS);
			pass.SetPrimitiveType(CRenderPrimitive::ePrim_ProceduralTriangle);
			pass.SetTechnique(CShaderMan::s_shPostEffects, techName, 0);
			pass.SetState(GS_NODEPTHTEST);

			pass.SetRenderTarget(0, pLeftEyeTex);
			pass.SetRenderTarget(1, pRightEyeTex);
			pass.SetDepthTarget(pZTexture);

			pass.SetTexture(0, pSrcBackBufferTexture);
			pass.SetTexture(1, pipelineResources.m_pTexLinearDepth);
			pass.SetTexture(2, pTmpMaskTex);

			pass.SetSampler(0, m_samplerLinearMirror);
			pass.SetSampler(1, EDefaultSamplerStates::PointClamp);
		}

		pass.BeginConstantUpdate();

		const auto& viewInfo = m_pContext->GetRenderView()->GetViewInfo(CCamera::eEye_Left);

		const float viewportScaleX = rd->m_CurViewportScale.x;
		const float viewportScaleY = rd->m_CurViewportScale.y;

		const float maxParallax = rendS3D->GetMaxSeparationScene();
		const float screenDist = rendS3D->GetZeroParallaxPlaneDist() / viewInfo.farClipPlane;
		const float nearGeoShift = rendS3D->GetNearGeoShift() / viewInfo.farClipPlane;
		const float nearGeoScale = rendS3D->GetNearGeoScale();

		static CCryNameR pParamName0("StereoParams");
		Vec4 stereoParams(maxParallax, screenDist, nearGeoShift, nearGeoScale);
		pass.SetConstant(pParamName0, stereoParams);

		static CCryNameR pParamName2("HPosScale");
		Vec4 hposScale(viewportScaleX, viewportScaleY, 0.0f, 0.0f);
		pass.SetConstant(pParamName2, hposScale);

		pass.Execute();
	}
}

//////////////////////////////////////////////////////////////////////////

CKillCameraPass::~CKillCameraPass()
{
	SAFE_RELEASE(m_pNoiseTex);
}

void CKillCameraPass::Init(CPostEffectContext* p)
{
	m_pContext = p;

	CRY_ASSERT(m_pNoiseTex == nullptr);
	m_pNoiseTex = CTexture::ForName("%ENGINE%/EngineAssets/Textures/vector_noise.dds", FT_DONT_STREAM, eTF_Unknown);
}

void CKillCameraPass::Execute()
{
	const auto* pPostEffect = m_pContext->GetPostEffect(EPostEffectID::KillCamera);
	if (pPostEffect)
	{
		PROFILE_LABEL_SCOPE("KILL_CAMERA");

		CD3D9Renderer* const RESTRICT_POINTER rd = gcpRendD3D;

		const auto& pe = *static_cast<const CFilterKillCamera*>(pPostEffect);

		auto& pass = m_passKillCameraFilter;

		CTexture* pSrcTex = m_pContext->GetSrcBackBufferTexture();
		CTexture* pDsttex = m_pContext->GetDstBackBufferTexture();

		if (pass.IsDirty(pDsttex->GetID(), pSrcTex->GetID()))
		{
			static CCryNameTSCRC techName("KillCameraFilter");
			pass.SetPrimitiveFlags(CRenderPrimitive::eFlags_ReflectShaderConstants_PS);
			pass.SetPrimitiveType(CRenderPrimitive::ePrim_ProceduralTriangle);
			pass.SetTechnique(CShaderMan::s_shPostEffectsGame, techName, 0);
			pass.SetState(GS_NODEPTHTEST | GS_BLSRC_SRCALPHA | GS_BLDST_ONEMINUSSRCALPHA);

			pass.SetRenderTarget(0, pDsttex);

			pass.SetTexture(0, pSrcTex);
			pass.SetTexture(1, m_pNoiseTex);

			pass.SetSampler(0, EDefaultSamplerStates::PointClamp);
			pass.SetSampler(1, EDefaultSamplerStates::PointWrap);

			pass.SetRequirePerViewConstantBuffer(true);
		}

		pass.BeginConstantUpdate();

		// update constant buffer
		{
			float grainStrength = pe.m_pGrainStrength->GetParam();
			Vec4 chromaShift = pe.m_pChromaShift->GetParamVec4(); // xyz = offset, w = strength
			Vec4 vignette = pe.m_pVignette->GetParamVec4();       // xy = screen scale, z = radius, w = blind noise vignette scale
			Vec4 colorScale = pe.m_pColorScale->GetParamVec4();

			Vec2 overscanBorders = Vec2(0.0f, 0.0f);
			rd->EF_Query(EFQ_OverscanBorders, overscanBorders);

			// Scale vignette with overscan borders
			const float vignetteOverscanMaxValue = 4.0f;
			const Vec2 vignetteOverscanScalar = Vec2(1.0f, 1.0f) + (overscanBorders * vignetteOverscanMaxValue);
			vignette.x *= vignetteOverscanScalar.x;
			vignette.y *= vignetteOverscanScalar.y;

			float inverseVignetteRadius = 1.0f / clamp_tpl<float>(vignette.z * 2.0f, 0.001f, 2.0f);
			Vec2 vignetteScreenScale(max(vignette.x, 0.0f), max(vignette.y, 0.0f));

			// Blindness
			Vec4 blindness = pe.m_pBlindness->GetParamVec4(); // x = blind duration, y = blind fade out duration, z = blindness grey scale, w = blind noise min scale
			float blindDuration = max(blindness.x, 0.0f);
			float blindFadeOutDuration = max(blindness.y, 0.0f);
			float blindGreyScale = clamp_tpl<float>(blindness.z, 0.0f, 1.0f);
			float blindNoiseMinScale = clamp_tpl<float>(blindness.w, 0.0f, 10.0f);
			float blindNoiseVignetteScale = clamp_tpl<float>(vignette.w, 0.0f, 10.0f);

			float blindAmount = 0.0f;
			if (pe.m_blindTimer < blindDuration)
			{
				blindAmount = 1.0f;
			}
			else
			{
				float blindFadeOutTimer = pe.m_blindTimer - blindDuration;
				if (blindFadeOutTimer < blindFadeOutDuration)
				{
					blindAmount = 1.0f - (blindFadeOutTimer / blindFadeOutDuration);
				}
			}

			// TODO: move to post effect m_pContext->
			int width = 0;
			int height = 0;
			if (m_pContext->GetRenderView())
			{
				const SRenderViewport& viewport = m_pContext->GetRenderView()->GetViewport();
				width = viewport.width;
				height = viewport.height;
			}

			// Set PS default params
			const int32 PARAM_COUNT = 4;
			Vec4 pParams[PARAM_COUNT];

			// psParams[0] - xy = Rand lookup, zw = vignetteScreenScale * invRadius
			pParams[0].x = cry_random(0, 1023) / (float)width;
			pParams[0].y = cry_random(0, 1023) / (float)height;
			pParams[0].z = vignetteScreenScale.x * inverseVignetteRadius;
			pParams[0].w = vignetteScreenScale.y * inverseVignetteRadius;

			// psParams[1] - xyz = color scale, w = grain strength
			pParams[1].x = colorScale.x;
			pParams[1].y = colorScale.y;
			pParams[1].z = colorScale.z;
			pParams[1].w = grainStrength;

			// psParams[2] - xyz = chroma shift, w = chroma shift color strength
			pParams[2] = chromaShift;

			// psParams[3] - x = blindAmount, y = blind grey scale, z = blindNoiseVignetteScale, w = blindNoiseMinScale
			pParams[3].x = blindAmount;
			pParams[3].y = blindGreyScale;
			pParams[3].z = blindNoiseVignetteScale;
			pParams[3].w = blindNoiseMinScale;

			static CCryNameR pParamName("psParams");
			pass.SetConstantArray(pParamName, pParams, PARAM_COUNT);
		}

		pass.Execute();
	}
}

//////////////////////////////////////////////////////////////////////////

CScreenBloodPass::~CScreenBloodPass()
{
	SAFE_RELEASE(m_pWaterDropletsBumpTex);
}

void CScreenBloodPass::Init(CPostEffectContext* p)
{
	m_pContext = p;

	CRY_ASSERT(m_pWaterDropletsBumpTex == nullptr);
	m_pWaterDropletsBumpTex = CTexture::ForName("%ENGINE%/EngineAssets/Textures/water_droplets.dds", FT_DONT_STREAM, eTF_Unknown);
}

void CScreenBloodPass::Execute()
{
	const CEffectParam* pAmount = m_pContext->GetEffectParamByName("ScreenBlood_Amount");
	CRY_ASSERT(pAmount != nullptr);

	const CEffectParam* pBorder = m_pContext->GetEffectParamByName("ScreenBlood_Border");
	CRY_ASSERT(pBorder != nullptr);

	if (!pAmount || !pBorder)
	{
		return;
	}

	PROFILE_LABEL_SCOPE("SCREEN BLOOD");

	CD3D9Renderer* const RESTRICT_POINTER rd = gcpRendD3D;

	auto& pass = m_passScreenBlood;

	CTexture* pDstTex = m_pContext->GetDstBackBufferTexture();

	if (pass.IsDirty(pDstTex->GetID()))
	{
		static CCryNameTSCRC techName("ScreenBlood");
		pass.SetPrimitiveFlags(CRenderPrimitive::eFlags_ReflectShaderConstants_PS);
		pass.SetPrimitiveType(CRenderPrimitive::ePrim_ProceduralTriangle);
		pass.SetTechnique(CShaderMan::s_shPostEffectsGame, techName, 0);
		pass.SetState(GS_NODEPTHTEST | GS_BLSRC_DSTCOL | GS_BLDST_SRCALPHA);

		pass.SetRenderTarget(0, pDstTex);

		pass.SetTexture(0, m_pWaterDropletsBumpTex);

		pass.SetSampler(0, EDefaultSamplerStates::TrilinearWrap);

		pass.SetRequirePerViewConstantBuffer(true);
	}

	pass.BeginConstantUpdate();

	// Border params
	const Vec4 borderParams = pBorder->GetParamVec4();
	const float borderRange = borderParams.z;
	const Vec2 borderOffset = Vec2(borderParams.x, borderParams.y);
	const float alpha = borderParams.w;

	Vec2 overscanBorders = Vec2(0.0f, 0.0f);
	rd->EF_Query(EFQ_OverscanBorders, overscanBorders);

	// Use overscan borders to scale blood thickness around screen
	const float overscanScalar = 3.0f;
	overscanBorders = Vec2(1.0f, 1.0f) + ((overscanBorders + borderOffset) * overscanScalar);

	const float borderScale = max(0.2f, borderRange - (pAmount->GetParam() * borderRange));
	Vec4 pParams = Vec4(overscanBorders.x, overscanBorders.y, alpha, borderScale);
	static CCryNameR pParamName("psParams");
	pass.SetConstant(pParamName, pParams);

	pass.Execute();
}

//////////////////////////////////////////////////////////////////////////

void CScreenFaderPass::Init(CPostEffectContext* p)
{
	m_pContext = p;
}

void CScreenFaderPass::Execute()
{
	const CEffectParam* pColor = m_pContext->GetEffectParamByName("ScreenFader_Color");
	CRY_ASSERT(pColor != nullptr);

	if (!pColor)
	{
		return;
	}

	PROFILE_LABEL_SCOPE("SCREEN FADER");

	auto& pass = m_passScreenFader;
	const Vec4& color = pColor->GetParamVec4();

	CTexture* pDstTex = m_pContext->GetDstBackBufferTexture();

	if (pass.IsDirty(pDstTex->GetID()))
	{
		static CCryNameTSCRC techTexToTex("TextureToTextureTinted");
		pass.SetPrimitiveFlags(CRenderPrimitive::eFlags_ReflectShaderConstants_PS);
		pass.SetPrimitiveType(CRenderPrimitive::ePrim_ProceduralTriangle);
		pass.SetTechnique(CShaderMan::s_shPostEffects, techTexToTex, 0);
		pass.SetState(GS_NODEPTHTEST | GS_BLSRC_SRCALPHA | GS_BLDST_ONEMINUSSRCALPHA);

		pass.SetRenderTarget(0, pDstTex);

		pass.SetTexture(0, CRendererResources::s_ptexWhite);

		pass.SetSampler(0, EDefaultSamplerStates::PointClamp);

		pass.SetRequirePerViewConstantBuffer(true);
	}

	pass.BeginConstantUpdate();

	static CCryNameR paramName("texToTexParams2");
	pass.SetConstant(paramName, color);

	pass.Execute();
}

//////////////////////////////////////////////////////////////////////////

void CHudSilhouettesPass::Init(CPostEffectContext* p)
{
	m_pContext = p;
}

void CHudSilhouettesPass::Execute()
{
	const CEffectParam* pAmount = m_pContext->GetEffectParamByName("HudSilhouettes_Amount");
	CRY_ASSERT(pAmount != nullptr);

	const CEffectParam* pType = m_pContext->GetEffectParamByName("HudSilhouettes_Type");
	CRY_ASSERT(pType != nullptr);

	const CEffectParam* pFillStr = m_pContext->GetEffectParamByName("HudSilhouettes_FillStr");
	CRY_ASSERT(pFillStr != nullptr);

	if (!pAmount || !pType || !pFillStr)
	{
		return;
	}

	PROFILE_LABEL_SCOPE("HUD_SILHOUETTES");

	// Render highlighted geometry
	if (CRenderer::CV_r_customvisions == 1
	    || CRenderer::CV_r_customvisions == 3)
	{
		auto* pSceneCustom = m_pContext->GetRenderView()->GetGraphicsPipeline()->GetStage<CSceneCustomStage>();
		if (pSceneCustom)
		{
			pSceneCustom->ExecuteSilhouettePass();
		}
	}

	const float fBlendParam = clamp_tpl<float>(pAmount->GetParam(), 0.0f, 1.0f);
	const float fType = pType->GetParam();
	const float fFillStrength = pFillStr->GetParam();

	// Render silhouettes
	switch (CRenderer::CV_r_customvisions)
	{
	case 2:
		// These are forward rendered so do nothing
		break;
	case 1:
	case 3:
		// use optimized version for all
		ExecuteDeferredSilhouettesOptimised(*m_pContext, fBlendParam, fType, fFillStrength);
		break;
	default:
		// do nothing
		break;
	}
}

void CHudSilhouettesPass::ExecuteDeferredSilhouettesOptimised(const CPostEffectContext& context, float fBlendParam, float fType, float fFillStrength)
{
	const bool bHasSilhouettesToRender = (m_pContext->GetRenderView()->GetBatchFlags(EFSLIST_CUSTOM) & FB_CUSTOM_RENDER) ? true : false;
	CGraphicsPipelineResources& pipelineResources = m_pContext->GetRenderView()->GetGraphicsPipeline()->GetPipelineResources();

	if (bHasSilhouettesToRender)
	{
		PROFILE_LABEL_SCOPE("DEFERRED_SILHOUETTES_PASS");

		CTexture* pSilTex = pipelineResources.m_pTexSceneNormalsMap;
		CTexture* pDstTex = m_pContext->GetDstBackBufferTexture();

		const int flags = FT_USAGE_RENDERTARGET | FT_NOMIPS;
		SDynTexture* pTmpTex = new SDynTexture(pSilTex->GetWidth() >> 1, pSilTex->GetHeight() >> 1, Clr_Empty, eTF_R8G8B8A8, eTT_2D, flags, "HudSilhouettesTempRT");
		pTmpTex->Update(pSilTex->GetWidth() >> 1, pSilTex->GetHeight() >> 1);

		// Down Sample
		m_passStrechRect.Execute(pSilTex, pTmpTex->m_pTexture);

		auto& pass = m_passDeferredSilhouettesOptimised;
		if (pass.IsDirty(pDstTex->GetID(), pTmpTex->m_pTexture->GetID()))
		{
			static CCryNameTSCRC techName("DeferredSilhouettesOptimised");
			pass.SetTechnique(CShaderMan::s_shPostEffectsGame, techName, 0);
			pass.SetState(GS_NODEPTHTEST | GS_BLSRC_ONE | GS_BLDST_ONE | GS_NOCOLMASK_A);

			pass.SetRenderTarget(0, pDstTex);

			pass.SetTexture(0, pTmpTex->m_pTexture);
			pass.SetSampler(0, EDefaultSamplerStates::LinearClamp);

			pass.SetRequirePerViewConstantBuffer(true);
		}

		pass.BeginConstantUpdate();

		// Set vs params
		const float uvOffset = 1.5f;
		Vec4 vsParams = Vec4(uvOffset, 0.0f, 0.0f, 0.0f);
		static CCryNameR vsParamName("vsParams");
		pass.SetConstant(vsParamName, vsParams, eHWSC_Vertex);

		// Set ps params
		const float fillStrength = fFillStrength;
		const float silhouetteBoost = 1.7f;
		const float silhouetteBrightness = 1.333f;
		const float focusReduction = 0.33f;
		const float silhouetteAlpha = 0.8f;
		const bool bBinocularsActive = (!fType);
		const float silhouetteStrength = (bBinocularsActive ? 1.0f : (fBlendParam * focusReduction)) * silhouetteAlpha;

		Vec4 psParams;
		psParams.x = silhouetteStrength;
		psParams.y = silhouetteBoost;
		psParams.z = silhouetteBrightness;
		psParams.w = fillStrength;

		static CCryNameR psParamName("psParams");
		pass.SetConstant(psParamName, psParams, eHWSC_Pixel);

		pass.Execute();

		SAFE_DELETE(pTmpTex);
	}
}

//////////////////////////////////////////////////////////////////////////
