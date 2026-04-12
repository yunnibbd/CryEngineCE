#pragma once

#include "SWidget.h"

namespace CryUI
{

class SPanel : public SWidget
{
public:
	virtual const SWidgetType getType() const
	{
		return SWidgetType::eType_SPanel;
	}

	void AddChild(const TSharedPtr<SWidget>& child)
	{
		if (child)
		{
			m_children.push_back(child);
		}
	}

	const std::vector<TSharedPtr<SWidget>>& GetChildren() const
	{
		return m_children;
	}

	void Tick(float deltaTime) override
	{
		for (const auto& child : m_children)
		{
			if (child && child->IsVisible())
			{
				child->Tick(deltaTime);
			}
		}
	}

	void Paint(FDrawList& drawList, int layer) override
	{
		const bool useClip = GetClipToBounds();

		if (useClip)
		{
			drawList.PushClipRect(m_geometry.ToRect());
		}

		int childLayer = layer + 1;
		for (const auto& child : m_children)
		{
			if (child && child->IsVisible())
			{
				child->Paint(drawList, childLayer);
			}
		}

		if (useClip)
		{
			drawList.PopClipRect();
		}
	}

protected:
	std::vector<TSharedPtr<SWidget>> m_children;
};

}