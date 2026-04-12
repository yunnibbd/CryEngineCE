#pragma once

#include "Framework/SPanel.h"
#include "Core/UITypes.h"

namespace CryUI
{

enum class EHorizontalBoxSizeRule
{
	Auto,
	Fill
};

struct FHorizontalBoxSlot
{
	TSharedPtr<SWidget> widget;
	FMargin padding = FMargin(0.0f);
	EHorizontalBoxSizeRule sizeRule = EHorizontalBoxSizeRule::Auto;
	float fillWeight = 1.0f;
	float widthOverride = -1.0f;
};

class SHorizontalBox : public SPanel
{
public:
	void AddSlot(
		const TSharedPtr<SWidget>& child,
		const FMargin& padding = FMargin(0.0f),
		EHorizontalBoxSizeRule sizeRule = EHorizontalBoxSizeRule::Auto,
		float fillWeight = 1.0f,
		float widthOverride = -1.0f)
	{
		if (!child)
			return;

		FHorizontalBoxSlot slot;
		slot.widget = child;
		slot.padding = padding;
		slot.sizeRule = sizeRule;
		slot.fillWeight = fillWeight;
		slot.widthOverride = widthOverride;

		m_slots.push_back(slot);
		m_children.push_back(child);
	}

	virtual FVector2f ComputeDesiredSize() const override
	{
		float totalWidth = 0.0f;
		float maxHeight = 0.0f;

		for (const auto& slot : m_slots)
		{
			if (!slot.widget)
				continue;

			const FVector2f desired = slot.widget->ComputeDesiredSize();

			float childWidth =
				(slot.widthOverride >= 0.0f) ? slot.widthOverride : desired.x;

			childWidth += slot.padding.left + slot.padding.right;

			const float childHeight =
				desired.y + slot.padding.top + slot.padding.bottom;

			totalWidth += childWidth;

			if (childHeight > maxHeight)
			{
				maxHeight = childHeight;
			}
		}

		return FVector2f(totalWidth, maxHeight);
	}

	virtual void Arrange(const FGeometry& allottedGeometry) override
	{
		SWidget::Arrange(allottedGeometry);

		float totalFixedWidth = 0.0f;
		float totalFillWeight = 0.0f;

		for (const auto& slot : m_slots)
		{
			if (!slot.widget)
				continue;

			if (slot.sizeRule == EHorizontalBoxSizeRule::Fill)
			{
				totalFillWeight += std::max(0.0f, slot.fillWeight);
			}
			else
			{
				const FVector2f desired = slot.widget->ComputeDesiredSize();
				float childWidth =
					(slot.widthOverride >= 0.0f) ? slot.widthOverride : desired.x;

				totalFixedWidth +=
					slot.padding.left + childWidth + slot.padding.right;
			}
		}

		const float remainingWidth =
			std::max(0.0f, allottedGeometry.size.x - totalFixedWidth);

		float currentX = allottedGeometry.position.x;

		for (auto& slot : m_slots)
		{
			if (!slot.widget)
				continue;

			float childWidth = 0.0f;

			if (slot.sizeRule == EHorizontalBoxSizeRule::Fill)
			{
				if (totalFillWeight > 0.0f)
				{
					childWidth = remainingWidth * (slot.fillWeight / totalFillWeight);
				}
			}
			else
			{
				const FVector2f desired = slot.widget->ComputeDesiredSize();
				childWidth =
					(slot.widthOverride >= 0.0f) ? slot.widthOverride : desired.x;
			}

			const float childX = currentX + slot.padding.left;
			const float childY = allottedGeometry.position.y + slot.padding.top;

			const float childHeight = std::max(
				0.0f,
				allottedGeometry.size.y - slot.padding.top - slot.padding.bottom);

			const float finalChildWidth = std::max(0.0f, childWidth);

			slot.widget->Arrange(FGeometry(
				FVector2f(childX, childY),
				FVector2f(finalChildWidth, childHeight)));

			currentX += slot.padding.left + finalChildWidth + slot.padding.right;
		}
	}

private:
	std::vector<FHorizontalBoxSlot> m_slots;
};

}