#pragma once

#include "Framework/SPanel.h"
#include "Core/UITypes.h"

namespace CryUI
{

enum class EVerticalBoxSizeRule
{
	Auto,
	Fill
};

struct FVerticalBoxSlot
{
	TSharedPtr<SWidget> widget;
	FMargin padding = FMargin(0.0f);
	EVerticalBoxSizeRule sizeRule = EVerticalBoxSizeRule::Auto;
	float fillWeight = 1.0f;
	float heightOverride = -1.0f;
};

class SVerticalBox : public SPanel
{
public:
	void AddSlot(
		const TSharedPtr<SWidget>& child,
		const FMargin& padding = FMargin(0.0f),
		EVerticalBoxSizeRule sizeRule = EVerticalBoxSizeRule::Auto,
		float fillWeight = 1.0f,
		float heightOverride = -1.0f)
	{
		if (!child)
			return;

		FVerticalBoxSlot slot;
		slot.widget = child;
		slot.padding = padding;
		slot.sizeRule = sizeRule;
		slot.fillWeight = fillWeight;
		slot.heightOverride = heightOverride;

		m_slots.push_back(slot);
		m_children.push_back(child);
	}

	virtual FVector2f ComputeDesiredSize() const override
	{
		float maxWidth = 0.0f;
		float totalHeight = 0.0f;

		for (const auto& slot : m_slots)
		{
			if (!slot.widget)
				continue;

			const FVector2f desired = slot.widget->ComputeDesiredSize();

			const float childWidth =
				desired.x + slot.padding.left + slot.padding.right;

			float childHeight =
				(slot.heightOverride >= 0.0f) ? slot.heightOverride : desired.y;

			childHeight += slot.padding.top + slot.padding.bottom;

			if (childWidth > maxWidth)
			{
				maxWidth = childWidth;
			}

			totalHeight += childHeight;
		}

		return FVector2f(maxWidth, totalHeight);
	}

	virtual void Arrange(const FGeometry& allottedGeometry) override
	{
		SWidget::Arrange(allottedGeometry);

		float totalFixedHeight = 0.0f;
		float totalFillWeight = 0.0f;

		for (const auto& slot : m_slots)
		{
			if (!slot.widget)
				continue;

			if (slot.sizeRule == EVerticalBoxSizeRule::Fill)
			{
				totalFillWeight += std::max(0.0f, slot.fillWeight);
			}
			else
			{
				const FVector2f desired = slot.widget->ComputeDesiredSize();
				float childHeight =
					(slot.heightOverride >= 0.0f) ? slot.heightOverride : desired.y;

				totalFixedHeight +=
					slot.padding.top + childHeight + slot.padding.bottom;
			}
		}

		const float remainingHeight =
			std::max(0.0f, allottedGeometry.size.y - totalFixedHeight);

		float currentY = allottedGeometry.position.y;

		for (auto& slot : m_slots)
		{
			if (!slot.widget)
				continue;

			float childHeight = 0.0f;

			if (slot.sizeRule == EVerticalBoxSizeRule::Fill)
			{
				if (totalFillWeight > 0.0f)
				{
					childHeight = remainingHeight * (slot.fillWeight / totalFillWeight);
				}
			}
			else
			{
				const FVector2f desired = slot.widget->ComputeDesiredSize();
				childHeight =
					(slot.heightOverride >= 0.0f) ? slot.heightOverride : desired.y;
			}

			const float childX = allottedGeometry.position.x + slot.padding.left;
			const float childY = currentY + slot.padding.top;

			const float childWidth = std::max(
				0.0f,
				allottedGeometry.size.x - slot.padding.left - slot.padding.right);

			const float finalChildHeight = std::max(0.0f, childHeight);

			slot.widget->Arrange(FGeometry(
				FVector2f(childX, childY),
				FVector2f(childWidth, finalChildHeight)));

			currentY += slot.padding.top + finalChildHeight + slot.padding.bottom;
		}
	}

private:
	std::vector<FVerticalBoxSlot> m_slots;
};

}