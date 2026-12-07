// Copyright 2017-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include "Common/GraphicsPipelineStage.h"
#include "Common/FullscreenPass.h"

class CMobileCompositionStage : public CGraphicsPipelineStage
{
public:
	static const EGraphicsPipelineStage StageID = eStage_MobileComposition;

	CMobileCompositionStage(CGraphicsPipeline& graphicsPipeline)
		: CGraphicsPipelineStage(graphicsPipeline)
#if !(CRY_PLATFORM_ANDROID && CRY_RENDERER_VULKAN)
		, m_passDepthDownsample2(&graphicsPipeline)
		, m_passDepthDownsample4(&graphicsPipeline)
		, m_passDepthDownsample8(&graphicsPipeline)
#endif
		, m_passLighting(&graphicsPipeline)
#if CRY_PLATFORM_ANDROID && CRY_RENDERER_VULKAN
		, m_passSunLighting(&graphicsPipeline)
#endif
#if CRY_PLATFORM_ANDROID
		, m_passOcean(&graphicsPipeline)
#endif
#if CRY_PLATFORM_ANDROID && CRY_RENDERER_VULKAN
		, m_passExposure(&graphicsPipeline)
#endif
		, m_passTonemappingTAA(&graphicsPipeline) {}

	void Init() final;
	void ExecuteDeferredLighting();
#if CRY_PLATFORM_ANDROID
	bool HasVisibleOcean() const;
	void ExecuteOcean();
#endif
	void ExecutePostProcessing(CTexture* pOutput);

private:
#if CRY_PLATFORM_ANDROID && CRY_RENDERER_VULKAN
	CTexture* UpdateExposure(const Vec4 hdrParams[5]);
#endif

#if !(CRY_PLATFORM_ANDROID && CRY_RENDERER_VULKAN)
	CDepthDownsamplePass m_passDepthDownsample2;
	CDepthDownsamplePass m_passDepthDownsample4;
	CDepthDownsamplePass m_passDepthDownsample8;
#endif

	CFullscreenPass      m_passLighting;
#if CRY_PLATFORM_ANDROID && CRY_RENDERER_VULKAN
	CFullscreenPass      m_passSunLighting;
#endif
#if CRY_PLATFORM_ANDROID
	CFullscreenPass      m_passOcean;
	_smart_ptr<CTexture> m_pOceanNormal;
	_smart_ptr<CTexture> m_pOceanFoam;
	CTexture*            m_pOceanEnvironment = nullptr;
#endif
#if CRY_PLATFORM_ANDROID && CRY_RENDERER_VULKAN
	CFullscreenPass      m_passExposure;
	uint32               m_exposureTextureIndex = 0;
	bool                 m_hasExposure = false;
#endif
	CFullscreenPass      m_passTonemappingTAA;
};
