#pragma once

#include "SWidget.h"

namespace CryUI
{

class SCompoundWidget : public SWidget
{
public:
	virtual const SWidgetType getType() const override
	{
		return SWidgetType::eType_SCompoundWidget;
	}

	void SetChild(const TSharedPtr<SWidget>& child)
	{
		m_child = child;
	}

	TSharedPtr<SWidget> GetChild() const
	{
		return m_child;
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

		if (m_child && m_child->IsVisible())
		{
			m_child->Arrange(allottedGeometry);
		}
	}

	virtual void Tick(float deltaTime) override
	{
		if (m_child && m_child->IsVisible())
		{
			m_child->Tick(deltaTime);
		}
	}

	virtual void Paint(FDrawList& drawList, int layer) override
	{
		if (!m_child || !m_child->IsVisible())
			return;

		if (GetClipToBounds())
		{
			drawList.PushClipRect(m_geometry.ToRect());
			m_child->Paint(drawList, layer + 1);
			drawList.PopClipRect();
		}
		else
		{
			m_child->Paint(drawList, layer + 1);
		}
	}

protected:
	TSharedPtr<SWidget> m_child;
};

}