#pragma once

#include "Framework/SCompoundWidget.h"
#include "Core/UIStyle.h"

#include <functional>
#include <algorithm>

namespace CryUI
{

class SCheckBox : public SCompoundWidget
{
public:
	void SetChecked(bool checked)
	{
		if (m_checked == checked)
			return;

		m_checked = checked;

		if (m_onCheckStateChanged)
		{
			m_onCheckStateChanged(m_checked);
		}
	}

	bool IsChecked() const
	{
		return m_checked;
	}

	void ToggleChecked()
	{
		SetChecked(!m_checked);
	}

	void SetOnCheckStateChanged(const std::function<void(bool)>& callback)
	{
		m_onCheckStateChanged = callback;
	}

	void SetBoxSize(float size)
	{
		m_boxSize = std::max(8.0f, size);
	}

	void SetSpacing(float spacing)
	{
		m_spacing = std::max(0.0f, spacing);
	}

	void ApplyStyle(const FCheckBoxStyle& style)
	{
		m_boxNormalColor = style.boxNormalColor;
		m_boxHoverColor = style.boxHoverColor;
		m_boxPressedColor = style.boxPressedColor;
		m_boxCheckedColor = style.boxCheckedColor;
		m_borderColor = style.borderColor;
		m_focusedBorderColor = style.focusedBorderColor;
		m_markColor = style.markColor;
		m_borderThickness = style.borderThickness;
		m_boxSize = style.boxSize;
		m_spacing = style.spacing;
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

		const float width =
			m_boxSize +
			(m_child ? (m_spacing + childSize.x) : 0.0f);

		const float height = std::max(m_boxSize, childSize.y);

		return FVector2f(width, height);
	}

	virtual void Arrange(const FGeometry& allottedGeometry) override
	{
		SWidget::Arrange(allottedGeometry);

		if (!m_child || !m_child->IsVisible())
			return;

		const FVector2f childDesired = m_child->ComputeDesiredSize();

		const float childX = allottedGeometry.position.x + m_boxSize + m_spacing;
		const float childY = allottedGeometry.position.y + (allottedGeometry.size.y - childDesired.y) * 0.5f;

		const float childW = std::max(0.0f, allottedGeometry.size.x - m_boxSize - m_spacing);
		const float childH = std::max(0.0f, childDesired.y);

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
			ToggleChecked();
			return FReply::Handled();
		}

		return FReply::Unhandled();
	}

	virtual FReply OnKeyDown(const FKeyEvent& event) override
	{
		if (event.key == EKeyCode::Space || event.key == EKeyCode::Enter)
		{
			ToggleChecked();
			return FReply::Handled();
		}

		return FReply::Unhandled();
	}

	virtual void Paint(FDrawList& drawList, int layer) override
	{
		const FRect boxRect = GetBoxRect();

		// 背景
		FColor fillColor = m_boxNormalColor;
		if (m_pressed)
		{
			fillColor = m_boxPressedColor;
		}
		else if (m_hovered)
		{
			fillColor = m_boxHoverColor;
		}

		if (m_checked)
		{
			fillColor = m_boxCheckedColor;
		}

		drawList.Add(FDrawElement::MakeBox(
			boxRect,
			fillColor,
			layer));

		// 边框
		const float t = std::max(1.0f, m_borderThickness);
		const FColor borderColor = m_focused ? m_focusedBorderColor : m_borderColor;

		drawList.Add(FDrawElement::MakeBox(FRect(boxRect.x, boxRect.y, boxRect.w, t), borderColor, layer + 1));
		drawList.Add(FDrawElement::MakeBox(FRect(boxRect.x, boxRect.y + boxRect.h - t, boxRect.w, t), borderColor, layer + 1));
		drawList.Add(FDrawElement::MakeBox(FRect(boxRect.x, boxRect.y, t, boxRect.h), borderColor, layer + 1));
		drawList.Add(FDrawElement::MakeBox(FRect(boxRect.x + boxRect.w - t, boxRect.y, t, boxRect.h), borderColor, layer + 1));

		// 勾选标记：先用简单方块 / 内嵌矩形，避免引入线段绘制差异
		if (m_checked)
		{
			const float inset = std::max(3.0f, m_boxSize * 0.22f);

			drawList.Add(FDrawElement::MakeBox(
				FRect(
					boxRect.x + inset,
					boxRect.y + inset,
					std::max(1.0f, boxRect.w - inset * 2.0f),
					std::max(1.0f, boxRect.h - inset * 2.0f)),
				m_markColor,
				layer + 2));
		}

		// 子文本 / 子内容
		if (m_child && m_child->IsVisible())
		{
			m_child->Paint(drawList, layer + 3);
		}
	}

private:
	FRect GetBoxRect() const
	{
		const float boxX = m_geometry.position.x;
		const float boxY = m_geometry.position.y + (m_geometry.size.y - m_boxSize) * 0.5f;
		return FRect(boxX, boxY, m_boxSize, m_boxSize);
	}

private:
	bool m_checked = false;
	bool m_hovered = false;
	bool m_pressed = false;
	bool m_focused = false;

	float m_boxSize = 18.0f;
	float m_spacing = 8.0f;
	float m_borderThickness = 1.0f;

	FColor m_boxNormalColor = FColor(0.14f, 0.14f, 0.18f, 1.0f);
	FColor m_boxHoverColor = FColor(0.20f, 0.20f, 0.26f, 1.0f);
	FColor m_boxPressedColor = FColor(0.10f, 0.10f, 0.14f, 1.0f);
	FColor m_boxCheckedColor = FColor(0.20f, 0.45f, 0.95f, 1.0f);

	FColor m_borderColor = FColor(0.36f, 0.36f, 0.44f, 1.0f);
	FColor m_focusedBorderColor = FColor(0.30f, 0.55f, 1.0f, 1.0f);
	FColor m_markColor = FColor(1.0f, 1.0f, 1.0f, 1.0f);

	std::function<void(bool)> m_onCheckStateChanged;
};

}