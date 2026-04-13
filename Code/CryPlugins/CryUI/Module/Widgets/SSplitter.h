#pragma once

#include "Framework/SPanel.h"
#include "Core/UIStyle.h"

#include <algorithm>

namespace CryUI
{

enum class ESplitterOrientation
{
	Horizontal,
	Vertical
};

class SSplitter : public SPanel
{
public:
	virtual const SWidgetType getType() const override
	{
		return SWidgetType::eType_SSplitter;
	}

	void ApplyStyle(const FSplitterStyle& style)
	{
		m_handleColor = style.handleColor;
		m_handleHoverColor = style.handleHoverColor;
		m_handlePressedColor = style.handlePressedColor;
		m_handleThickness = std::max(2.0f, style.handleThickness);
		m_handleHitExtend = std::max(0.0f, style.handleHitExtend);
	}

	void SetOrientation(ESplitterOrientation orientation)
	{
		m_orientation = orientation;
	}

	ESplitterOrientation GetOrientation() const
	{
		return m_orientation;
	}

	void SetSplitRatio(float ratio)
	{
		m_splitRatio = std::max(0.0f, std::min(ratio, 1.0f));
	}

	float GetSplitRatio() const
	{
		return m_splitRatio;
	}

	void SetMinFirstPaneSize(float size)
	{
		m_minFirstPaneSize = std::max(0.0f, size);
	}

	void SetMinSecondPaneSize(float size)
	{
		m_minSecondPaneSize = std::max(0.0f, size);
	}

	void SetFirstChild(const TSharedPtr<SWidget>& child)
	{
		m_firstChild = child;
		RefreshChildrenArray();
	}

	void SetSecondChild(const TSharedPtr<SWidget>& child)
	{
		m_secondChild = child;
		RefreshChildrenArray();
	}

	TSharedPtr<SWidget> GetFirstChild() const
	{
		return m_firstChild;
	}

	TSharedPtr<SWidget> GetSecondChild() const
	{
		return m_secondChild;
	}

	bool IsDraggingSplitter() const
	{
		return m_dragging;
	}

	virtual bool SupportsKeyboardFocus() const override
	{
		return true;
	}

	virtual FVector2f ComputeDesiredSize() const override
	{
		FVector2f firstSize(0.0f, 0.0f);
		FVector2f secondSize(0.0f, 0.0f);

		if (m_firstChild)
		{
			firstSize = m_firstChild->ComputeDesiredSize();
		}

		if (m_secondChild)
		{
			secondSize = m_secondChild->ComputeDesiredSize();
		}

		if (m_orientation == ESplitterOrientation::Horizontal)
		{
			return FVector2f(
				firstSize.x + secondSize.x + GetEffectiveHandleThickness(),
				std::max(firstSize.y, secondSize.y));
		}
		else
		{
			return FVector2f(
				std::max(firstSize.x, secondSize.x),
				firstSize.y + secondSize.y + GetEffectiveHandleThickness());
		}
	}

	virtual void Arrange(const FGeometry& allottedGeometry) override
	{
		SWidget::Arrange(allottedGeometry);

		FRect firstRect;
		FRect handleRect;
		FRect secondRect;
		ComputeRects(firstRect, handleRect, secondRect);

		if (m_firstChild && m_firstChild->IsVisible())
		{
			m_firstChild->Arrange(FGeometry(
				FVector2f(firstRect.x, firstRect.y),
				FVector2f(firstRect.w, firstRect.h)));
		}

		if (m_secondChild && m_secondChild->IsVisible())
		{
			m_secondChild->Arrange(FGeometry(
				FVector2f(secondRect.x, secondRect.y),
				FVector2f(secondRect.w, secondRect.h)));
		}
	}

	virtual void Tick(float deltaTime) override
	{
		if (m_firstChild && m_firstChild->IsVisible())
		{
			m_firstChild->Tick(deltaTime);
		}

		if (m_secondChild && m_secondChild->IsVisible())
		{
			m_secondChild->Tick(deltaTime);
		}
	}

	virtual FReply OnMouseMove(const FPointerEvent& event) override
	{
		if (m_dragging)
		{
			UpdateSplitFromMouse(event.screenPosition);
			m_hoveredHandle = true;
			return FReply::Handled();
		}

		m_hoveredHandle = IsHandleHit(event.screenPosition);
		return m_hoveredHandle ? FReply::Handled() : FReply::Unhandled();
	}

	virtual FReply OnMouseButtonDown(const FPointerEvent& event) override
	{
		if (!HitTest(event.screenPosition))
			return FReply::Unhandled();

		if (!HasBothChildren())
			return FReply::Unhandled();

		if (IsHandleHit(event.screenPosition))
		{
			m_dragging = true;
			m_hoveredHandle = true;

			return FReply::Handled()
				.CaptureMouse()
				.SetKeyboardFocus();
		}

		return FReply::Unhandled();
	}

	virtual FReply OnMouseButtonUp(const FPointerEvent& event) override
	{
		const bool wasDragging = m_dragging;
		m_dragging = false;
		m_hoveredHandle = IsHandleHit(event.screenPosition);

		if (wasDragging)
		{
			return FReply::Handled().ReleaseMouse();
		}

		return FReply::Unhandled();
	}

	virtual void Paint(FDrawList& drawList, int layer) override
	{
		FRect firstRect;
		FRect handleRect;
		FRect secondRect;
		ComputeRects(firstRect, handleRect, secondRect);

		if (m_firstChild && m_firstChild->IsVisible())
		{
			drawList.PushClipRect(firstRect);
			m_firstChild->Paint(drawList, layer);
			drawList.PopClipRect();
		}

		if (m_secondChild && m_secondChild->IsVisible())
		{
			drawList.PushClipRect(secondRect);
			m_secondChild->Paint(drawList, layer);
			drawList.PopClipRect();
		}

		if (HasBothChildren())
		{
			FColor handleColor = m_handleColor;
			if (m_dragging)
			{
				handleColor = m_handlePressedColor;
			}
			else if (m_hoveredHandle)
			{
				handleColor = m_handleHoverColor;
			}

			drawList.Add(FDrawElement::MakeBox(
				handleRect,
				handleColor,
				layer + 50));
		}
	}

private:
	void RefreshChildrenArray()
	{
		m_children.clear();

		if (m_firstChild)
		{
			m_children.push_back(m_firstChild);
		}

		if (m_secondChild)
		{
			m_children.push_back(m_secondChild);
		}
	}

	bool HasBothChildren() const
	{
		return m_firstChild != nullptr && m_secondChild != nullptr;
	}

	float GetEffectiveHandleThickness() const
	{
		return HasBothChildren() ? m_handleThickness : 0.0f;
	}

	float GetPrimarySize() const
	{
		return (m_orientation == ESplitterOrientation::Horizontal) ? m_geometry.size.x : m_geometry.size.y;
	}

	float ComputeSplitPixels() const
	{
		const float primary = GetPrimarySize();
		const float handle = GetEffectiveHandleThickness();
		const float available = std::max(0.0f, primary - handle);

		if (available <= 0.0f)
			return 0.0f;

		float minFirst = std::min(m_minFirstPaneSize, available);
		float maxFirst = std::max(0.0f, available - m_minSecondPaneSize);

		if (maxFirst < minFirst)
		{
			minFirst = std::min(minFirst, available);
			maxFirst = minFirst;
		}

		float split = available * m_splitRatio;
		split = std::max(minFirst, std::min(split, maxFirst));

		return split;
	}

	void ComputeRects(FRect& outFirst, FRect& outHandle, FRect& outSecond) const
	{
		const float x = m_geometry.position.x;
		const float y = m_geometry.position.y;
		const float w = m_geometry.size.x;
		const float h = m_geometry.size.y;

		const float handle = GetEffectiveHandleThickness();
		const float firstPrimary = ComputeSplitPixels();

		if (m_orientation == ESplitterOrientation::Horizontal)
		{
			outFirst = FRect(x, y, firstPrimary, h);
			outHandle = FRect(x + firstPrimary, y, handle, h);
			outSecond = FRect(x + firstPrimary + handle, y, std::max(0.0f, w - firstPrimary - handle), h);
		}
		else
		{
			outFirst = FRect(x, y, w, firstPrimary);
			outHandle = FRect(x, y + firstPrimary, w, handle);
			outSecond = FRect(x, y + firstPrimary + handle, w, std::max(0.0f, h - firstPrimary - handle));
		}
	}

	FRect GetExpandedHandleRect() const
	{
		FRect firstRect;
		FRect handleRect;
		FRect secondRect;
		ComputeRects(firstRect, handleRect, secondRect);

		if (m_orientation == ESplitterOrientation::Horizontal)
		{
			return FRect(
				handleRect.x - m_handleHitExtend,
				handleRect.y,
				handleRect.w + m_handleHitExtend * 2.0f,
				handleRect.h);
		}
		else
		{
			return FRect(
				handleRect.x,
				handleRect.y - m_handleHitExtend,
				handleRect.w,
				handleRect.h + m_handleHitExtend * 2.0f);
		}
	}

	bool IsHandleHit(const FVector2f& point) const
	{
		if (!HasBothChildren())
			return false;

		return GetExpandedHandleRect().Contains(point);
	}

	void UpdateSplitFromMouse(const FVector2f& mousePos)
	{
		const float handle = GetEffectiveHandleThickness();
		const float primary = GetPrimarySize();
		const float available = std::max(0.0f, primary - handle);

		if (available <= 1e-4f)
			return;

		float mousePrimary = 0.0f;
		if (m_orientation == ESplitterOrientation::Horizontal)
		{
			mousePrimary = mousePos.x - m_geometry.position.x;
		}
		else
		{
			mousePrimary = mousePos.y - m_geometry.position.y;
		}

		float split = mousePrimary - handle * 0.5f;

		float minFirst = std::min(m_minFirstPaneSize, available);
		float maxFirst = std::max(0.0f, available - m_minSecondPaneSize);

		if (maxFirst < minFirst)
		{
			minFirst = std::min(minFirst, available);
			maxFirst = minFirst;
		}

		split = std::max(minFirst, std::min(split, maxFirst));
		m_splitRatio = (available > 1e-4f) ? (split / available) : 0.0f;

		Arrange(m_geometry);
	}

private:
	ESplitterOrientation m_orientation = ESplitterOrientation::Horizontal;

	TSharedPtr<SWidget> m_firstChild;
	TSharedPtr<SWidget> m_secondChild;

	float m_splitRatio = 0.5f;
	float m_minFirstPaneSize = 80.0f;
	float m_minSecondPaneSize = 80.0f;

	float m_handleThickness = 6.0f;
	float m_handleHitExtend = 3.0f;

	bool m_hoveredHandle = false;
	bool m_dragging = false;

	FColor m_handleColor = FColor(0.18f, 0.18f, 0.22f, 1.0f);
	FColor m_handleHoverColor = FColor(0.28f, 0.28f, 0.34f, 1.0f);
	FColor m_handlePressedColor = FColor(0.20f, 0.45f, 0.95f, 1.0f);
};

}