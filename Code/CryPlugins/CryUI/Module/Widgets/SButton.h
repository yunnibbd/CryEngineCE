#pragma once

#include "Framework/SCompoundWidget.h"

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

		SCompoundWidget::Paint(drawList, layer + 1);
	}

private:
	FOnClicked m_onClicked;

	bool m_hovered = false;
	bool m_pressed = false;

	FColor m_normalColor = FColor(0.15f, 0.15f, 0.18f, 0.95f);
	FColor m_hoverColor = FColor(0.22f, 0.22f, 0.28f, 0.95f);
	FColor m_pressedColor = FColor(0.08f, 0.08f, 0.12f, 0.95f);
};

}