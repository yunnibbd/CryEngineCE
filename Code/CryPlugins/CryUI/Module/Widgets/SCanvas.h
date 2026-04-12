#pragma once

#include "Framework/SPanel.h"

namespace CryUI
{

struct FCanvasSlot
{
	TSharedPtr<SWidget> widget;
	FVector2f position;
	FVector2f size;
};

class SCanvas : public SPanel
{
public:
	void AddChildAt(const TSharedPtr<SWidget>& child, const FVector2f& position, const FVector2f& size)
	{
		if (!child)
			return;

		m_slots.push_back({ child, position, size });
		m_children.push_back(child);
	}

	void Arrange(const FGeometry& allottedGeometry) override
	{
		SWidget::Arrange(allottedGeometry);

		for (auto& slot : m_slots)
		{
			if (slot.widget)
			{
				slot.widget->Arrange(FGeometry(
					FVector2f(
						allottedGeometry.position.x + slot.position.x,
						allottedGeometry.position.y + slot.position.y),
					slot.size));
			}
		}
	}

private:
	std::vector<FCanvasSlot> m_slots;
};

}