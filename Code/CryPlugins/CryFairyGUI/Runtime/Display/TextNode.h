#pragma once

#include "Container.h"
#include "../Text/TextLayout.h"

#include <algorithm>
#include <cmath>

namespace Cry::FairyGUI
{
class CTextNode final : public CContainer
{
public:
	explicit CTextNode(IFontBackend* pFontBackend = nullptr) : m_pFontBackend(pFontBackend) {}
	void SetText(std::string text)
	{
		ClearInlineDisplayObjects();
		m_text = std::move(text); m_richRuns.clear(); m_layoutDirty = true;
		MarkDirty(EDirtyFlag::Layout | EDirtyFlag::Visual);
	}
	void SetRichRuns(std::vector<FTextLayoutRun> runs)
	{
		ClearInlineDisplayObjects();
		m_richRuns = std::move(runs);
		m_inlineDisplayObjects.resize(m_richRuns.size());
		m_layoutDirty = true;
		MarkDirty(EDirtyFlag::Layout | EDirtyFlag::Visual);
	}
	bool SetInlineDisplayObject(size_t runIndex, const std::shared_ptr<CDisplayObject>& displayObject)
	{
		if (!displayObject || runIndex >= m_inlineDisplayObjects.size()) return false;
		if (m_inlineDisplayObjects[runIndex])
			RemoveChild(m_inlineDisplayObjects[runIndex].get());
		if (!AddChild(displayObject)) return false;
		m_inlineDisplayObjects[runIndex] = displayObject;
		MarkDirty(EDirtyFlag::Layout | EDirtyFlag::Visual);
		return true;
	}
	void ClearInlineDisplayObjects()
	{
		RemoveAllChildren();
		m_inlineDisplayObjects.clear();
	}
	void SetFontFamily(std::string family)
	{
		m_fontFamily = std::move(family); m_layoutDirty = true; MarkDirty(EDirtyFlag::Visual);
	}
	void SetFontSize(float size)
	{
		m_fontSize = size; m_layoutDirty = true; MarkDirty(EDirtyFlag::Layout | EDirtyFlag::Visual);
	}
	void SetFontScale(float scale)
	{
		scale = std::max(0.01f, std::min(1.0f, scale));
		if (std::fabs(m_fontScale - scale) <= 0.0001f) return;
		m_fontScale = scale; m_layoutDirty = true;
		MarkDirty(EDirtyFlag::Layout | EDirtyFlag::Visual);
	}
	void SetColor(const FColor& color)
	{
		m_color = color; m_layoutDirty = true; MarkDirty(EDirtyFlag::Visual);
	}
	void SetAlignment(uint8_t horizontal, uint8_t vertical)
	{
		m_horizontalAlign = horizontal; m_verticalAlign = vertical; MarkDirty(EDirtyFlag::Layout);
	}
	void SetSpacing(float letter, float line)
	{
		m_letterSpacing = letter; m_lineSpacing = line; m_layoutDirty = true;
		MarkDirty(EDirtyFlag::Layout);
	}
	void SetStyle(bool bold, bool italic, bool underline, bool singleLine)
	{
		m_bold = bold; m_italic = italic; m_underline = underline;
		m_singleLine = singleLine; m_layoutDirty = true; MarkDirty(EDirtyFlag::Visual);
	}
	void SetOutline(bool enabled, const FColor& color = {}, float size = 0.0f)
	{
		m_outlineEnabled = enabled && size > 0.0f;
		m_outlineColor = color;
		m_outlineSize = size;
		MarkDirty(EDirtyFlag::Layout | EDirtyFlag::Visual);
	}
	void SetShadow(bool enabled, const FColor& color = {}, const FVec2& offset = {})
	{
		m_shadowEnabled = enabled;
		m_shadowColor = color;
		m_shadowOffset = offset;
		MarkDirty(EDirtyFlag::Layout | EDirtyFlag::Visual);
	}
	bool Measure(float maximumWidth, FVec2& outSize) const;
	void SetEditingState(bool active, size_t selectionStart, size_t selectionLength)
	{
		m_editing = active; m_selectionStart = selectionStart;
		m_selectionLength = selectionLength; MarkDirty(EDirtyFlag::Visual);
	}
	const FColor& Color() const { return m_color; }
	float FontSize() const { return m_fontSize; }
	float FontScale() const { return m_fontScale; }
	const std::string& FontFamily() const { return m_fontFamily; }
	bool OutlineEnabled() const { return m_outlineEnabled; }
	const FColor& OutlineColor() const { return m_outlineColor; }
	float OutlineSize() const { return m_outlineSize; }

protected:
	void OnRender(CDrawList& drawList, const FClipState& clip) override;

private:
	IFontBackend* m_pFontBackend = nullptr;
	std::string m_text;
	std::string m_fontFamily;
	std::vector<FTextLayoutRun> m_richRuns;
	std::vector<std::shared_ptr<CDisplayObject>> m_inlineDisplayObjects;
	std::vector<FTextLayoutRun> m_layoutRunsScratch;
	FTextLayoutResult m_layoutCache;
	float m_layoutWidth = -1.0f;
	float m_layoutRasterScale = -1.0f;
	FColor m_color;
	float m_fontSize = 16.0f;
	float m_fontScale = 1.0f;
	float m_letterSpacing = 0.0f;
	float m_lineSpacing = 0.0f;
	uint8_t m_horizontalAlign = 0;
	uint8_t m_verticalAlign = 0;
	bool m_singleLine = false;
	bool m_bold = false;
	bool m_italic = false;
	bool m_underline = false;
	bool m_outlineEnabled = false;
	bool m_shadowEnabled = false;
	bool m_editing = false;
	bool m_layoutDirty = true;
	FColor m_outlineColor;
	FColor m_shadowColor;
	float m_outlineSize = 0.0f;
	FVec2 m_shadowOffset;
	size_t m_selectionStart = 0;
	size_t m_selectionLength = 0;
};
}
