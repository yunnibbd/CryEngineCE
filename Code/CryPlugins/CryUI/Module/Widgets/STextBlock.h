#pragma once

#include "Framework/SLeafWidget.h"
#include "Rendering/UIFontService.h"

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

	const std::string& GetText() const
	{
		return m_text;
	}

	void SetColor(const FColor& color)
	{
		m_color = color;
	}

	void SetFontSize(float fontSize)
	{
		m_fontSize = std::max(1.0f, fontSize);
	}

	void SetFontName(const std::string& fontName)
	{
		m_fontName = fontName;
	}

	void SetWrap(bool wrap)
	{
		m_wrap = wrap;
	}

	void SetMultiline(bool multiline)
	{
		m_multiline = multiline;
	}

	void SetWrapWidthHint(float width)
	{
		m_wrapWidthHint = std::max(0.0f, width);
	}

	void SetCharWidthScale(float scale)
	{
		m_charWidthScale = std::max(0.1f, scale);
	}

	void SetProportional(bool proportional)
	{
		m_proportional = proportional;
	}

	void SetClipTextToBounds(bool enabled)
	{
		m_clipTextToBounds = enabled;
	}

	virtual FVector2f ComputeDesiredSize() const override
	{
		FUITextStyle style;
		style.fontName = m_fontName;
		style.fontSize = m_fontSize;
		style.color = m_color;
		style.multiline = m_multiline;
		style.wrap = m_wrap;
		style.charWidthScale = m_charWidthScale;
		style.proportional = m_proportional;

		const float wrapWidth = (m_wrap && m_wrapWidthHint > 0.0f) ? m_wrapWidthHint : 0.0f;
		const FVector2f measured = CUIFontService::Get().MeasureText(m_text, style, wrapWidth);

		return FVector2f(
			std::max(0.0f, measured.x),
			std::max(measured.y, m_fontSize));
	}

	virtual void Paint(FDrawList& drawList, int layer) override
	{
		FColor finalColor = m_color;
		finalColor.a *= std::max(0.0f, std::min(GetRenderOpacity(), 1.0f));

		FDrawElement textEl = FDrawElement::MakeText(
			m_geometry.ToRect(),
			m_text,
			finalColor,
			m_fontSize,
			layer,
			m_fontName,
			m_multiline,
			m_wrap);

		textEl.charWidthScale = m_charWidthScale;
		textEl.proportional = m_proportional;

		if (m_clipTextToBounds)
		{
			textEl.hasClipRect = true;
			textEl.clipRect = m_geometry.ToRect();
		}

		drawList.Add(textEl);
	}

	void ApplyStyle(const FTextStyle& style)
	{
		SetColor(style.color);
		SetFontSize(style.fontSize);
		SetFontName(style.fontName);
		SetWrap(style.wrap);
		SetMultiline(style.multiline);
		SetCharWidthScale(style.charWidthScale);
		SetProportional(style.proportional);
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
	std::string m_fontName;

	FColor m_color = FColor(1, 1, 1, 1);

	float m_fontSize = 18.0f;
	float m_wrapWidthHint = 0.0f;
	float m_charWidthScale = 1.0f;

	bool m_wrap = false;
	bool m_multiline = true;
	bool m_proportional = true;
	bool m_clipTextToBounds = true;
};

}