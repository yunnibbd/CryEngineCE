#pragma once

#include "Framework/SCompoundWidget.h"
#include <algorithm>

namespace CryUI
{

class SScrollBox : public SCompoundWidget
{
public:
	SScrollBox()
	{
		SetClipToBounds(true);
	}

	virtual const SWidgetType getType() const override
	{
		return SWidgetType::eType_SScrollBox;
	}

	void SetScrollOffset(float offset)
	{
		m_scrollOffset = std::max(0.0f, offset);
		ClampScrollOffset();
		UpdateChildGeometry();
	}

	float GetScrollOffset() const
	{
		return m_scrollOffset;
	}

	void ScrollBy(float delta)
	{
		m_scrollOffset += delta;
		ClampScrollOffset();
		UpdateChildGeometry();
	}

	void SetWheelScrollAmount(float amount)
	{
		m_wheelScrollAmount = std::max(1.0f, amount);
	}

	float GetMaxScrollOffset() const
	{
		return m_maxScrollOffset;
	}

	virtual FVector2f ComputeDesiredSize() const override
	{
		if (m_child)
		{
			return m_child->ComputeDesiredSize();
		}
		return FVector2f(0.0f, 0.0f);
	}

	virtual void Arrange(const FGeometry& allottedGeometry) override
	{
		SWidget::Arrange(allottedGeometry);
		UpdateChildGeometry();
	}

	virtual FReply OnMouseWheel(const FPointerEvent& event) override
	{
		if (!HitTest(event.screenPosition))
			return FReply::Unhandled();

		if (!m_child)
			return FReply::Unhandled();

		const FVector2f childDesired = m_child->ComputeDesiredSize();
		if (childDesired.y <= m_geometry.size.y)
			return FReply::Unhandled();

		// wheelDelta > 0 视为向上滚，内容向上回弹；wheelDelta < 0 视为向下滚，内容继续下移
		ScrollBy(-event.wheelDelta * m_wheelScrollAmount);
		return FReply::Handled();
	}

	virtual void Paint(FDrawList& drawList, int layer) override
	{
		if (!m_child || !m_child->IsVisible())
			return;

		drawList.PushClipRect(m_geometry.ToRect());
		m_child->Paint(drawList, layer + 1);
		drawList.PopClipRect();
	}

private:
	void ClampScrollOffset()
	{
		m_maxScrollOffset = 0.0f;

		if (m_child)
		{
			const FVector2f childDesired = m_child->ComputeDesiredSize();
			m_maxScrollOffset = std::max(0.0f, childDesired.y - m_geometry.size.y);
		}

		m_scrollOffset = std::max(0.0f, std::min(m_scrollOffset, m_maxScrollOffset));
	}

	void UpdateChildGeometry()
	{
		if (!m_child)
			return;

		const FVector2f childDesired = m_child->ComputeDesiredSize();

		const float childHeight = std::max(m_geometry.size.y, childDesired.y);

		m_child->Arrange(FGeometry(
			FVector2f(m_geometry.position.x, m_geometry.position.y - m_scrollOffset),
			FVector2f(m_geometry.size.x, childHeight)));

		ClampScrollOffset();
	}

private:
	float m_scrollOffset = 0.0f;
	float m_maxScrollOffset = 0.0f;
	float m_wheelScrollAmount = 32.0f;
};

}