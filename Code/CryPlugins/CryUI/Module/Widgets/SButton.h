#pragma once

#include "Framework/SCompoundWidget.h"
#include "Core/UIStyle.h"

namespace CryUI
{

class SButton : public SCompoundWidget
{
public:
	using FOnClicked = std::function<void()>;

	void SetOnClicked(FOnClicked callback)
	{
		m_onClicked = std::move(callback);
	}

	void SetNormalColor(const FColor& color)
	{
		m_normalColor = color;
	}

	void SetHoverColor(const FColor& color)
	{
		m_hoverColor = color;
	}

	void SetPressedColor(const FColor& color)
	{
		m_pressedColor = color;
	}

	FReply OnMouseMove(const FPointerEvent& event) override
	{
		m_hovered = HitTest(event.screenPosition);
		return m_hovered ? FReply::Handled() : FReply::Unhandled();
	}

	FReply OnMouseButtonDown(const FPointerEvent& event) override
	{
		if (!HitTest(event.screenPosition))
			return FReply::Unhandled();

		m_pressed = true;
		return FReply::Handled();
	}

	FReply OnMouseButtonUp(const FPointerEvent& event) override
	{
		const bool bWasPressed = m_pressed;
		m_pressed = false;

		if (bWasPressed && HitTest(event.screenPosition))
		{
			if (m_onClicked)
			{
				m_onClicked();
			}
			return FReply::Handled();
		}

		return FReply::Unhandled();
	}

	void Paint(FDrawList& drawList, int layer) override
	{
		FColor finalColor = m_normalColor;
		if (m_pressed)
		{
			finalColor = m_pressedColor;
		}
		else if (m_hovered)
		{
			finalColor = m_hoverColor;
		}

		drawList.Add(FDrawElement::MakeBox(
			m_geometry.ToRect(),
			finalColor,
			layer));

		const float t = m_borderThickness;
		if (t > 0.0f)
		{
			FRect rect = m_geometry.ToRect();
			drawList.Add(FDrawElement::MakeBox(FRect(rect.x, rect.y, rect.w, t), m_borderColor, layer + 1));
			drawList.Add(FDrawElement::MakeBox(FRect(rect.x, rect.y + rect.h - t, rect.w, t), m_borderColor, layer + 1));
			drawList.Add(FDrawElement::MakeBox(FRect(rect.x, rect.y, t, rect.h), m_borderColor, layer + 1));
			drawList.Add(FDrawElement::MakeBox(FRect(rect.x + rect.w - t, rect.y, t, rect.h), m_borderColor, layer + 1));
		}

		SCompoundWidget::Paint(drawList, layer + 1);
	}

	void ApplyStyle(const FButtonStyle& style)
	{
		m_normalColor = style.normalColor;
		m_hoverColor = style.hoverColor;
		m_pressedColor = style.pressedColor;

		m_borderColor = style.borderColor;
		m_borderThickness = style.borderThickness;
		m_padding = style.padding;
	}

private:
	FOnClicked m_onClicked;

	bool m_hovered = false;
	bool m_pressed = false;

	FColor m_normalColor = FColor(0.15f, 0.15f, 0.18f, 0.95f);
	FColor m_hoverColor = FColor(0.22f, 0.22f, 0.28f, 0.95f);
	FColor m_pressedColor = FColor(0.08f, 0.08f, 0.12f, 0.95f);
	FColor m_borderColor = FColor(0.36f, 0.36f, 0.44f, 1.0f);
	float m_borderThickness = 1.0f;
	FMargin m_padding = FMargin(10.0f, 6.0f, 10.0f, 6.0f);
};

}