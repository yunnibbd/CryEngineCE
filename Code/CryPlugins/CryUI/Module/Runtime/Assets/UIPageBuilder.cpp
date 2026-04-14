#include "StdAfx.h"
#include "UIPageBuilder.h"

#include "Widgets/SCanvas.h"
#include "Widgets/SVerticalBox.h"
#include "Widgets/SHorizontalBox.h"
#include "Widgets/SBorder.h"
#include "Widgets/SButton.h"
#include "Widgets/STextBlock.h"
#include "Widgets/SProgressBar.h"
#include "Core/UIStyle.h"

namespace CryUI
{

FUIBuiltPage CUIPageBuilder::Build(const FUIPageAsset& asset)
{
	FUIBuiltPage page;

	m_defaultActionName = asset.defaultAction;
	m_cancelActionName = asset.cancelAction;

	page.rootWidget = BuildNode(asset.root, page);

	if (!m_defaultActionName.empty())
	{
		auto it = page.buttonsByAction.find(m_defaultActionName);
		if (it != page.buttonsByAction.end())
		{
			page.defaultButton = it->second;
		}
	}

	if (!m_cancelActionName.empty())
	{
		auto it = page.buttonsByAction.find(m_cancelActionName);
		if (it != page.buttonsByAction.end())
		{
			page.cancelButton = it->second;
		}
	}

	return page;
}

TSharedPtr<SWidget> CUIPageBuilder::BuildNode(const FUIAssetNodeDesc& node, FUIBuiltPage& outPage)
{
	TSharedPtr<SWidget> widget;

	switch (node.type)
	{
	case EUIAssetWidgetType::Canvas:
	{
		auto canvas = MakeShared<SCanvas>();

		for (const auto& childNode : node.children)
		{
			auto childWidget = BuildNode(childNode, outPage);
			if (!childWidget)
				continue;

			canvas->AddChildAt(
				childWidget,
				childNode.slot.canvas.position,
				childNode.slot.canvas.size,
				childNode.slot.canvas.anchor,
				childNode.slot.canvas.alignment,
				childNode.slot.canvas.zOrder);
		}

		widget = canvas;
		break;
	}

	case EUIAssetWidgetType::VerticalBox:
	{
		auto box = MakeShared<SVerticalBox>();

		for (const auto& childNode : node.children)
		{
			auto childWidget = BuildNode(childNode, outPage);
			if (!childWidget)
				continue;

			box->AddSlot(childWidget, childNode.slot.box.margin);
		}

		widget = box;
		break;
	}

	case EUIAssetWidgetType::HorizontalBox:
	{
		auto box = MakeShared<SHorizontalBox>();

		for (const auto& childNode : node.children)
		{
			auto childWidget = BuildNode(childNode, outPage);
			if (!childWidget)
				continue;

			const auto rule = (childNode.slot.box.sizeRule == EUIAssetSizeRule::Fill)
				? EHorizontalBoxSizeRule::Fill
				: EHorizontalBoxSizeRule::Auto;

			box->AddSlot(childWidget, childNode.slot.box.margin, rule);
		}

		widget = box;
		break;
	}

	case EUIAssetWidgetType::Border:
	{
		auto border = MakeShared<SBorder>();

		if (!node.styleName.empty())
		{
			const FUITheme& theme = FUIStyleRegistry::Get().GetTheme();
			if (node.styleName == "panel")
			{
				border->ApplyStyle(theme.panelBorder);
			}
		}

		border->SetPadding(node.padding);

		if (!node.children.empty())
		{
			border->SetChild(BuildNode(node.children[0], outPage));
		}

		widget = border;
		break;
	}

	case EUIAssetWidgetType::Button:
	{
		auto button = MakeShared<SButton>();

		if (!node.styleName.empty())
		{
			const FUITheme& theme = FUIStyleRegistry::Get().GetTheme();
			if (node.styleName == "button")
			{
				button->ApplyStyle(theme.button);
			}
		}

		if (!node.children.empty())
		{
			button->SetChild(BuildNode(node.children[0], outPage));
		}

		widget = button;
		break;
	}

	case EUIAssetWidgetType::TextBlock:
	{
		auto text = MakeShared<STextBlock>();
		text->SetText(node.text);

		if (!node.styleName.empty())
		{
			const FUITheme& theme = FUIStyleRegistry::Get().GetTheme();
			if (node.styleName == "text")
			{
				text->ApplyStyle(theme.text);
			}
		}

		widget = text;
		break;
	}

	case EUIAssetWidgetType::ProgressBar:
	{
		auto bar = MakeShared<SProgressBar>();
		bar->SetPercent(node.percent);

		if (node.desiredSize.x > 0.0f || node.desiredSize.y > 0.0f)
		{
			bar->SetDesiredSize(node.desiredSize);
		}

		widget = bar;
		break;
	}

	default:
		break;
	}

	if (widget)
	{
		ApplyCommonProps(node, widget);
		RegisterNode(node, widget, outPage);
	}

	return widget;
}

void CUIPageBuilder::ApplyCommonProps(const FUIAssetNodeDesc& node, const TSharedPtr<SWidget>& widget)
{
	if (!widget)
		return;

	widget->SetVisible(node.visible);
}

void CUIPageBuilder::RegisterNode(const FUIAssetNodeDesc& node, const TSharedPtr<SWidget>& widget, FUIBuiltPage& outPage)
{
	if (!widget)
		return;

	if (!node.id.empty())
	{
		outPage.widgetsById[node.id] = widget;
	}

	if (node.type == EUIAssetWidgetType::Button)
	{
		auto button = std::static_pointer_cast<SButton>(widget);

		outPage.orderedButtons.push_back(std::make_pair(node.actionName, button));

		if (!node.actionName.empty())
		{
			outPage.buttonsByAction[node.actionName] = button;
		}
	}
}

}