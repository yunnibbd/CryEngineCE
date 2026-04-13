#pragma once

#include "Framework/SCompoundWidget.h"
#include "Core/UIStyle.h"

#include <functional>
#include <algorithm>

namespace CryUI
{

class STabButton : public SCompoundWidget
{
public:
	void ApplyStyle(const FTabButtonStyle& style)
	{
		m_normalColor = style.normalColor;
		m_hoverColor = style.hoverColor;
		m_pressedColor = style.pressedColor;
		m_selectedColor = style.selectedColor;
		m_borderColor = style.borderColor;
		m_focusedBorderColor = style.focusedBorderColor;
		m_borderThickness = style.borderThickness;
		m_padding = style.padding;
	}

	void SetSelected(bool selected)
	{
		m_selected = selected;
	}

	bool IsSelected() const
	{
		return m_selected;
	}

	void SetOnClicked(const std::function<void()>& callback)
	{
		m_onClicked = callback;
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
		m_pressed = false;
	}

	virtual FVector2f ComputeDesiredSize() const override
	{
		FVector2f childSize(0.0f, 0.0f);

		if (m_child)
		{
			childSize = m_child->ComputeDesiredSize();
		}

		return FVector2f(
			childSize.x + m_padding.left + m_padding.right,
			childSize.y + m_padding.top + m_padding.bottom);
	}

	virtual void Arrange(const FGeometry& allottedGeometry) override
	{
		SWidget::Arrange(allottedGeometry);

		if (!m_child || !m_child->IsVisible())
			return;

		const float childX = allottedGeometry.position.x + m_padding.left;
		const float childY = allottedGeometry.position.y + m_padding.top;

		const float childW = std::max(
			0.0f,
			allottedGeometry.size.x - m_padding.left - m_padding.right);

		const float childH = std::max(
			0.0f,
			allottedGeometry.size.y - m_padding.top - m_padding.bottom);

		m_child->Arrange(FGeometry(
			FVector2f(childX, childY),
			FVector2f(childW, childH)));
	}

	virtual FReply OnMouseMove(const FPointerEvent& event) override
	{
		m_hovered = HitTest(event.screenPosition);
		return m_hovered ? FReply::Handled() : FReply::Unhandled();
	}

	virtual FReply OnMouseButtonDown(const FPointerEvent& event) override
	{
		if (!HitTest(event.screenPosition))
			return FReply::Unhandled();

		m_pressed = true;
		return FReply::Handled();
	}

	virtual FReply OnMouseButtonUp(const FPointerEvent& event) override
	{
		const bool wasPressed = m_pressed;
		m_pressed = false;

		if (wasPressed && HitTest(event.screenPosition))
		{
			if (m_onClicked)
			{
				m_onClicked();
			}
			return FReply::Handled();
		}

		return FReply::Unhandled();
	}

	virtual FReply OnKeyDown(const FKeyEvent& event) override
	{
		if (event.key == EKeyCode::Space || event.key == EKeyCode::Enter)
		{
			if (m_onClicked)
			{
				m_onClicked();
			}
			return FReply::Handled();
		}

		return FReply::Unhandled();
	}

	virtual void Paint(FDrawList& drawList, int layer) override
	{
		const FRect rect = m_geometry.ToRect();

		FColor fillColor = m_normalColor;

		if (m_selected)
		{
			fillColor = m_selectedColor;
		}
		else if (m_pressed)
		{
			fillColor = m_pressedColor;
		}
		else if (m_hovered)
		{
			fillColor = m_hoverColor;
		}

		drawList.Add(FDrawElement::MakeBox(
			rect,
			fillColor,
			layer));

		const FColor borderColor = m_focused ? m_focusedBorderColor : m_borderColor;
		const float t = std::max(1.0f, m_borderThickness);

		drawList.Add(FDrawElement::MakeBox(FRect(rect.x, rect.y, rect.w, t), borderColor, layer + 1));
		drawList.Add(FDrawElement::MakeBox(FRect(rect.x, rect.y + rect.h - t, rect.w, t), borderColor, layer + 1));
		drawList.Add(FDrawElement::MakeBox(FRect(rect.x, rect.y, t, rect.h), borderColor, layer + 1));
		drawList.Add(FDrawElement::MakeBox(FRect(rect.x + rect.w - t, rect.y, t, rect.h), borderColor, layer + 1));

		if (m_child && m_child->IsVisible())
		{
			m_child->Paint(drawList, layer + 2);
		}
	}

private:
	bool m_hovered = false;
	bool m_pressed = false;
	bool m_focused = false;
	bool m_selected = false;

	FMargin m_padding = FMargin(12.0f, 6.0f, 12.0f, 6.0f);

	FColor m_normalColor = FColor(0.16f, 0.16f, 0.20f, 1.0f);
	FColor m_hoverColor = FColor(0.22f, 0.22f, 0.28f, 1.0f);
	FColor m_pressedColor = FColor(0.12f, 0.12f, 0.16f, 1.0f);
	FColor m_selectedColor = FColor(0.20f, 0.45f, 0.95f, 1.0f);

	FColor m_borderColor = FColor(0.35f, 0.35f, 0.42f, 1.0f);
	FColor m_focusedBorderColor = FColor(0.30f, 0.55f, 1.0f, 1.0f);

	float m_borderThickness = 1.0f;

	std::function<void()> m_onClicked;
};

}