#pragma once

#include "Container.h"

namespace Cry::FairyGUI
{
class CStage final : public CContainer
{
public:
	void SetViewport(uint32_t width, uint32_t height, float dpiScale);
	void SetSafeArea(const FInsets& safeArea) { m_safeArea = safeArea; }
	void SetColorSpace(FRenderFrame::EColorSpace colorSpace) { m_colorSpace = colorSpace; }
	void SetRenderTarget(FRenderTargetHandle renderTarget) { m_renderTarget = renderTarget; }
	uint32_t ViewportWidth() const { return m_viewportWidth; }
	uint32_t ViewportHeight() const { return m_viewportHeight; }
	float DpiScale() const { return m_dpiScale; }
	void BuildFrame(uint64_t frameId, CDrawList& drawList, FRenderFrame& frame);

private:
	uint32_t m_viewportWidth = 1;
	uint32_t m_viewportHeight = 1;
	float m_dpiScale = 1.0f;
	FInsets m_safeArea;
	FRenderFrame::EColorSpace m_colorSpace = FRenderFrame::EColorSpace::Srgb;
	FRenderTargetHandle m_renderTarget = 0;
};
}
