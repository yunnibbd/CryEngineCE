#pragma once

#include "Framework/SCompoundWidget.h"
#include "Core/UIStyle.h"
#include "Core/UITypes.h"
#include <algorithm>

namespace CryUI
{

class SBorder : public SCompoundWidget
{
public:
	SBorder()
	{
		SetClipToBounds(true);
	}

	void SetPadding(const FMargin& padding)
	{
		m_padding = padding;
	}

	void SetBackgroundColor(const FColor& color)
	{
		m_backgroundColor = color;
	}

	void SetBorderColor(const FColor& color)
	{
		m_borderColor = color;
	}

	void SetBorderThickness(float thickness)
	{
		m_borderThickness = std::max(0.0f, thickness);
	}

	void SetDrawBackground(bool enabled)
	{
		m_drawBackground = enabled;
	}

	void SetDrawBorder(bool enabled)
	{
		m_drawBorder = enabled;
	}

	virtual FVector2f ComputeDesiredSize() const override
	{
		FVector2f childSize(0.0f, 0.0f);

		if (m_child)
		{
			childSize = m_child->ComputeDesiredSize();
		}

		const float extraX =
			m_padding.left + m_padding.right +
			(m_drawBorder ? m_borderThickness * 2.0f : 0.0f);

		const float extraY =
			m_padding.top + m_padding.bottom +
			(m_drawBorder ? m_borderThickness * 2.0f : 0.0f);

		return FVector2f(childSize.x + extraX, childSize.y + extraY);
	}

	virtual void Arrange(const FGeometry& allottedGeometry) override
	{
		SWidget::Arrange(allottedGeometry);

		if (!m_child || !m_child->IsVisible())
			return;

		const float borderInset = m_drawBorder ? m_borderThickness : 0.0f;

		const float childX =
			allottedGeometry.position.x + borderInset + m_padding.left;
		const float childY =
			allottedGeometry.position.y + borderInset + m_padding.top;

		const float childW = std::max(
			0.0f,
			allottedGeometry.size.x -
			(borderInset * 2.0f) -
			m_padding.left -
			m_padding.right);

		const float childH = std::max(
			0.0f,
			allottedGeometry.size.y -
			(borderInset * 2.0f) -
			m_padding.top -
			m_padding.bottom);

		m_child->Arrange(FGeometry(
			FVector2f(childX, childY),
			FVector2f(childW, childH)));
	}

	virtual void Paint(FDrawList& drawList, int layer) override
	{
		const FRect rect = m_geometry.ToRect();

		FColor bg = m_backgroundColor;
		FColor border = m_borderColor;

		const float opacity = std::max(0.0f, std::min(GetRenderOpacity(), 1.0f));
		bg.a *= opacity;
		border.a *= opacity;

		if (m_drawBackground && bg.a > 0.0001f)
		{
			drawList.Add(FDrawElement::MakeBox(
				rect,
				bg,
				layer));
		}

		if (m_drawBorder && m_borderThickness > 0.0f && border.a > 0.0001f)
		{
			const float t = m_borderThickness;

			drawList.Add(FDrawElement::MakeBox(
				FRect(rect.x, rect.y, rect.w, t),
				border,
				layer + 1));

			drawList.Add(FDrawElement::MakeBox(
				FRect(rect.x, rect.y + rect.h - t, rect.w, t),
				border,
				layer + 1));

			drawList.Add(FDrawElement::MakeBox(
				FRect(rect.x, rect.y, t, rect.h),
				border,
				layer + 1));

			drawList.Add(FDrawElement::MakeBox(
				FRect(rect.x + rect.w - t, rect.y, t, rect.h),
				border,
				layer + 1));
		}

		if (m_child && m_child->IsVisible())
		{
			m_child->Paint(drawList, layer + 2);
		}
	}

	void ApplyStyle(const FBorderStyle& style)
	{
		SetPadding(style.padding);
		SetBackgroundColor(style.backgroundColor);
		SetBorderColor(style.borderColor);
		SetBorderThickness(style.borderThickness);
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
	FMargin m_padding = FMargin(8.0f);

	FColor m_backgroundColor = FColor(0.08f, 0.08f, 0.10f, 0.90f);
	FColor m_borderColor = FColor(0.30f, 0.30f, 0.36f, 1.0f);

	float m_borderThickness = 1.0f;

	bool m_drawBackground = true;
	bool m_drawBorder = true;
};

}