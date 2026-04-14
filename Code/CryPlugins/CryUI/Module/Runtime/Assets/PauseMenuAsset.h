#pragma once

#include "Runtime/Assets/UIPageAsset.h"

namespace CryUI
{

inline FUIPageAsset CreatePauseMenuAsset()
{
	FUIPageAsset asset;
	asset.pageId = "PauseMenu";
	asset.defaultAction = "resume";
	asset.cancelAction = "resume";

	asset.root.id = "PauseRoot";
	asset.root.type = EUIAssetWidgetType::VerticalBox;

	{
		FUIAssetNodeDesc buttonNode;
		buttonNode.id = "ResumeButton";
		buttonNode.type = EUIAssetWidgetType::Button;
		buttonNode.styleName = "button";
		buttonNode.actionName = "resume";
		buttonNode.slot.type = EUIAssetSlotType::Box;
		buttonNode.slot.box.margin = FMargin(0.0f, 0.0f, 0.0f, 12.0f);

		FUIAssetNodeDesc textNode;
		textNode.id = "ResumeText";
		textNode.type = EUIAssetWidgetType::TextBlock;
		textNode.styleName = "text";
		textNode.text = "Resume";

		buttonNode.children.push_back(textNode);
		asset.root.children.push_back(buttonNode);
	}

	{
		FUIAssetNodeDesc buttonNode;
		buttonNode.id = "SettingsButton";
		buttonNode.type = EUIAssetWidgetType::Button;
		buttonNode.styleName = "button";
		buttonNode.actionName = "settings";
		buttonNode.slot.type = EUIAssetSlotType::Box;
		buttonNode.slot.box.margin = FMargin(0.0f, 0.0f, 0.0f, 12.0f);

		FUIAssetNodeDesc textNode;
		textNode.id = "SettingsText";
		textNode.type = EUIAssetWidgetType::TextBlock;
		textNode.styleName = "text";
		textNode.text = "Settings";

		buttonNode.children.push_back(textNode);
		asset.root.children.push_back(buttonNode);
	}

	{
		FUIAssetNodeDesc buttonNode;
		buttonNode.id = "QuitButton";
		buttonNode.type = EUIAssetWidgetType::Button;
		buttonNode.styleName = "button";
		buttonNode.actionName = "quit";
		buttonNode.slot.type = EUIAssetSlotType::Box;
		buttonNode.slot.box.margin = FMargin(0.0f);

		FUIAssetNodeDesc textNode;
		textNode.id = "QuitText";
		textNode.type = EUIAssetWidgetType::TextBlock;
		textNode.styleName = "text";
		textNode.text = "Quit";

		buttonNode.children.push_back(textNode);
		asset.root.children.push_back(buttonNode);
	}

	return asset;
}

}