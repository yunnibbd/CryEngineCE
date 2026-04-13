#pragma once

#include "Framework/SPanel.h"
#include "Widgets/STabButton.h"
#include "Widgets/STextBlock.h"
#include "Core/UIStyle.h"

#include <vector>
#include <string>
#include <functional>
#include <algorithm>

namespace CryUI
{

class STabBar : public SPanel
{
public:
	struct STab
	{
		std::string id;
		std::string label;
		TSharedPtr<STabButton> button;
		TSharedPtr<SWidget> content;
	};

	void ApplyStyle(const FTabBarStyle& tabBarStyle, const FTabButtonStyle& tabButtonStyle)
	{
		m_headerBackgroundColor = tabBarStyle.headerBackgroundColor;
		m_contentBackgroundColor = tabBarStyle.contentBackgroundColor;
		m_borderColor = tabBarStyle.borderColor;
		m_borderThickness = tabBarStyle.borderThickness;
		m_tabSpacing = tabBarStyle.tabSpacing;
		m_headerHeight = tabBarStyle.headerHeight;
		m_contentPadding = tabBarStyle.contentPadding;

		m_tabButtonStyle = tabButtonStyle;

		for (auto& tab : m_tabs)
		{
			if (tab.button)
			{
				tab.button->ApplyStyle(m_tabButtonStyle);
			}
		}
	}

	int AddTab(const std::string& id, const std::string& label, const TSharedPtr<SWidget>& content)
	{
		STab tab;
		tab.id = id;
		tab.label = label;
		tab.content = content;

		tab.button = MakeShared<STabButton>();
		tab.button->ApplyStyle(m_tabButtonStyle);

		{
			auto text = MakeShared<STextBlock>();
			text->SetText(label);
			text->ApplyStyle(m_tabButtonStyle.textStyle);
			tab.button->SetChild(text);
		}

		const int index = static_cast<int>(m_tabs.size());

		tab.button->SetOnClicked([this, index]()
			{
				SetActiveTabIndex(index);
			});

		m_tabs.push_back(tab);

		if (m_activeTabIndex < 0)
		{
			m_activeTabIndex = 0;
		}

		RefreshChildren();

		// 如果 TabBar 已经有有效布局区域，就同步重新排一次
		if (m_geometry.size.x > 0.0f && m_geometry.size.y > 0.0f)
		{
			Arrange(m_geometry);
		}

		return index;
	}

	void SetActiveTabIndex(int index)
	{
		if (index < 0 || index >= static_cast<int>(m_tabs.size()))
			return;

		if (m_activeTabIndex == index)
			return;

		m_activeTabIndex = index;
		RefreshChildren();

		if (m_geometry.size.x > 0.0f && m_geometry.size.y > 0.0f)
		{
			Arrange(m_geometry);
		}

		if (m_onTabChanged)
		{
			m_onTabChanged(m_activeTabIndex);
		}
	}

	int GetActiveTabIndex() const
	{
		return m_activeTabIndex;
	}

	TSharedPtr<SWidget> GetActiveContent() const
	{
		if (m_activeTabIndex < 0 || m_activeTabIndex >= static_cast<int>(m_tabs.size()))
			return nullptr;

		return m_tabs[m_activeTabIndex].content;
	}

	void SetOnTabChanged(const std::function<void(int)>& callback)
	{
		m_onTabChanged = callback;
	}

	virtual FVector2f ComputeDesiredSize() const override
	{
		float totalTabWidth = 0.0f;
		float maxTabHeight = 0.0f;

		for (size_t i = 0; i < m_tabs.size(); ++i)
		{
			if (!m_tabs[i].button)
				continue;

			const FVector2f size = m_tabs[i].button->ComputeDesiredSize();
			totalTabWidth += size.x;

			if (i + 1 < m_tabs.size())
			{
				totalTabWidth += m_tabSpacing;
			}

			maxTabHeight = std::max(maxTabHeight, size.y);
		}

		FVector2f activeContentSize(0.0f, 0.0f);
		if (m_activeTabIndex >= 0 && m_activeTabIndex < static_cast<int>(m_tabs.size()))
		{
			if (m_tabs[m_activeTabIndex].content)
			{
				activeContentSize = m_tabs[m_activeTabIndex].content->ComputeDesiredSize();
			}
		}

		const float headerH = std::max(m_headerHeight, maxTabHeight);

		return FVector2f(
			std::max(totalTabWidth, activeContentSize.x + m_contentPadding.left + m_contentPadding.right),
			headerH + m_contentPadding.top + activeContentSize.y + m_contentPadding.bottom);
	}

	virtual void Arrange(const FGeometry& allottedGeometry) override
	{
		SWidget::Arrange(allottedGeometry);

		const float headerH = std::max(m_headerHeight, 1.0f);

		float currentX = allottedGeometry.position.x;

		for (auto& tab : m_tabs)
		{
			if (!tab.button)
				continue;

			const FVector2f desired = tab.button->ComputeDesiredSize();
			const float buttonW = desired.x;

			tab.button->Arrange(FGeometry(
				FVector2f(currentX, allottedGeometry.position.y),
				FVector2f(buttonW, headerH)));

			currentX += buttonW + m_tabSpacing;
		}

		if (m_activeTabIndex >= 0 && m_activeTabIndex < static_cast<int>(m_tabs.size()))
		{
			auto content = m_tabs[m_activeTabIndex].content;
			if (content)
			{
				const float contentX = allottedGeometry.position.x + m_contentPadding.left;
				const float contentY = allottedGeometry.position.y + headerH + m_contentPadding.top;
				const float contentW = std::max(
					0.0f,
					allottedGeometry.size.x - m_contentPadding.left - m_contentPadding.right);
				const float contentH = std::max(
					0.0f,
					allottedGeometry.size.y - headerH - m_contentPadding.top - m_contentPadding.bottom);

				content->Arrange(FGeometry(
					FVector2f(contentX, contentY),
					FVector2f(contentW, contentH)));
			}
		}
	}

	virtual void Tick(float deltaTime) override
	{
		for (auto& tab : m_tabs)
		{
			if (tab.button && tab.button->IsVisible())
			{
				tab.button->Tick(deltaTime);
			}
		}

		auto content = GetActiveContent();
		if (content && content->IsVisible())
		{
			content->Tick(deltaTime);
		}
	}

	virtual void Paint(FDrawList& drawList, int layer) override
	{
		const FRect outer = m_geometry.ToRect();
		const float headerH = std::max(m_headerHeight, 1.0f);

		// header background
		drawList.Add(FDrawElement::MakeBox(
			FRect(outer.x, outer.y, outer.w, headerH),
			m_headerBackgroundColor,
			layer));

		// content background
		drawList.Add(FDrawElement::MakeBox(
			FRect(outer.x, outer.y + headerH, outer.w, std::max(0.0f, outer.h - headerH)),
			m_contentBackgroundColor,
			layer));

		// outer border
		const float t = std::max(1.0f, m_borderThickness);
		drawList.Add(FDrawElement::MakeBox(FRect(outer.x, outer.y, outer.w, t), m_borderColor, layer + 1));
		drawList.Add(FDrawElement::MakeBox(FRect(outer.x, outer.y + outer.h - t, outer.w, t), m_borderColor, layer + 1));
		drawList.Add(FDrawElement::MakeBox(FRect(outer.x, outer.y, t, outer.h), m_borderColor, layer + 1));
		drawList.Add(FDrawElement::MakeBox(FRect(outer.x + outer.w - t, outer.y, t, outer.h), m_borderColor, layer + 1));

		// tab buttons
		for (auto& tab : m_tabs)
		{
			if (tab.button && tab.button->IsVisible())
			{
				tab.button->Paint(drawList, layer + 2);
			}
		}

		// active content
		auto content = GetActiveContent();
		if (content && content->IsVisible())
		{
			content->Paint(drawList, layer + 3);
		}
	}

private:
	void RefreshChildren()
	{
		m_children.clear();

		for (size_t i = 0; i < m_tabs.size(); ++i)
		{
			if (m_tabs[i].button)
			{
				m_tabs[i].button->SetSelected(static_cast<int>(i) == m_activeTabIndex);
				m_children.push_back(m_tabs[i].button);
			}
		}

		if (m_activeTabIndex >= 0 && m_activeTabIndex < static_cast<int>(m_tabs.size()))
		{
			if (m_tabs[m_activeTabIndex].content)
			{
				m_children.push_back(m_tabs[m_activeTabIndex].content);
			}
		}
	}

private:
	std::vector<STab> m_tabs;
	int m_activeTabIndex = -1;

	FColor m_headerBackgroundColor = FColor(0.10f, 0.10f, 0.12f, 1.0f);
	FColor m_contentBackgroundColor = FColor(0.08f, 0.08f, 0.10f, 0.95f);
	FColor m_borderColor = FColor(0.35f, 0.35f, 0.42f, 1.0f);

	float m_borderThickness = 1.0f;
	float m_tabSpacing = 4.0f;
	float m_headerHeight = 32.0f;

	FMargin m_contentPadding = FMargin(8.0f);

	FTabButtonStyle m_tabButtonStyle;

	std::function<void(int)> m_onTabChanged;
};

}