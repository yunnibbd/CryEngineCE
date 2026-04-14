#pragma once

#include "Framework/SLeafWidget.h"
#include <algorithm>

namespace CryUI
{

class STextBlock : public SLeafWidget
{
public:
	void SetText(const std::string& text)
	{
		m_text = text;
	}

	void SetColor(const FColor& color)
	{
		m_color = color;
	}

	void SetFontSize(float fontSize)
	{
		m_fontSize = fontSize;
	}

	virtual FVector2f ComputeDesiredSize() const override
	{
		const float width = static_cast<float>(m_text.length()) * (m_fontSize * 0.5f);
		const float height = m_fontSize + 8.0f;
		return FVector2f(width, height);
	}

	virtual void Paint(FDrawList& drawList, int layer) override
	{
		FColor finalColor = m_color;
		finalColor.a *= std::max(0.0f, std::min(GetRenderOpacity(), 1.0f));

		drawList.Add(FDrawElement::MakeText(
			m_geometry.ToRect(),
			m_text,
			finalColor,
			m_fontSize,
			layer));
	}

	void ApplyStyle(const FTextStyle& style)
	{
		SetColor(style.color);
		SetFontSize(style.fontSize);
	}

	virtual void SetRenderOpacity(float opacity) override
	{
		SWidget::SetRenderOpacity(opacity);
	}

	virtual float GetRenderOpacity() const override
	{
		return SWidget::GetRenderOpacity();
	}

private:
	std::string m_text = "Text";
	FColor m_color = FColor(1, 1, 1, 1);
	float m_fontSize = 18.0f;
};

}