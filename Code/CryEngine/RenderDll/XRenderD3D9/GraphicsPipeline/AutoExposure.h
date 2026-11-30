// Copyright 2015-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include "Common/GraphicsPipelineStage.h"
#include "Common/FullscreenPass.h"

class CAutoExposureStage : public CGraphicsPipelineStage
{
public:
	static const EGraphicsPipelineStage StageID = eStage_AutoExposure;

	CAutoExposureStage(CGraphicsPipeline& graphicsPipeline)
		: CGraphicsPipelineStage(graphicsPipeline)
		, m_passLuminanceInitial(&graphicsPipeline)
	{
		for (auto& pass : m_passLuminanceIteration)
			pass.SetGraphicsPipeline(&graphicsPipeline);
		for (auto& pass : m_passAutoExposure)
			pass.SetGraphicsPipeline(&graphicsPipeline);
	}

	bool IsStageActive(EShaderRenderingFlags flags) const final
	{
		return RenderView()->GetCurrentEye() != CCamera::eEye_Right;
	}

	void Execute();

private:
	void MeasureLuminance();
	void AdjustExposure();

private:
	CFullscreenPass m_passLuminanceInitial;
	CFullscreenPass m_passLuminanceIteration[NUM_HDR_TONEMAP_TEXTURES];
#if defined(CRY_RENDERER_WEBGPU)
	std::array<CFullscreenPass, std::extent<decltype(CRendererResources::s_ptexHDRAdaptedLuminanceCur)>::value> m_passAutoExposure;
#else
	std::array<CFullscreenPass, 1> m_passAutoExposure;
#endif
};
