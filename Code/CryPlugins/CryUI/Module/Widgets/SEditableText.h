#pragma once

#include "Framework/SLeafWidget.h"
#include "Rendering/UIFontService.h"

#include <algorithm>
#include <functional>
#include <cmath>

namespace CryUI
{

class SEditableText : public SLeafWidget
{
public:
	void SetText(const std::string& text)
	{
		m_text = text;
		m_cursorIndex = std::min(m_cursorIndex, m_text.length());
		EnsureCaretVisible();
		NotifyTextChanged();
	}

	const std::string& GetText() const
	{
		return m_text;
	}

	void SetPlaceholderText(const std::string& text)
	{
		m_placeholderText = text;
	}

	void SetFontSize(float size)
	{
		m_fontSize = std::max(8.0f, size);
		EnsureCaretVisible();
	}

	void SetFontName(const std::string& fontName)
	{
		m_fontName = fontName;
		EnsureCaretVisible();
	}

	void SetTextColor(const FColor& color)
	{
		m_textColor = color;
	}

	void SetPlaceholderColor(const FColor& color)
	{
		m_placeholderColor = color;
	}

	void SetBackgroundColor(const FColor& color)
	{
		m_backgroundColor = color;
	}

	void SetBorderColor(const FColor& color)
	{
		m_borderColor = color;
	}

	void SetFocusedBorderColor(const FColor& color)
	{
		m_focusedBorderColor = color;
	}

	void SetPadding(const FMargin& padding)
	{
		m_padding = padding;
		EnsureCaretVisible();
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
	}

	virtual FVector2f ComputeDesiredSize() const override
	{
		const float textHeight = MeasureTextHeight();
		return FVector2f(
			200.0f,
			std::max(28.0f, textHeight + m_padding.top + m_padding.bottom + 2.0f));
	}

	virtual FReply OnMouseButtonDown(const FPointerEvent& event) override
	{
		if (!HitTest(event.screenPosition))
			return FReply::Unhandled();

		m_cursorIndex = FindCursorIndexFromLocalX(
			event.screenPosition.x - m_geometry.position.x);

		EnsureCaretVisible();
		return FReply::Handled();
	}

	virtual FReply OnKeyDown(const FKeyEvent& event) override
	{
		switch (event.key)
		{
		case EKeyCode::Left:
			if (m_cursorIndex > 0)
			{
				--m_cursorIndex;
				EnsureCaretVisible();
			}
			return FReply::Handled();

		case EKeyCode::Right:
			if (m_cursorIndex < m_text.length())
			{
				++m_cursorIndex;
				EnsureCaretVisible();
			}
			return FReply::Handled();

		case EKeyCode::Home:
			m_cursorIndex = 0;
			EnsureCaretVisible();
			return FReply::Handled();

		case EKeyCode::End:
			m_cursorIndex = m_text.length();
			EnsureCaretVisible();
			return FReply::Handled();

		case EKeyCode::Backspace:
			if (m_cursorIndex > 0 && !m_text.empty())
			{
				m_text.erase(m_cursorIndex - 1, 1);
				--m_cursorIndex;
				EnsureCaretVisible();
				NotifyTextChanged();
			}
			return FReply::Handled();

		case EKeyCode::DeleteKey:
			if (m_cursorIndex < m_text.length())
			{
				m_text.erase(m_cursorIndex, 1);
				EnsureCaretVisible();
				NotifyTextChanged();
			}
			return FReply::Handled();

		default:
			break;
		}

		return FReply::Unhandled();
	}

	virtual FReply OnChar(const FCharacterEvent& event) override
	{
		if (event.codepoint < 32 || event.codepoint > 126)
			return FReply::Unhandled();

		const char c = static_cast<char>(event.codepoint);
		m_text.insert(m_text.begin() + static_cast<std::ptrdiff_t>(m_cursorIndex), c);
		++m_cursorIndex;
		EnsureCaretVisible();
		NotifyTextChanged();

		return FReply::Handled();
	}

	virtual void Paint(FDrawList& drawList, int layer) override
	{
		const FRect outer = m_geometry.ToRect();

		drawList.Add(FDrawElement::MakeBox(
			outer,
			m_backgroundColor,
			layer));

		const FColor border = m_focused ? m_focusedBorderColor : m_borderColor;
		const float t = 1.0f;

		drawList.Add(FDrawElement::MakeBox(FRect(outer.x, outer.y, outer.w, t), border, layer + 1));
		drawList.Add(FDrawElement::MakeBox(FRect(outer.x, outer.y + outer.h - t, outer.w, t), border, layer + 1));
		drawList.Add(FDrawElement::MakeBox(FRect(outer.x, outer.y, t, outer.h), border, layer + 1));
		drawList.Add(FDrawElement::MakeBox(FRect(outer.x + outer.w - t, outer.y, t, outer.h), border, layer + 1));

		const FRect innerRect = GetInnerTextRect();
		drawList.PushClipRect(innerRect);

		if (m_text.empty())
		{
			if (!m_placeholderText.empty())
			{
				drawList.Add(FDrawElement::MakeText(
					innerRect,
					m_placeholderText,
					m_placeholderColor,
					m_fontSize,
					layer + 2,
					m_fontName,
					false,
					false));
			}
		}
		else
		{
			FRect textRect = innerRect;
			textRect.x -= m_horizontalScroll;

			drawList.Add(FDrawElement::MakeText(
				textRect,
				m_text,
				m_textColor,
				m_fontSize,
				layer + 2,
				m_fontName,
				false,
				false));
		}

		if (m_focused)
		{
			const float caretX = innerRect.x + MeasureTextWidth(m_text.substr(0, m_cursorIndex)) - m_horizontalScroll;
			const float caretY = innerRect.y;
			const float caretH = std::max(innerRect.h, 8.0f);

			drawList.Add(FDrawElement::MakeBox(
				FRect(caretX, caretY, 1.5f, caretH),
				FColor(1.0f, 1.0f, 1.0f, 1.0f),
				layer + 3));
		}

		drawList.PopClipRect();
	}

	void SetOnTextChanged(const std::function<void(const std::string&)>& callback)
	{
		m_onTextChanged = callback;
	}

	void NotifyTextChanged()
	{
		if (m_onTextChanged)
		{
			m_onTextChanged(m_text);
		}
	}

private:
	FUITextStyle BuildTextStyle(const FColor& color) const
	{
		FUITextStyle style;
		style.fontName = m_fontName;
		style.fontSize = m_fontSize;
		style.color = color;
		style.multiline = false;
		style.wrap = false;
		style.charWidthScale = 1.0f;
		style.proportional = true;
		return style;
	}

	FRect GetInnerTextRect() const
	{
		const FRect outer = m_geometry.ToRect();

		const float innerX = outer.x + m_padding.left;
		const float innerY = outer.y + m_padding.top;
		const float innerW = std::max(0.0f, outer.w - m_padding.left - m_padding.right);
		const float innerH = std::max(0.0f, outer.h - m_padding.top - m_padding.bottom);

		return FRect(innerX, innerY, innerW, innerH);
	}

	float MeasureTextWidth(const std::string& text) const
	{
		return CUIFontService::Get().MeasureText(
			text,
			BuildTextStyle(m_textColor)).x;
	}

	float MeasureTextHeight() const
	{
		return CUIFontService::Get().MeasureText(
			"Mg",
			BuildTextStyle(m_textColor)).y;
	}

	size_t FindCursorIndexFromLocalX(float localX) const
	{
		const float innerLeft = m_padding.left;
		const float targetX = localX - innerLeft + m_horizontalScroll;

		if (targetX <= 0.0f)
		{
			return 0;
		}

		float prevWidth = 0.0f;

		for (size_t i = 1; i <= m_text.length(); ++i)
		{
			const float currentWidth = MeasureTextWidth(m_text.substr(0, i));
			const float midpoint = (prevWidth + currentWidth) * 0.5f;

			if (targetX < midpoint)
			{
				return i - 1;
			}

			prevWidth = currentWidth;
		}

		return m_text.length();
	}

	void EnsureCaretVisible()
	{
		const float innerWidth =
			std::max(0.0f, m_geometry.size.x - m_padding.left - m_padding.right);

		const float caretX = MeasureTextWidth(m_text.substr(0, m_cursorIndex));

		if (caretX < m_horizontalScroll)
		{
			m_horizontalScroll = caretX;
		}
		else if (caretX > m_horizontalScroll + innerWidth - 2.0f)
		{
			m_horizontalScroll = caretX - innerWidth + 2.0f;
		}

		m_horizontalScroll = std::max(0.0f, m_horizontalScroll);
	}

private:
	std::string m_text;
	std::string m_placeholderText = "Enter text...";
	std::string m_fontName;

	size_t m_cursorIndex = 0;

	std::function<void(const std::string&)> m_onTextChanged;

	float m_fontSize = 18.0f;
	float m_horizontalScroll = 0.0f;

	bool m_focused = false;

	FMargin m_padding = FMargin(8.0f, 6.0f, 8.0f, 6.0f);

	FColor m_textColor = FColor(1.0f, 1.0f, 1.0f, 1.0f);
	FColor m_placeholderColor = FColor(0.55f, 0.55f, 0.60f, 1.0f);
	FColor m_backgroundColor = FColor(0.10f, 0.10f, 0.12f, 0.95f);
	FColor m_borderColor = FColor(0.32f, 0.32f, 0.38f, 1.0f);
	FColor m_focusedBorderColor = FColor(0.30f, 0.55f, 1.0f, 1.0f);
};

}