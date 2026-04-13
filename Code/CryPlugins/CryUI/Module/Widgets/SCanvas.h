#pragma once

#include "Framework/SPanel.h"

namespace CryUI
{

struct FCanvasSlot
{
	TSharedPtr<SWidget> widget;
	FVector2f position;
	FVector2f size;

	FVector2f anchor = FVector2f(0.0f, 0.0f);
	FVector2f alignment = FVector2f(0.0f, 0.0f);
	int zOrder = 0;
};

class SCanvas : public SPanel
{
public:
	void AddChildAt(
		const TSharedPtr<SWidget>& child,
		const FVector2f& position,
		const FVector2f& size,
		const FVector2f& anchor = FVector2f(0.0f, 0.0f),
		const FVector2f& alignment = FVector2f(0.0f, 0.0f),
		int zOrder = 0)
	{
		if (!child)
			return;

		FCanvasSlot slot;
		slot.widget = child;
		slot.position = position;
		slot.size = size;
		slot.anchor = anchor;
		slot.alignment = alignment;
		slot.zOrder = zOrder;

		auto it = std::upper_bound(
			m_slots.begin(),
			m_slots.end(),
			zOrder,
			[](int lhs, const FCanvasSlot& rhs)
			{
				return lhs < rhs.zOrder;
			});

		const size_t insertIndex = static_cast<size_t>(std::distance(m_slots.begin(), it));
		m_slots.insert(it, slot);
		m_children.insert(m_children.begin() + insertIndex, child);
	}

	void Arrange(const FGeometry& allottedGeometry) override
	{
		SWidget::Arrange(allottedGeometry);

		for (auto& slot : m_slots)
		{
			if (!slot.widget)
				continue;

			const float anchorX =
				allottedGeometry.position.x + allottedGeometry.size.x * slot.anchor.x;
			const float anchorY =
				allottedGeometry.position.y + allottedGeometry.size.y * slot.anchor.y;

			const float finalX =
				anchorX + slot.position.x - slot.alignment.x * slot.size.x;
			const float finalY =
				anchorY + slot.position.y - slot.alignment.y * slot.size.y;

			slot.widget->Arrange(FGeometry(
				FVector2f(finalX, finalY),
				slot.size));
		}
	}

private:
	std::vector<FCanvasSlot> m_slots;
};

}