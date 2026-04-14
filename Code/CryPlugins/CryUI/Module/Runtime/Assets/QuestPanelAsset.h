#pragma once

#include "Runtime/Assets/UIPageAsset.h"

namespace CryUI
{

inline FUIPageAsset CreateQuestPanelAsset()
{
	FUIPageAsset asset;
	asset.pageId = "QuestPanel";

	asset.root.id = "QuestPanelBorder";
	asset.root.type = EUIAssetWidgetType::Border;
	asset.root.styleName = "panel";
	asset.root.padding = FMargin(12.0f);

	FUIAssetNodeDesc verticalRoot;
	verticalRoot.id = "QuestPanelVBox";
	verticalRoot.type = EUIAssetWidgetType::VerticalBox;

	{
		FUIAssetNodeDesc titleNode;
		titleNode.id = "QuestTitleText";
		titleNode.type = EUIAssetWidgetType::TextBlock;
		titleNode.styleName = "text";
		titleNode.text = "Quest";
		titleNode.slot.type = EUIAssetSlotType::Box;
		titleNode.slot.box.margin = FMargin(0.0f, 0.0f, 0.0f, 8.0f);

		verticalRoot.children.push_back(titleNode);
	}

	{
		FUIAssetNodeDesc bodyNode;
		bodyNode.id = "QuestBodyText";
		bodyNode.type = EUIAssetWidgetType::TextBlock;
		bodyNode.styleName = "text";
		bodyNode.text = "Reach the old ruins\nand investigate the entrance.";
		bodyNode.slot.type = EUIAssetSlotType::Box;
		bodyNode.slot.box.margin = FMargin(0.0f);

		verticalRoot.children.push_back(bodyNode);
	}

	asset.root.children.push_back(verticalRoot);
	return asset;
}

}