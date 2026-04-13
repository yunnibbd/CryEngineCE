#pragma once

#include "Framework/SLeafWidget.h"
#include <algorithm>
#include <functional>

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
		return FVector2f(200.0f, std::max(28.0f, m_fontSize + 12.0f));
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

		// background
		drawList.Add(FDrawElement::MakeBox(
			outer,
			m_backgroundColor,
			layer));

		// border: top bottom left right
		const FColor border = m_focused ? m_focusedBorderColor : m_borderColor;
		const float t = 1.0f;

		drawList.Add(FDrawElement::MakeBox(FRect(outer.x, outer.y, outer.w, t), border, layer + 1));
		drawList.Add(FDrawElement::MakeBox(FRect(outer.x, outer.y + outer.h - t, outer.w, t), border, layer + 1));
		drawList.Add(FDrawElement::MakeBox(FRect(outer.x, outer.y, t, outer.h), border, layer + 1));
		drawList.Add(FDrawElement::MakeBox(FRect(outer.x + outer.w - t, outer.y, t, outer.h), border, layer + 1));

		drawList.PushClipRect(outer);

		const float innerX = outer.x + m_padding.left;
		const float innerY = outer.y + m_padding.top;
		const float baselineY = innerY;

		if (m_text.empty())
		{
			if (!m_placeholderText.empty())
			{
				FDrawElement textEl = FDrawElement::MakeText(
					FRect(innerX - 4.0f, baselineY - 4.0f, outer.w, m_fontSize + 8.0f),
					m_placeholderText,
					m_placeholderColor,
					m_fontSize,
					layer + 2);

				drawList.Add(textEl);
			}
		}
		else
		{
			FDrawElement textEl = FDrawElement::MakeText(
				FRect(innerX - 4.0f - m_horizontalScroll, baselineY - 4.0f, outer.w, m_fontSize + 8.0f),
				m_text,
				m_textColor,
				m_fontSize,
				layer + 2);

			drawList.Add(textEl);
		}

		if (m_focused)
		{
			const float caretX = innerX + EstimateTextWidth(m_text.substr(0, m_cursorIndex)) - m_horizontalScroll;
			const float caretY = outer.y + 4.0f;
			const float caretH = std::max(outer.h - 8.0f, 8.0f);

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
	float EstimateCharWidth() const
	{
		return m_fontSize * 0.55f;
	}

	float EstimateTextWidth(const std::string& text) const
	{
		return static_cast<float>(text.length()) * EstimateCharWidth();
	}

	size_t FindCursorIndexFromLocalX(float localX) const
	{
		const float innerLeft = m_padding.left;
		const float textX = localX - innerLeft + m_horizontalScroll;

		if (textX <= 0.0f)
			return 0;

		const float cw = EstimateCharWidth();
		size_t index = static_cast<size_t>(textX / std::max(cw, 1.0f) + 0.5f);
		return std::min(index, m_text.length());
	}

	void EnsureCaretVisible()
	{
		const float innerWidth =
			std::max(0.0f, m_geometry.size.x - m_padding.left - m_padding.right);

		const float caretX = EstimateTextWidth(m_text.substr(0, m_cursorIndex));

		if (caretX < m_horizontalScroll)
		{
			m_horizontalScroll = caretX;
		}
		else if (caretX > m_horizontalScroll + innerWidth - 8.0f)
		{
			m_horizontalScroll = caretX - innerWidth + 8.0f;
		}

		m_horizontalScroll = std::max(0.0f, m_horizontalScroll);
	}

private:
	std::string m_text;
	std::string m_placeholderText = "Enter text...";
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