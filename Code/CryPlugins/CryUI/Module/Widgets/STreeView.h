#pragma once

#include "Framework/SWidget.h"
#include "Core/UIStyle.h"

#include <vector>
#include <string>
#include <memory>
#include <functional>
#include <algorithm>

namespace CryUI
{

class STreeView : public SWidget
{
public:
	struct STreeNode
	{
		std::string label;
		std::vector<std::shared_ptr<STreeNode>> children;
		bool expanded = true;
	};

	struct FVisibleNode
	{
		std::shared_ptr<STreeNode> node;
		int depth = 0;
	};

public:
	void ApplyStyle(const FTreeViewStyle& style)
	{
		m_backgroundColor = style.backgroundColor;
		m_rowColor = style.rowColor;
		m_rowHoverColor = style.rowHoverColor;
		m_rowSelectedColor = style.rowSelectedColor;
		m_borderColor = style.borderColor;
		m_focusedBorderColor = style.focusedBorderColor;
		m_textColor = style.textColor;
		m_selectedTextColor = style.selectedTextColor;
		m_expanderColor = style.expanderColor;
		m_expanderHoverColor = style.expanderHoverColor;

		m_borderThickness = std::max(1.0f, style.borderThickness);
		m_rowHeight = std::max(16.0f, style.rowHeight);
		m_indentWidth = std::max(8.0f, style.indentWidth);
		m_expanderSize = std::max(6.0f, style.expanderSize);
		m_itemPaddingX = std::max(0.0f, style.itemPaddingX);
		m_itemPaddingY = std::max(0.0f, style.itemPaddingY);
		m_wheelScrollAmount = std::max(1.0f, style.wheelScrollAmount);
	}

	void SetRoots(const std::vector<std::shared_ptr<STreeNode>>& roots)
	{
		m_roots = roots;
		m_selectedNode.reset();
		m_hoveredVisibleIndex = -1;
		m_pressedVisibleIndex = -1;
		RebuildVisibleNodes();
		ClampScrollOffset();
	}

	void Clear()
	{
		m_roots.clear();
		m_visibleNodes.clear();
		m_selectedNode.reset();
		m_hoveredVisibleIndex = -1;
		m_pressedVisibleIndex = -1;
		m_scrollOffset = 0.0f;
	}

	const std::vector<std::shared_ptr<STreeNode>>& GetRoots() const
	{
		return m_roots;
	}

	void SetOnSelectionChanged(const std::function<void(const std::shared_ptr<STreeNode>&)>& callback)
	{
		m_onSelectionChanged = callback;
	}

	void SetOnItemDoubleClicked(const std::function<void(const std::shared_ptr<STreeNode>&)>& callback)
	{
		m_onItemDoubleClicked = callback;
	}

	std::shared_ptr<STreeNode> GetSelectedNode() const
	{
		return m_selectedNode;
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
		m_pressedVisibleIndex = -1;
	}

	virtual FVector2f ComputeDesiredSize() const override
	{
		const float visibleRows = std::min<float>(10.0f, std::max<float>(1.0f, static_cast<float>(m_visibleNodes.size())));
		return FVector2f(240.0f, visibleRows * m_rowHeight + 2.0f);
	}

	virtual void Tick(float deltaTime) override
	{
		m_elapsedTime += deltaTime;
	}

	virtual FReply OnMouseMove(const FPointerEvent& event) override
	{
		if (!HitTest(event.screenPosition))
		{
			m_hoveredVisibleIndex = -1;
			m_hoveredExpanderIndex = -1;
			return FReply::Unhandled();
		}

		m_hoveredVisibleIndex = HitTestVisibleIndex(event.screenPosition);
		m_hoveredExpanderIndex = HitTestExpanderIndex(event.screenPosition);
		return FReply::Handled();
	}

	virtual FReply OnMouseButtonDown(const FPointerEvent& event) override
	{
		if (!HitTest(event.screenPosition))
			return FReply::Unhandled();

		const int visibleIndex = HitTestVisibleIndex(event.screenPosition);
		m_pressedVisibleIndex = visibleIndex;

		if (visibleIndex < 0 || visibleIndex >= static_cast<int>(m_visibleNodes.size()))
			return FReply::Handled();

		auto node = m_visibleNodes[visibleIndex].node;
		if (!node)
			return FReply::Handled();

		const int expanderIndex = HitTestExpanderIndex(event.screenPosition);
		if (expanderIndex == visibleIndex && !node->children.empty())
		{
			node->expanded = !node->expanded;
			RebuildVisibleNodes();
			ClampScrollOffset();
			return FReply::Handled();
		}

		SelectNode(node, true);

		const bool isDoubleClick =
			(m_lastClickedNode == node) &&
			((m_elapsedTime - m_lastClickTime) <= m_doubleClickThreshold);

		m_lastClickedNode = node;
		m_lastClickTime = m_elapsedTime;

		if (isDoubleClick && m_onItemDoubleClicked)
		{
			m_onItemDoubleClicked(node);
		}

		return FReply::Handled();
	}

	virtual FReply OnMouseButtonUp(const FPointerEvent& event) override
	{
		if (m_pressedVisibleIndex >= 0)
		{
			m_pressedVisibleIndex = -1;
			return FReply::Handled();
		}

		return FReply::Unhandled();
	}

	virtual FReply OnMouseWheel(const FPointerEvent& event) override
	{
		if (!HitTest(event.screenPosition))
			return FReply::Unhandled();

		ScrollBy(-event.wheelDelta * m_wheelScrollAmount);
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

		// border
		{
			const float t = m_borderThickness;
			const FColor border = m_focused ? m_focusedBorderColor : m_borderColor;

			drawList.Add(FDrawElement::MakeBox(FRect(outer.x, outer.y, outer.w, t), border, layer + 1));
			drawList.Add(FDrawElement::MakeBox(FRect(outer.x, outer.y + outer.h - t, outer.w, t), border, layer + 1));
			drawList.Add(FDrawElement::MakeBox(FRect(outer.x, outer.y, t, outer.h), border, layer + 1));
			drawList.Add(FDrawElement::MakeBox(FRect(outer.x + outer.w - t, outer.y, t, outer.h), border, layer + 1));
		}

		drawList.PushClipRect(outer);

		const int count = static_cast<int>(m_visibleNodes.size());

		for (int i = 0; i < count; ++i)
		{
			FRect rowRect = GetRowRect(i);

			if ((rowRect.y + rowRect.h) < outer.y || rowRect.y > (outer.y + outer.h))
				continue;

			auto node = m_visibleNodes[i].node;
			if (!node)
				continue;

			const bool selected = (m_selectedNode == node);
			const bool hovered = (m_hoveredVisibleIndex == i);

			FColor rowColor = m_rowColor;
			FColor textColor = m_textColor;

			if (selected)
			{
				rowColor = m_rowSelectedColor;
				textColor = m_selectedTextColor;
			}
			else if (hovered)
			{
				rowColor = m_rowHoverColor;
			}

			drawList.Add(FDrawElement::MakeBox(
				rowRect,
				rowColor,
				layer + 2));

			// expander
			const int depth = m_visibleNodes[i].depth;
			const float indentX = rowRect.x + m_itemPaddingX + depth * m_indentWidth;
			const FRect expanderRect = GetExpanderRect(i);

			if (!node->children.empty())
			{
				const FColor expColor =
					(m_hoveredExpanderIndex == i) ? m_expanderHoverColor : m_expanderColor;

				if (node->expanded)
				{
					// 一个简单的“减号”
					drawList.Add(FDrawElement::MakeBox(
						FRect(
							expanderRect.x,
							expanderRect.y + expanderRect.h * 0.5f - 1.0f,
							expanderRect.w,
							2.0f),
						expColor,
						layer + 3));
				}
				else
				{
					// 一个简单的“加号”
					drawList.Add(FDrawElement::MakeBox(
						FRect(
							expanderRect.x,
							expanderRect.y + expanderRect.h * 0.5f - 1.0f,
							expanderRect.w,
							2.0f),
						expColor,
						layer + 3));

					drawList.Add(FDrawElement::MakeBox(
						FRect(
							expanderRect.x + expanderRect.w * 0.5f - 1.0f,
							expanderRect.y,
							2.0f,
							expanderRect.h),
						expColor,
						layer + 3));
				}
			}

			// text
			const float textX = indentX + m_expanderSize + 6.0f;

			FDrawElement textEl = FDrawElement::MakeText(
				FRect(
					textX - 4.0f,
					rowRect.y + m_itemPaddingY - 4.0f,
					std::max(0.0f, rowRect.w - (textX - rowRect.x)),
					rowRect.h - m_itemPaddingY * 2.0f),
				node->label,
				textColor,
				18.0f,
				layer + 4);

			drawList.Add(textEl);
		}

		drawList.PopClipRect();
	}

public:
	static std::shared_ptr<STreeNode> MakeNode(const std::string& label)
	{
		auto node = std::make_shared<STreeNode>();
		node->label = label;
		return node;
	}

private:
	void SelectNode(const std::shared_ptr<STreeNode>& node, bool notify)
	{
		if (!node)
			return;

		if (m_selectedNode == node)
			return;

		m_selectedNode = node;

		const int visibleIndex = FindVisibleIndexOfNode(node);
		if (visibleIndex >= 0)
		{
			EnsureItemVisible(visibleIndex);
		}

		if (notify && m_onSelectionChanged)
		{
			m_onSelectionChanged(node);
		}
	}

	void RebuildVisibleNodes()
	{
		m_visibleNodes.clear();

		for (const auto& root : m_roots)
		{
			AppendVisibleNode(root, 0);
		}
	}

	void AppendVisibleNode(const std::shared_ptr<STreeNode>& node, int depth)
	{
		if (!node)
			return;

		FVisibleNode entry;
		entry.node = node;
		entry.depth = depth;
		m_visibleNodes.push_back(entry);

		if (node->expanded)
		{
			for (const auto& child : node->children)
			{
				AppendVisibleNode(child, depth + 1);
			}
		}
	}

	int FindVisibleIndexOfNode(const std::shared_ptr<STreeNode>& node) const
	{
		for (int i = 0; i < static_cast<int>(m_visibleNodes.size()); ++i)
		{
			if (m_visibleNodes[i].node == node)
				return i;
		}
		return -1;
	}

	void ScrollBy(float delta)
	{
		m_scrollOffset += delta;
		ClampScrollOffset();
	}

	void ClampScrollOffset()
	{
		const float contentHeight = static_cast<float>(m_visibleNodes.size()) * m_rowHeight;
		const float viewHeight = m_geometry.size.y;
		const float maxOffset = std::max(0.0f, contentHeight - viewHeight);

		m_scrollOffset = std::max(0.0f, std::min(m_scrollOffset, maxOffset));
	}

	void EnsureItemVisible(int visibleIndex)
	{
		if (visibleIndex < 0 || visibleIndex >= static_cast<int>(m_visibleNodes.size()))
			return;

		const float itemTop = visibleIndex * m_rowHeight;
		const float itemBottom = itemTop + m_rowHeight;
		const float viewTop = m_scrollOffset;
		const float viewBottom = m_scrollOffset + m_geometry.size.y;

		if (itemTop < viewTop)
		{
			m_scrollOffset = itemTop;
		}
		else if (itemBottom > viewBottom)
		{
			m_scrollOffset = itemBottom - m_geometry.size.y;
		}

		ClampScrollOffset();
	}

	int HitTestVisibleIndex(const FVector2f& point) const
	{
		if (!HitTest(point))
			return -1;

		const float localY = point.y - m_geometry.position.y + m_scrollOffset;
		if (localY < 0.0f)
			return -1;

		const int index = static_cast<int>(localY / m_rowHeight);
		if (index < 0 || index >= static_cast<int>(m_visibleNodes.size()))
			return -1;

		return index;
	}

	int HitTestExpanderIndex(const FVector2f& point) const
	{
		const int index = HitTestVisibleIndex(point);
		if (index < 0 || index >= static_cast<int>(m_visibleNodes.size()))
			return -1;

		auto node = m_visibleNodes[index].node;
		if (!node || node->children.empty())
			return -1;

		return GetExpanderRect(index).Contains(point) ? index : -1;
	}

	FRect GetRowRect(int visibleIndex) const
	{
		return FRect(
			m_geometry.position.x + 1.0f,
			m_geometry.position.y + visibleIndex * m_rowHeight - m_scrollOffset + 1.0f,
			std::max(0.0f, m_geometry.size.x - 2.0f),
			m_rowHeight - 1.0f);
	}

	FRect GetExpanderRect(int visibleIndex) const
	{
		const FRect rowRect = GetRowRect(visibleIndex);
		const int depth = m_visibleNodes[visibleIndex].depth;

		const float x = rowRect.x + m_itemPaddingX + depth * m_indentWidth;
		const float y = rowRect.y + (rowRect.h - m_expanderSize) * 0.5f;

		return FRect(x, y, m_expanderSize, m_expanderSize);
	}

private:
	std::vector<std::shared_ptr<STreeNode>> m_roots;
	std::vector<FVisibleNode> m_visibleNodes;

	std::shared_ptr<STreeNode> m_selectedNode;
	std::shared_ptr<STreeNode> m_lastClickedNode;

	int m_hoveredVisibleIndex = -1;
	int m_hoveredExpanderIndex = -1;
	int m_pressedVisibleIndex = -1;

	float m_scrollOffset = 0.0f;
	float m_wheelScrollAmount = 36.0f;

	float m_elapsedTime = 0.0f;
	float m_lastClickTime = -1000.0f;
	float m_doubleClickThreshold = 0.30f;

	bool m_focused = false;

	float m_rowHeight = 28.0f;
	float m_indentWidth = 16.0f;
	float m_expanderSize = 10.0f;
	float m_itemPaddingX = 8.0f;
	float m_itemPaddingY = 4.0f;
	float m_borderThickness = 1.0f;

	FColor m_backgroundColor = FColor(0.10f, 0.10f, 0.12f, 0.96f);
	FColor m_rowColor = FColor(0.14f, 0.14f, 0.18f, 0.95f);
	FColor m_rowHoverColor = FColor(0.20f, 0.20f, 0.26f, 0.95f);
	FColor m_rowSelectedColor = FColor(0.20f, 0.45f, 0.95f, 0.95f);

	FColor m_borderColor = FColor(0.35f, 0.35f, 0.42f, 1.0f);
	FColor m_focusedBorderColor = FColor(0.30f, 0.55f, 1.0f, 1.0f);

	FColor m_textColor = FColor(0.92f, 0.92f, 0.95f, 1.0f);
	FColor m_selectedTextColor = FColor(1.0f, 1.0f, 1.0f, 1.0f);

	FColor m_expanderColor = FColor(0.78f, 0.78f, 0.84f, 1.0f);
	FColor m_expanderHoverColor = FColor(1.0f, 1.0f, 1.0f, 1.0f);

	std::function<void(const std::shared_ptr<STreeNode>&)> m_onSelectionChanged;
	std::function<void(const std::shared_ptr<STreeNode>&)> m_onItemDoubleClicked;
};

}