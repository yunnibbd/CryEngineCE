#pragma once

#include "Framework/SWidget.h"
#include "Core/UIStyle.h"

#include <functional>
#include <algorithm>
#include <cmath>

namespace CryUI
{

class SSlider : public SWidget
{
public:
	virtual const SWidgetType getType() const override
	{
		return SWidgetType::eType_SSlider;
	}

	void ApplyStyle(const FSliderStyle& style)
	{
		m_trackColor = style.trackColor;
		m_fillColor = style.fillColor;
		m_thumbColor = style.thumbColor;
		m_thumbHoverColor = style.thumbHoverColor;
		m_thumbPressedColor = style.thumbPressedColor;
		m_borderColor = style.borderColor;
		m_focusedBorderColor = style.focusedBorderColor;
		m_trackHeight = std::max(2.0f, style.trackHeight);
		m_thumbWidth = std::max(6.0f, style.thumbWidth);
		m_thumbHeight = std::max(6.0f, style.thumbHeight);
		m_borderThickness = std::max(1.0f, style.borderThickness);
	}

	void SetRange(float minValue, float maxValue)
	{
		if (maxValue < minValue)
			std::swap(minValue, maxValue);

		m_minValue = minValue;
		m_maxValue = maxValue;

		if (fabsf(m_maxValue - m_minValue) < 1e-6f)
		{
			m_maxValue = m_minValue + 1.0f;
		}

		SetValue(m_value);
	}

	void SetValue(float value)
	{
		const float clamped = ClampAndSnap(value);
		if (fabsf(clamped - m_value) < 1e-6f)
			return;

		m_value = clamped;

		if (m_onValueChanged)
		{
			m_onValueChanged(m_value);
		}
	}

	float GetValue() const
	{
		return m_value;
	}

	void SetStepSize(float step)
	{
		m_stepSize = std::max(0.0f, step);
		SetValue(m_value);
	}

	void SetKeyboardStep(float step)
	{
		m_keyboardStep = std::max(0.0f, step);
	}

	void SetOnValueChanged(const std::function<void(float)>& callback)
	{
		m_onValueChanged = callback;
	}

	bool IsDraggingSlider() const
	{
		return m_dragging;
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
		m_dragging = false;
		m_pressed = false;
	}

	virtual FVector2f ComputeDesiredSize() const override
	{
		return FVector2f(180.0f, std::max(24.0f, m_thumbHeight + 6.0f));
	}

	virtual FReply OnMouseMove(const FPointerEvent& event) override
	{
		if (m_dragging)
		{
			UpdateValueFromMouseX(event.screenPosition.x);
			m_hovered = true;
			return FReply::Handled();
		}

		m_hovered = HitTest(event.screenPosition);
		return m_hovered ? FReply::Handled() : FReply::Unhandled();
	}

	virtual FReply OnMouseButtonDown(const FPointerEvent& event) override
	{
		if (!HitTest(event.screenPosition))
			return FReply::Unhandled();

		m_pressed = true;
		m_dragging = true;
		m_hovered = true;
		UpdateValueFromMouseX(event.screenPosition.x);

		return FReply::Handled()
			.CaptureMouse()
			.SetKeyboardFocus();
	}

	virtual FReply OnMouseButtonUp(const FPointerEvent& event) override
	{
		const bool wasDragging = m_dragging;

		m_pressed = false;
		m_dragging = false;
		m_hovered = HitTest(event.screenPosition);

		if (wasDragging)
		{
			return FReply::Handled().ReleaseMouse();
		}

		return FReply::Unhandled();
	}

	virtual FReply OnKeyDown(const FKeyEvent& event) override
	{
		const float defaultStep = (m_stepSize > 0.0f) ? m_stepSize : (m_maxValue - m_minValue) * 0.05f;
		const float keyStep = (m_keyboardStep > 0.0f) ? m_keyboardStep : defaultStep;

		switch (event.key)
		{
		case EKeyCode::Left:
			SetValue(m_value - keyStep);
			return FReply::Handled();

		case EKeyCode::Right:
			SetValue(m_value + keyStep);
			return FReply::Handled();

		case EKeyCode::Home:
			SetValue(m_minValue);
			return FReply::Handled();

		case EKeyCode::End:
			SetValue(m_maxValue);
			return FReply::Handled();

		default:
			break;
		}

		return FReply::Unhandled();
	}

	virtual void Paint(FDrawList& drawList, int layer) override
	{
		const FRect outer = m_geometry.ToRect();
		const FRect track = GetTrackRect();
		const FRect fill = GetFillRect();
		const FRect thumb = GetThumbRect();

		drawList.Add(FDrawElement::MakeBox(track, m_trackColor, layer));
		drawList.Add(FDrawElement::MakeBox(fill, m_fillColor, layer + 1));

		FColor thumbColor = m_thumbColor;
		if (m_pressed || m_dragging)
		{
			thumbColor = m_thumbPressedColor;
		}
		else if (m_hovered)
		{
			thumbColor = m_thumbHoverColor;
		}

		drawList.Add(FDrawElement::MakeBox(thumb, thumbColor, layer + 2));

		const float t = m_borderThickness;
		const FColor borderColor = m_focused ? m_focusedBorderColor : m_borderColor;

		drawList.Add(FDrawElement::MakeBox(FRect(thumb.x, thumb.y, thumb.w, t), borderColor, layer + 3));
		drawList.Add(FDrawElement::MakeBox(FRect(thumb.x, thumb.y + thumb.h - t, thumb.w, t), borderColor, layer + 3));
		drawList.Add(FDrawElement::MakeBox(FRect(thumb.x, thumb.y, t, thumb.h), borderColor, layer + 3));
		drawList.Add(FDrawElement::MakeBox(FRect(thumb.x + thumb.w - t, thumb.y, t, thumb.h), borderColor, layer + 3));

		if (m_focused)
		{
			drawList.Add(FDrawElement::MakeBox(FRect(outer.x, outer.y, outer.w, 1.0f), m_focusedBorderColor, layer + 4));
			drawList.Add(FDrawElement::MakeBox(FRect(outer.x, outer.y + outer.h - 1.0f, outer.w, 1.0f), m_focusedBorderColor, layer + 4));
			drawList.Add(FDrawElement::MakeBox(FRect(outer.x, outer.y, 1.0f, outer.h), m_focusedBorderColor, layer + 4));
			drawList.Add(FDrawElement::MakeBox(FRect(outer.x + outer.w - 1.0f, outer.y, 1.0f, outer.h), m_focusedBorderColor, layer + 4));
		}
	}

private:
	float ClampAndSnap(float value) const
	{
		float clamped = std::max(m_minValue, std::min(value, m_maxValue));

		if (m_stepSize > 0.0f)
		{
			const float steps = roundf((clamped - m_minValue) / m_stepSize);
			clamped = m_minValue + steps * m_stepSize;
			clamped = std::max(m_minValue, std::min(clamped, m_maxValue));
		}

		return clamped;
	}

	float GetNormalizedValue() const
	{
		const float range = m_maxValue - m_minValue;
		if (range <= 1e-6f)
			return 0.0f;

		return (m_value - m_minValue) / range;
	}

	FRect GetTrackRect() const
	{
		const float paddingX = m_thumbWidth * 0.5f;
		const float x = m_geometry.position.x + paddingX;
		const float w = std::max(1.0f, m_geometry.size.x - paddingX * 2.0f);
		const float y = m_geometry.position.y + (m_geometry.size.y - m_trackHeight) * 0.5f;

		return FRect(x, y, w, m_trackHeight);
	}

	FRect GetFillRect() const
	{
		const FRect track = GetTrackRect();
		const float norm = std::max(0.0f, std::min(GetNormalizedValue(), 1.0f));
		const float fillW = std::max(0.0f, track.w * norm);

		return FRect(track.x, track.y, fillW, track.h);
	}

	FRect GetThumbRect() const
	{
		const FRect track = GetTrackRect();
		const float norm = std::max(0.0f, std::min(GetNormalizedValue(), 1.0f));
		const float centerX = track.x + track.w * norm;
		const float x = centerX - m_thumbWidth * 0.5f;
		const float y = m_geometry.position.y + (m_geometry.size.y - m_thumbHeight) * 0.5f;

		return FRect(x, y, m_thumbWidth, m_thumbHeight);
	}

	void UpdateValueFromMouseX(float mouseX)
	{
		const FRect track = GetTrackRect();
		const float local = std::max(0.0f, std::min(mouseX - track.x, track.w));
		const float norm = (track.w > 1e-6f) ? (local / track.w) : 0.0f;
		const float newValue = m_minValue + (m_maxValue - m_minValue) * norm;
		SetValue(newValue);
	}

private:
	float m_minValue = 0.0f;
	float m_maxValue = 1.0f;
	float m_value = 0.5f;

	float m_stepSize = 0.0f;
	float m_keyboardStep = 0.0f;

	bool m_hovered = false;
	bool m_pressed = false;
	bool m_dragging = false;
	bool m_focused = false;

	float m_trackHeight = 6.0f;
	float m_thumbWidth = 12.0f;
	float m_thumbHeight = 18.0f;
	float m_borderThickness = 1.0f;

	FColor m_trackColor = FColor(0.12f, 0.12f, 0.15f, 1.0f);
	FColor m_fillColor = FColor(0.20f, 0.45f, 0.95f, 1.0f);
	FColor m_thumbColor = FColor(0.75f, 0.75f, 0.80f, 1.0f);
	FColor m_thumbHoverColor = FColor(0.90f, 0.90f, 0.95f, 1.0f);
	FColor m_thumbPressedColor = FColor(0.60f, 0.78f, 1.0f, 1.0f);

	FColor m_borderColor = FColor(0.36f, 0.36f, 0.44f, 1.0f);
	FColor m_focusedBorderColor = FColor(0.30f, 0.55f, 1.0f, 1.0f);

	std::function<void(float)> m_onValueChanged;
};

}