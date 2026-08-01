#include "Stage.h"

#include <algorithm>

namespace Cry::FairyGUI
{
void CStage::SetViewport(uint32_t width, uint32_t height, float dpiScale)
{
	m_viewportWidth = std::max<uint32_t>(1, width);
	m_viewportHeight = std::max<uint32_t>(1, height);
	m_dpiScale = std::max(0.01f, dpiScale);
}

void CStage::BuildFrame(uint64_t frameId, CDrawList& drawList, FRenderFrame& frame)
{
	drawList.Clear();
	Render(drawList);
	frame.frameId = frameId;
	frame.viewportWidth = m_viewportWidth;
	frame.viewportHeight = m_viewportHeight;
	frame.dpiScale = m_dpiScale;
	frame.safeArea = m_safeArea;
	frame.colorSpace = m_colorSpace;
	frame.renderTarget = m_renderTarget;
}
}
