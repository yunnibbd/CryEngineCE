#pragma once

#include "Common/GraphicsPipelineStage.h"
#include "Common/FullscreenPass.h"
#include "Common/UtilityPasses.h"

class CMyCustomTintStage final : public CGraphicsPipelineStage
{
public:
	static const EGraphicsPipelineStage StageID = eStage_MyCustomTint;

	explicit CMyCustomTintStage(CGraphicsPipeline& graphicsPipeline)
		: CGraphicsPipelineStage(graphicsPipeline)
		, m_copyPass(&graphicsPipeline)
		, m_pass(&graphicsPipeline)
	{
	}

	bool IsStageActive(EShaderRenderingFlags flags) const final
	{
		return true;
	}

	void Execute(const ColorF& tintColor = ColorF(1.0f, 0.5f, 0.5f, 1.0f));

private:
	CStretchRectPass m_copyPass;
	CFullscreenPass  m_pass;
};