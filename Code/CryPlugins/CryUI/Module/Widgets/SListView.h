#pragma once

#include "Framework/SWidget.h"
#include "Rendering/UIFontService.h"
#include "Core/UIStyle.h"

#include <vector>
#include <string>
#include <functional>
#include <algorithm>

namespace CryUI
{

class SListView : public SWidget
{
public:
	void ApplyStyle(const FListViewStyle& style)
	{
		m_backgroundColor = style.backgroundColor;
		m_rowColor = style.rowColor;
		m_rowHoverColor = style.rowHoverColor;
		m_rowSelectedColor = style.rowSelectedColor;
		m_borderColor = style.borderColor;
		m_focusedBorderColor = style.focusedBorderColor;
		m_textColor = style.textColor;
		m_selectedTextColor = style.selectedTextColor;

		m_fontName = style.fontName;
		m_fontSize = std::max(1.0f, style.fontSize);
		m_textWrap = style.wrapText;
		m_textMultiline = style.multilineText;
		m_charWidthScale = std::max(0.1f, style.charWidthScale);
		m_proportional = style.proportional;

		m_borderThickness = std::max(1.0f, style.borderThickness);
		m_rowHeight = std::max(16.0f, style.rowHeight);
		m_itemPaddingX = std::max(0.0f, style.itemPaddingX);
		m_itemPaddingY = std::max(0.0f, style.itemPaddingY);
		m_wheelScrollAmount = std::max(1.0f, style.wheelScrollAmount);
	}

	void SetItems(const std::vector<std::string>& items)
	{
		m_items = items;
		m_hoveredIndex = -1;
		m_pressedIndex = -1;

		if (m_selectedIndex >= static_cast<int>(m_items.size()))
		{
			m_selectedIndex = -1;
		}

		ClampScrollOffset();
	}

	void AddItem(const std::string& item)
	{
		m_items.push_back(item);
		ClampScrollOffset();
	}

	void ClearItems()
	{
		m_items.clear();
		m_selectedIndex = -1;
		m_hoveredIndex = -1;
		m_pressedIndex = -1;
		m_scrollOffset = 0.0f;
	}

	const std::vector<std::string>& GetItems() const
	{
		return m_items;
	}

	void SetSelectedIndex(int index)
	{
		SelectIndex(index, true);
	}

	int GetSelectedIndex() const
	{
		return m_selectedIndex;
	}

	const std::string* GetSelectedItem() const
	{
		if (m_selectedIndex < 0 || m_selectedIndex >= static_cast<int>(m_items.size()))
			return nullptr;

		return &m_items[m_selectedIndex];
	}

	void SetOnSelectionChanged(const std::function<void(int, const std::string&)>& callback)
	{
		m_onSelectionChanged = callback;
	}

	void SetOnItemDoubleClicked(const std::function<void(int, const std::string&)>& callback)
	{
		m_onItemDoubleClicked = callback;
	}

	virtual bool SupportsKeyboardFocus() const override
	{
		return true;
	}

	virtual void OnFocusReceived() override
	{
		m_focused = true;
	}

	virtual void OnFocusLost() override
	{
		m_focused = false;
		m_pressedIndex = -1;
	}

	virtual FVector2f ComputeDesiredSize() const override
	{
		const float visibleRows = std::min<float>(8.0f, std::max<float>(1.0f, static_cast<float>(m_items.size())));
		return FVector2f(220.0f, visibleRows * m_rowHeight + 2.0f);
	}

	virtual void Tick(float deltaTime) override
	{
		m_elapsedTime += deltaTime;
	}

	virtual FReply OnMouseMove(const FPointerEvent& event) override
	{
		if (!HitTest(event.screenPosition))
		{
			m_hoveredIndex = -1;
			return FReply::Unhandled();
		}

		m_hoveredIndex = HitTestItemIndex(event.screenPosition);
		return FReply::Handled();
	}

	virtual FReply OnMouseButtonDown(const FPointerEvent& event) override
	{
		if (!HitTest(event.screenPosition))
			return FReply::Unhandled();

		const int hitIndex = HitTestItemIndex(event.screenPosition);
		m_pressedIndex = hitIndex;

		if (hitIndex >= 0)
		{
			SelectIndex(hitIndex, true);

			const bool isDoubleClick =
				(hitIndex == m_lastClickedIndex) &&
				((m_elapsedTime - m_lastClickTime) <= m_doubleClickThreshold);

			m_lastClickedIndex = hitIndex;
			m_lastClickTime = m_elapsedTime;

			if (isDoubleClick && m_onItemDoubleClicked)
			{
				m_onItemDoubleClicked(hitIndex, m_items[hitIndex]);
			}
		}

		return FReply::Handled();
	}

	virtual FReply OnMouseButtonUp(const FPointerEvent& event) override
	{
		if (m_pressedIndex >= 0)
		{
			m_pressedIndex = -1;
			return FReply::Handled();
		}

		return FReply::Unhandled();
	}

	virtual FReply OnMouseWheel(const FPointerEvent& event) override
	{
		if (!HitTest(event.screenPosition))
			return FReply::Unhandled();

		ScrollBy(-event.wheelDelta * m_wheelScrollAmount);
		return FReply::Handled();
	}

	virtual void Paint(FDrawList& drawList, int layer) override
	{
		const FRect outer = m_geometry.ToRect();
		const float opacity = std::max(0.0f, std::min(GetRenderOpacity(), 1.0f));

		FColor bg = m_backgroundColor;
		bg.a *= opacity;
		drawList.Add(FDrawElement::MakeBox(outer, bg, layer));

		{
			const float t = m_borderThickness;
			FColor border = m_focused ? m_focusedBorderColor : m_borderColor;
			border.a *= opacity;

			drawList.Add(FDrawElement::MakeBox(FRect(outer.x, outer.y, outer.w, t), border, layer + 1));
			drawList.Add(FDrawElement::MakeBox(FRect(outer.x, outer.y + outer.h - t, outer.w, t), border, layer + 1));
			drawList.Add(FDrawElement::MakeBox(FRect(outer.x, outer.y, t, outer.h), border, layer + 1));
			drawList.Add(FDrawElement::MakeBox(FRect(outer.x + outer.w - t, outer.y, t, outer.h), border, layer + 1));
		}

		drawList.PushClipRect(outer);

		const int itemCount = static_cast<int>(m_items.size());

		for (int i = 0; i < itemCount; ++i)
		{
			FRect rowRect = GetItemRect(i);

			if ((rowRect.y + rowRect.h) < outer.y || rowRect.y > (outer.y + outer.h))
				continue;

			FColor rowColor = m_rowColor;
			FColor textColor = m_textColor;

			if (i == m_selectedIndex)
			{
				rowColor = m_rowSelectedColor;
				textColor = m_selectedTextColor;
			}
			else if (i == m_hoveredIndex)
			{
				rowColor = m_rowHoverColor;
			}

			rowColor.a *= opacity;
			textColor.a *= opacity;

			drawList.Add(FDrawElement::MakeBox(
				rowRect,
				rowColor,
				layer + 2));

			const FRect textRect(
				rowRect.x + m_itemPaddingX,
				rowRect.y + m_itemPaddingY,
				std::max(0.0f, rowRect.w - m_itemPaddingX * 2.0f),
				std::max(0.0f, rowRect.h - m_itemPaddingY * 2.0f));

			drawList.Add(MakeItemTextElement(
				textRect,
				m_items[i],
				textColor,
				layer + 3));
		}

		drawList.PopClipRect();
	}

private:
	FDrawElement MakeItemTextElement(const FRect& textRect, const std::string& text, const FColor& color, int layer) const
	{
		FUITextStyle style;
		style.fontName = m_fontName;
		style.fontSize = m_fontSize;
		style.color = color;
		style.wrap = m_textWrap;
		style.multiline = m_textMultiline;
		style.charWidthScale = m_charWidthScale;
		style.proportional = m_proportional;

		std::string displayText = text;
		if (!m_textWrap && !m_textMultiline && textRect.w > 0.0f)
		{
			displayText = CUIFontService::Get().FitTextWithEllipsis(displayText, style, textRect.w);
		}

		FDrawElement textEl = FDrawElement::MakeText(
			textRect,
			displayText,
			color,
			m_fontSize,
			layer,
			m_fontName,
			m_textMultiline,
			m_textWrap);

		textEl.charWidthScale = m_charWidthScale;
		textEl.proportional = m_proportional;
		textEl.hasClipRect = true;
		textEl.clipRect = textRect;

		return textEl;
	}

	void SelectIndex(int index, bool notify)
	{
		if (index < 0 || index >= static_cast<int>(m_items.size()))
			return;

		if (m_selectedIndex == index)
			return;

		m_selectedIndex = index;
		EnsureItemVisible(index);

		if (notify && m_onSelectionChanged)
		{
			m_onSelectionChanged(index, m_items[index]);
		}
	}

	void ScrollBy(float delta)
	{
		m_scrollOffset += delta;
		ClampScrollOffset();
	}

	void ClampScrollOffset()
	{
		const float contentHeight = static_cast<float>(m_items.size()) * m_rowHeight;
		const float viewHeight = m_geometry.size.y;
		const float maxOffset = std::max(0.0f, contentHeight - viewHeight);

		m_scrollOffset = std::max(0.0f, std::min(m_scrollOffset, maxOffset));
	}

	void EnsureItemVisible(int index)
	{
		if (index < 0 || index >= static_cast<int>(m_items.size()))
			return;

		const float itemTop = index * m_rowHeight;
		const float itemBottom = itemTop + m_rowHeight;
		const float viewTop = m_scrollOffset;
		const float viewBottom = m_scrollOffset + m_geometry.size.y;

		if (itemTop < viewTop)
		{
			m_scrollOffset = itemTop;
		}
		else if (itemBottom > viewBottom)
		{
			m_scrollOffset = itemBottom - m_geometry.size.y;
		}

		ClampScrollOffset();
	}

	int HitTestItemIndex(const FVector2f& point) const
	{
		if (!HitTest(point))
			return -1;

		const float localY = point.y - m_geometry.position.y + m_scrollOffset;
		if (localY < 0.0f)
			return -1;

		const int index = static_cast<int>(localY / m_rowHeight);
		if (index < 0 || index >= static_cast<int>(m_items.size()))
			return -1;

		return index;
	}

	FRect GetItemRect(int index) const
	{
		return FRect(
			m_geometry.position.x + 1.0f,
			m_geometry.position.y + index * m_rowHeight - m_scrollOffset + 1.0f,
			std::max(0.0f, m_geometry.size.x - 2.0f),
			m_rowHeight - 1.0f);
	}

private:
	std::vector<std::string> m_items;

	int m_selectedIndex = -1;
	int m_hoveredIndex = -1;
	int m_pressedIndex = -1;

	float m_scrollOffset = 0.0f;
	float m_wheelScrollAmount = 36.0f;

	float m_elapsedTime = 0.0f;
	float m_lastClickTime = -1000.0f;
	int m_lastClickedIndex = -1;
	float m_doubleClickThreshold = 0.30f;

	bool m_focused = false;

	float m_rowHeight = 28.0f;
	float m_itemPaddingX = 8.0f;
	float m_itemPaddingY = 4.0f;
	float m_borderThickness = 1.0f;

	std::string m_fontName;
	float m_fontSize = 18.0f;
	bool m_textWrap = false;
	bool m_textMultiline = false;
	float m_charWidthScale = 1.0f;
	bool m_proportional = true;

	FColor m_backgroundColor = FColor(0.10f, 0.10f, 0.12f, 0.96f);
	FColor m_rowColor = FColor(0.14f, 0.14f, 0.18f, 0.95f);
	FColor m_rowHoverColor = FColor(0.20f, 0.20f, 0.26f, 0.95f);
	FColor m_rowSelectedColor = FColor(0.20f, 0.45f, 0.95f, 0.95f);

	FColor m_borderColor = FColor(0.35f, 0.35f, 0.42f, 1.0f);
	FColor m_focusedBorderColor = FColor(0.30f, 0.55f, 1.0f, 1.0f);

	FColor m_textColor = FColor(0.92f, 0.92f, 0.95f, 1.0f);
	FColor m_selectedTextColor = FColor(1.0f, 1.0f, 1.0f, 1.0f);

	std::function<void(int, const std::string&)> m_onSelectionChanged;
	std::function<void(int, const std::string&)> m_onItemDoubleClicked;
};

}