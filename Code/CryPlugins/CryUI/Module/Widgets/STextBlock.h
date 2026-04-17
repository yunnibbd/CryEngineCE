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

	void SetMaxDesiredWidth(float width)
	{
		m_maxDesiredWidth = std::max(0.0f, width);
	}

	void ClearMaxDesiredWidth()
	{
		m_maxDesiredWidth = 0.0f;
	}

	void SetUseGeometryWidthForWrap(bool enabled)
	{
		m_useGeometryWidthForWrap = enabled;
	}

	void SetUseEllipsis(bool enabled)
	{
		m_useEllipsis = enabled;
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

	virtual void Arrange(const FGeometry& allottedGeometry) override
	{
		SWidget::Arrange(allottedGeometry);
	}

	virtual FVector2f ComputeDesiredSize() const override
	{
		FUITextStyle style = BuildTextStyle(m_color);

		float measureWidth = 0.0f;
		if (m_wrap)
		{
			if (m_wrapWidthHint > 0.0f)
			{
				measureWidth = m_wrapWidthHint;
			}
			else if (m_maxDesiredWidth > 0.0f)
			{
				measureWidth = m_maxDesiredWidth;
			}
			else if (m_useGeometryWidthForWrap && m_geometry.size.x > 0.0f)
			{
				measureWidth = m_geometry.size.x;
			}
		}

		const FVector2f measured = CUIFontService::Get().MeasureText(
			m_text,
			style,
			measureWidth);

		float finalWidth = std::max(0.0f, measured.x);
		if (m_maxDesiredWidth > 0.0f)
		{
			finalWidth = std::min(finalWidth, m_maxDesiredWidth);
		}

		return FVector2f(
			finalWidth,
			std::max(measured.y, m_fontSize));
	}

	virtual void Paint(FDrawList& drawList, int layer) override
	{
		FColor finalColor = m_color;
		finalColor.a *= std::max(0.0f, std::min(GetRenderOpacity(), 1.0f));

		FUITextStyle style = BuildTextStyle(finalColor);

		std::string displayText = m_text;
		const FRect rect = m_geometry.ToRect();

		if (!m_wrap && m_useEllipsis && rect.w > 0.0f)
		{
			displayText = CUIFontService::Get().FitTextWithEllipsis(
				displayText,
				style,
				rect.w);
		}

		FDrawElement textEl = FDrawElement::MakeText(
			rect,
			displayText,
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
			textEl.clipRect = rect;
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
	FUITextStyle BuildTextStyle(const FColor& color) const
	{
		FUITextStyle style;
		style.fontName = m_fontName;
		style.fontSize = m_fontSize;
		style.color = color;
		style.multiline = m_multiline;
		style.wrap = m_wrap;
		style.charWidthScale = m_charWidthScale;
		style.proportional = m_proportional;
		return style;
	}

private:
	std::string m_text = "Text";
	std::string m_fontName;

	FColor m_color = FColor(1, 1, 1, 1);

	float m_fontSize = 18.0f;
	float m_wrapWidthHint = 0.0f;
	float m_maxDesiredWidth = 0.0f;
	float m_charWidthScale = 1.0f;

	bool m_wrap = false;
	bool m_multiline = true;
	bool m_proportional = true;
	bool m_clipTextToBounds = true;
	bool m_useGeometryWidthForWrap = true;
	bool m_useEllipsis = false;
};

}