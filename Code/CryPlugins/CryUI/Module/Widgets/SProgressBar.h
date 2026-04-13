#pragma once

#include "Framework/SWidget.h"
#include "Core/UIStyle.h"

#include <algorithm>
#include <cmath>

namespace CryUI
{

enum class EProgressBarOrientation
{
	Horizontal,
	Vertical
};

class SProgressBar : public SWidget
{
public:
	virtual const SWidgetType getType() const override
	{
		return SWidgetType::eType_ProgressBar;
	}

	void SetPercent(float percent)
	{
		m_percent = std::max(0.0f, std::min(percent, 1.0f));
	}

	float GetPercent() const
	{
		return m_percent;
	}

	void SetOrientation(EProgressBarOrientation orientation)
	{
		m_orientation = orientation;
	}

	EProgressBarOrientation GetOrientation() const
	{
		return m_orientation;
	}

	void SetPadding(const FMargin& padding)
	{
		m_padding = padding;
	}

	void SetBackgroundColor(const FColor& color)
	{
		m_backgroundColor = color;
	}

	void SetFillColor(const FColor& color)
	{
		m_fillColor = color;
	}

	void SetBorderColor(const FColor& color)
	{
		m_borderColor = color;
	}

	void SetFocusedBorderColor(const FColor& color)
	{
		m_focusedBorderColor = color;
	}

	void SetBorderThickness(float thickness)
	{
		m_borderThickness = std::max(0.0f, thickness);
	}

	void SetDesiredSize(const FVector2f& size)
	{
		m_desiredSize = size;
	}

	virtual bool SupportsKeyboardFocus() const override
	{
		return false;
	}

	virtual FVector2f ComputeDesiredSize() const override
	{
		return m_desiredSize;
	}

	virtual void OnFocusReceived() override
	{
		m_focused = true;
	}

	virtual void OnFocusLost() override
	{
		m_focused = false;
	}

	virtual void Paint(FDrawList& drawList, int layer) override
	{
		const FRect outer = m_geometry.ToRect();
		const FRect inner = GetInnerRect();
		const FRect fillRect = GetFillRect(inner);

		// ±³¾°
		drawList.Add(FDrawElement::MakeBox(
			outer,
			m_backgroundColor,
			layer));

		// Ìî³ä
		if (fillRect.w > 0.0f && fillRect.h > 0.0f)
		{
			drawList.Add(FDrawElement::MakeBox(
				fillRect,
				m_fillColor,
				layer + 1));
		}

		// ±ß¿ò
		const float t = m_borderThickness;
		if (t > 0.0f)
		{
			const FColor borderColor = m_focused ? m_focusedBorderColor : m_borderColor;

			drawList.Add(FDrawElement::MakeBox(FRect(outer.x, outer.y, outer.w, t), borderColor, layer + 2));
			drawList.Add(FDrawElement::MakeBox(FRect(outer.x, outer.y + outer.h - t, outer.w, t), borderColor, layer + 2));
			drawList.Add(FDrawElement::MakeBox(FRect(outer.x, outer.y, t, outer.h), borderColor, layer + 2));
			drawList.Add(FDrawElement::MakeBox(FRect(outer.x + outer.w - t, outer.y, t, outer.h), borderColor, layer + 2));
		}
	}

private:
	FRect GetInnerRect() const
	{
		return FRect(
			m_geometry.position.x + m_padding.left,
			m_geometry.position.y + m_padding.top,
			std::max(0.0f, m_geometry.size.x - m_padding.left - m_padding.right),
			std::max(0.0f, m_geometry.size.y - m_padding.top - m_padding.bottom));
	}

	FRect GetFillRect(const FRect& inner) const
	{
		const float pct = std::max(0.0f, std::min(m_percent, 1.0f));

		if (m_orientation == EProgressBarOrientation::Horizontal)
		{
			return FRect(
				inner.x,
				inner.y,
				inner.w * pct,
				inner.h);
		}
		else
		{
			const float fillH = inner.h * pct;
			return FRect(
				inner.x,
				inner.y + (inner.h - fillH),
				inner.w,
				fillH);
		}
	}

private:
	float m_percent = 1.0f;
	bool m_focused = false;

	EProgressBarOrientation m_orientation = EProgressBarOrientation::Horizontal;

	FVector2f m_desiredSize = FVector2f(240.0f, 24.0f);
	FMargin m_padding = FMargin(2.0f, 2.0f, 2.0f, 2.0f);

	float m_borderThickness = 1.0f;

	FColor m_backgroundColor = FColor(0.08f, 0.08f, 0.10f, 0.95f);
	FColor m_fillColor = FColor(0.82f, 0.16f, 0.16f, 1.0f);
	FColor m_borderColor = FColor(0.26f, 0.26f, 0.32f, 1.0f);
	FColor m_focusedBorderColor = FColor(0.30f, 0.55f, 1.0f, 1.0f);
};

}