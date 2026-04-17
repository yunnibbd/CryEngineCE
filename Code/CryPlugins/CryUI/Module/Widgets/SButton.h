#pragma once

#include "Framework/SCompoundWidget.h"
#include "Core/UIStyle.h"

namespace CryUI
{

class SButton : public SCompoundWidget
{
public:
	using FOnClicked = std::function<void()>;

	SButton()
	{
		SetClipToBounds(true);
	}

	virtual bool SupportsKeyboardFocus() const override
	{
		return true;
	}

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

	void SetFocusedBorderColor(const FColor& color)
	{
		m_focusedBorderColor = color;
	}

	void SetFocused(bool focused)
	{
		m_focused = focused;
	}

	bool IsFocusedVisual() const
	{
		return m_focused;
	}

	void SetContentAlignment(const FVector2f& alignment)
	{
		m_contentAlignment.x = std::max(0.0f, std::min(alignment.x, 1.0f));
		m_contentAlignment.y = std::max(0.0f, std::min(alignment.y, 1.0f));
	}

	void Click()
	{
		if (m_onClicked)
		{
			m_onClicked();
		}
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
		{
			return;
		}

		const FVector2f contentPos(
			allottedGeometry.position.x + m_padding.left,
			allottedGeometry.position.y + m_padding.top);

		const FVector2f contentSize(
			std::max(0.0f, allottedGeometry.size.x - m_padding.left - m_padding.right),
			std::max(0.0f, allottedGeometry.size.y - m_padding.top - m_padding.bottom));

		FVector2f desired = m_child->ComputeDesiredSize();
		if (desired.x <= 0.0f)
		{
			desired.x = contentSize.x;
		}
		if (desired.y <= 0.0f)
		{
			desired.y = contentSize.y;
		}

		const FVector2f childSize(
			std::min(desired.x, contentSize.x),
			std::min(desired.y, contentSize.y));

		const FVector2f childPos(
			contentPos.x + std::max(0.0f, contentSize.x - childSize.x) * m_contentAlignment.x,
			contentPos.y + std::max(0.0f, contentSize.y - childSize.y) * m_contentAlignment.y);

		m_child->Arrange(FGeometry(childPos, childSize));
	}

	FReply OnMouseMove(const FPointerEvent& event) override
	{
		const bool hit = HitTest(event.screenPosition);
		m_hovered = hit;
		return hit ? FReply::Handled() : FReply::Unhandled();
	}

	FReply OnMouseButtonDown(const FPointerEvent& event) override
	{
		if (!HitTest(event.screenPosition))
			return FReply::Unhandled();

		m_pressed = true;
		m_hovered = true;

		return FReply::Handled()
			.SetKeyboardFocus()
			.CaptureMouse();
	}

	FReply OnMouseButtonUp(const FPointerEvent& event) override
	{
		const bool wasPressed = m_pressed;
		m_pressed = false;
		m_hovered = HitTest(event.screenPosition);

		if (!wasPressed)
			return FReply::Unhandled();

		if (m_hovered)
		{
			Click();
			return FReply::Handled().ReleaseMouse();
		}

		return FReply::Handled().ReleaseMouse();
	}

	virtual FReply OnKeyDown(const FKeyEvent& event) override
	{
		if (event.key == EKeyCode::Enter || event.key == EKeyCode::Space)
		{
			Click();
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
		else if (m_hovered || m_focused)
		{
			finalColor = m_hoverColor;
		}

		FColor borderColor = m_focused ? m_focusedBorderColor : m_borderColor;

		const float opacity = std::max(0.0f, std::min(GetRenderOpacity(), 1.0f));
		finalColor.a *= opacity;
		borderColor.a *= opacity;

		if (finalColor.a > 0.0001f)
		{
			drawList.Add(FDrawElement::MakeBox(
				m_geometry.ToRect(),
				finalColor,
				layer));
		}

		const float t = m_borderThickness;
		if (t > 0.0f && borderColor.a > 0.0001f)
		{
			FRect rect = m_geometry.ToRect();
			drawList.Add(FDrawElement::MakeBox(FRect(rect.x, rect.y, rect.w, t), borderColor, layer + 1));
			drawList.Add(FDrawElement::MakeBox(FRect(rect.x, rect.y + rect.h - t, rect.w, t), borderColor, layer + 1));
			drawList.Add(FDrawElement::MakeBox(FRect(rect.x, rect.y, t, rect.h), borderColor, layer + 1));
			drawList.Add(FDrawElement::MakeBox(FRect(rect.x + rect.w - t, rect.y, t, rect.h), borderColor, layer + 1));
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

	virtual void SetRenderOpacity(float opacity) override
	{
		SCompoundWidget::SetRenderOpacity(opacity);
	}

	virtual float GetRenderOpacity() const override
	{
		return SCompoundWidget::GetRenderOpacity();
	}

private:
	FOnClicked m_onClicked;

	bool m_hovered = false;
	bool m_pressed = false;
	bool m_focused = false;

	FColor m_normalColor = FColor(0.15f, 0.15f, 0.18f, 0.95f);
	FColor m_hoverColor = FColor(0.22f, 0.22f, 0.28f, 0.95f);
	FColor m_pressedColor = FColor(0.08f, 0.08f, 0.12f, 0.95f);
	FColor m_borderColor = FColor(0.36f, 0.36f, 0.44f, 1.0f);
	FColor m_focusedBorderColor = FColor(0.20f, 0.55f, 1.0f, 1.0f);

	float m_borderThickness = 1.0f;
	FMargin m_padding = FMargin(10.0f, 6.0f, 10.0f, 6.0f);
	FVector2f m_contentAlignment = FVector2f(0.5f, 0.5f);
};

}