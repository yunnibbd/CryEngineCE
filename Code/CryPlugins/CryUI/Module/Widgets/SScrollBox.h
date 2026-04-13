#pragma once

#include "Framework/SCompoundWidget.h"
#include "Core/UIStyle.h"
#include <algorithm>

namespace CryUI
{

class SScrollBox : public SCompoundWidget
{
public:
	SScrollBox()
	{
		SetClipToBounds(true);
	}

	virtual const SWidgetType getType() const override
	{
		return SWidgetType::eType_SScrollBox;
	}

	void SetPageScrollFraction(float fraction)
	{
		m_pageScrollFraction = std::max(0.1f, std::min(fraction, 1.0f));
	}

	bool IsDraggingScrollbar() const
	{
		return m_draggingThumb;
	}

	void SetScrollOffset(float offset)
	{
		m_scrollOffset = std::max(0.0f, offset);
		ClampScrollOffset();
		UpdateChildGeometry();
	}

	float GetScrollOffset() const
	{
		return m_scrollOffset;
	}

	float GetMaxScrollOffset() const
	{
		return m_maxScrollOffset;
	}

	void ScrollBy(float delta)
	{
		m_scrollOffset += delta;
		ClampScrollOffset();
		UpdateChildGeometry();
	}

	void SetWheelScrollAmount(float amount)
	{
		m_wheelScrollAmount = std::max(1.0f, amount);
	}

	void SetShowScrollbar(bool show)
	{
		m_showScrollbar = show;
		UpdateChildGeometry();
	}

	void SetReserveScrollbarSpace(bool reserve)
	{
		m_reserveScrollbarSpace = reserve;
		UpdateChildGeometry();
	}

	void SetScrollbarWidth(float width)
	{
		m_scrollbarWidth = std::max(2.0f, width);
		UpdateChildGeometry();
	}

	void SetScrollbarPadding(float padding)
	{
		m_scrollbarPadding = std::max(0.0f, padding);
		UpdateChildGeometry();
	}

	void SetMinThumbHeight(float height)
	{
		m_minThumbHeight = std::max(8.0f, height);
	}

	void SetTrackColor(const FColor& color)
	{
		m_trackColor = color;
	}

	void SetThumbColor(const FColor& color)
	{
		m_thumbColor = color;
	}

	void SetThumbHoverColor(const FColor& color)
	{
		m_thumbHoverColor = color;
	}

	virtual FVector2f ComputeDesiredSize() const override
	{
		if (!m_child)
			return FVector2f(0.0f, 0.0f);

		FVector2f childSize = m_child->ComputeDesiredSize();

		if (m_showScrollbar && m_reserveScrollbarSpace)
		{
			childSize.x += GetScrollbarReservedWidth();
		}

		return childSize;
	}

	virtual void Arrange(const FGeometry& allottedGeometry) override
	{
		SWidget::Arrange(allottedGeometry);
		UpdateChildGeometry();
	}

	virtual FReply OnMouseMove(const FPointerEvent& event) override
	{
		if (m_draggingThumb)
		{
			if (!ShouldDrawScrollbar())
			{
				m_draggingThumb = false;
				m_thumbHovered = false;
				return FReply::Handled();
			}

			const FRect track = GetTrackRect();
			const FRect thumb = GetThumbRect();

			const float travel = std::max(0.0f, track.h - thumb.h);
			if (travel > 0.0f && m_maxScrollOffset > 0.0f)
			{
				const float deltaY = event.screenPosition.y - m_dragStartMouseY;
				const float scrollPerPixel = m_maxScrollOffset / travel;
				SetScrollOffset(m_dragStartScrollOffset + deltaY * scrollPerPixel);
			}

			m_thumbHovered = true;
			return FReply::Handled();
		}

		if (!HitTest(event.screenPosition))
		{
			m_thumbHovered = false;
			return FReply::Unhandled();
		}

		if (ShouldDrawScrollbar())
		{
			m_thumbHovered = GetThumbRect().Contains(event.screenPosition);
		}
		else
		{
			m_thumbHovered = false;
		}

		return FReply::Unhandled();
	}

	virtual FReply OnMouseButtonDown(const FPointerEvent& event) override
	{
		if (!HitTest(event.screenPosition))
			return FReply::Unhandled();

		if (!ShouldDrawScrollbar())
			return FReply::Unhandled();

		const FRect track = GetTrackRect();
		if (!track.Contains(event.screenPosition))
			return FReply::Unhandled();

		const FRect thumb = GetThumbRect();

		// 点中 thumb：开始拖拽，并请求窗口 capture 鼠标
		if (thumb.Contains(event.screenPosition))
		{
			m_draggingThumb = true;
			m_thumbHovered = true;
			m_dragStartMouseY = event.screenPosition.y;
			m_dragStartScrollOffset = m_scrollOffset;
			return FReply::Handled().CaptureMouse();
		}

		// 点中 track 空白区域：翻一页
		const float pageAmount = GetPageScrollAmount();

		if (event.screenPosition.y < thumb.y)
		{
			ScrollBy(-pageAmount);
		}
		else if (event.screenPosition.y > (thumb.y + thumb.h))
		{
			ScrollBy(pageAmount);
		}

		m_thumbHovered = GetThumbRect().Contains(event.screenPosition);
		return FReply::Handled();
	}

	virtual FReply OnMouseButtonUp(const FPointerEvent& event) override
	{
		if (m_draggingThumb)
		{
			m_draggingThumb = false;

			if (HitTest(event.screenPosition) && ShouldDrawScrollbar())
			{
				m_thumbHovered = GetThumbRect().Contains(event.screenPosition);
			}
			else
			{
				m_thumbHovered = false;
			}

			return FReply::Handled().ReleaseMouse();
		}

		return FReply::Unhandled();
	}

	virtual FReply OnMouseWheel(const FPointerEvent& event) override
	{
		if (!HitTest(event.screenPosition))
			return FReply::Unhandled();

		if (!m_child)
			return FReply::Unhandled();

		if (!HasScrollableContent())
			return FReply::Unhandled();

		ScrollBy(-event.wheelDelta * m_wheelScrollAmount);
		return FReply::Handled();
	}

	virtual void Paint(FDrawList& drawList, int layer) override
	{
		if (m_child && m_child->IsVisible())
		{
			drawList.PushClipRect(m_geometry.ToRect());
			m_child->Paint(drawList, layer + 1);
			drawList.PopClipRect();
		}

		if (ShouldDrawScrollbar())
		{
			const FRect trackRect = GetTrackRect();
			const FRect thumbRect = GetThumbRect();

			drawList.Add(FDrawElement::MakeBox(
				trackRect,
				m_trackColor,
				layer + 20));

			drawList.Add(FDrawElement::MakeBox(
				thumbRect,
				m_thumbHovered ? m_thumbHoverColor : m_thumbColor,
				layer + 21));
		}
	}

	void ApplyStyle(const FScrollBarStyle& style)
	{
		SetScrollbarWidth(style.width);
		SetScrollbarPadding(style.padding);
		SetMinThumbHeight(style.minThumbHeight);
		SetTrackColor(style.trackColor);
		SetThumbColor(style.thumbColor);
		SetThumbHoverColor(style.thumbHoverColor);
	}

private:
	float GetPageScrollAmount() const
	{
		return std::max(1.0f, m_geometry.size.y * m_pageScrollFraction);
	}

	float GetScrollbarReservedWidth() const
	{
		return m_scrollbarWidth + m_scrollbarPadding * 2.0f;
	}

	bool HasScrollableContent() const
	{
		if (!m_child)
			return false;

		const FVector2f childDesired = m_child->ComputeDesiredSize();
		return childDesired.y > m_geometry.size.y + 0.5f;
	}

	bool ShouldDrawScrollbar() const
	{
		return m_showScrollbar && HasScrollableContent();
	}

	FRect GetTrackRect() const
	{
		const float x = m_geometry.position.x + m_geometry.size.x - m_scrollbarPadding - m_scrollbarWidth;
		const float y = m_geometry.position.y + m_scrollbarPadding;
		const float w = m_scrollbarWidth;
		const float h = std::max(0.0f, m_geometry.size.y - m_scrollbarPadding * 2.0f);

		return FRect(x, y, w, h);
	}

	FRect GetThumbRect() const
	{
		const FRect track = GetTrackRect();

		if (!m_child)
			return track;

		const FVector2f childDesired = m_child->ComputeDesiredSize();
		const float contentHeight = std::max(track.h, childDesired.y);
		const float viewHeight = std::max(1.0f, m_geometry.size.y);

		float thumbHeight = track.h * (viewHeight / contentHeight);
		thumbHeight = std::max(m_minThumbHeight, thumbHeight);
		thumbHeight = std::min(track.h, thumbHeight);

		const float travel = std::max(0.0f, track.h - thumbHeight);

		float t = 0.0f;
		if (m_maxScrollOffset > 0.0f)
		{
			t = m_scrollOffset / m_maxScrollOffset;
		}
		t = std::max(0.0f, std::min(1.0f, t));

		const float thumbY = track.y + travel * t;

		return FRect(track.x, thumbY, track.w, thumbHeight);
	}

	void ClampScrollOffset()
	{
		m_maxScrollOffset = 0.0f;

		if (m_child)
		{
			const FVector2f childDesired = m_child->ComputeDesiredSize();
			m_maxScrollOffset = std::max(0.0f, childDesired.y - m_geometry.size.y);
		}

		m_scrollOffset = std::max(0.0f, std::min(m_scrollOffset, m_maxScrollOffset));
	}

	void UpdateChildGeometry()
	{
		if (!m_child)
			return;

		const FVector2f childDesired = m_child->ComputeDesiredSize();

		float childWidth = m_geometry.size.x;
		if (ShouldDrawScrollbar() && m_reserveScrollbarSpace)
		{
			childWidth -= GetScrollbarReservedWidth();
		}
		childWidth = std::max(0.0f, childWidth);

		const float childHeight = std::max(m_geometry.size.y, childDesired.y);

		m_child->Arrange(FGeometry(
			FVector2f(m_geometry.position.x, m_geometry.position.y - m_scrollOffset),
			FVector2f(childWidth, childHeight)));

		ClampScrollOffset();
	}

private:
	float m_scrollOffset = 0.0f;
	float m_maxScrollOffset = 0.0f;
	float m_wheelScrollAmount = 32.0f;

	bool m_showScrollbar = true;
	bool m_reserveScrollbarSpace = true;
	bool m_thumbHovered = false;
	bool m_draggingThumb = false;

	float m_scrollbarWidth = 8.0f;
	float m_scrollbarPadding = 2.0f;
	float m_minThumbHeight = 18.0f;

	float m_dragStartMouseY = 0.0f;
	float m_dragStartScrollOffset = 0.0f;

	float m_pageScrollFraction = 1.0f;

	FColor m_trackColor = FColor(0.10f, 0.10f, 0.12f, 0.75f);
	FColor m_thumbColor = FColor(0.42f, 0.42f, 0.50f, 0.95f);
	FColor m_thumbHoverColor = FColor(0.65f, 0.65f, 0.75f, 1.0f);
};

}