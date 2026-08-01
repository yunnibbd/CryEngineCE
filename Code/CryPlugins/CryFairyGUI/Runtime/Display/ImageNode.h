#pragma once

#include "DisplayObject.h"
#include "../Rendering/RenderTypes.h"

namespace Cry::FairyGUI
{
class CImageNode : public CDisplayObject
{
public:
	void SetTextureRegion(const FTextureRegion& region) { m_region = region; MarkDirty(EDirtyFlag::Visual); }
	const FTextureRegion& TextureRegion() const { return m_region; }
	void SetColor(const FColor& color) { m_color = color; MarkDirty(EDirtyFlag::Visual); }
	const FColor& Color() const { return m_color; }
	void SetFlip(bool horizontal, bool vertical)
	{
		m_flipHorizontal = horizontal;
		m_flipVertical = vertical;
		MarkDirty(EDirtyFlag::Visual);
	}
	void SetFill(EFillMethod method, uint8_t origin, bool clockwise, float amount)
	{
		m_fillMethod = method;
		m_fillOrigin = origin;
		m_fillClockwise = clockwise;
		m_fillAmount = amount;
		MarkDirty(EDirtyFlag::Visual);
	}
	EFillMethod FillMethod() const { return m_fillMethod; }
	uint8_t FillOrigin() const { return m_fillOrigin; }
	bool FillClockwise() const { return m_fillClockwise; }
	float FillAmount() const { return m_fillAmount; }
	void SetContentBounds(const FRect& bounds)
	{
		m_contentBounds = bounds;
		m_hasContentBounds = true;
		MarkDirty(EDirtyFlag::Visual);
	}
	void ClearContentBounds()
	{
		m_hasContentBounds = false;
		MarkDirty(EDirtyFlag::Visual);
	}
	FRect ContentBounds() const { return m_hasContentBounds ? m_contentBounds : LocalBounds(); }

protected:
	void OnRender(CDrawList& drawList, const FClipState& clip) override;

private:
	FTextureRegion m_region;
	FColor m_color;
	FRect m_contentBounds;
	EFillMethod m_fillMethod = EFillMethod::None;
	uint8_t m_fillOrigin = 0;
	float m_fillAmount = 1.0f;
	bool m_flipHorizontal = false;
	bool m_flipVertical = false;
	bool m_fillClockwise = true;
	bool m_hasContentBounds = false;
};
}
