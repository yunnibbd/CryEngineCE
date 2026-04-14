#pragma once

#include "Core/UITypes.h"
#include <string>
#include <vector>

namespace CryUI
{

enum class EUIAssetWidgetType
{
	Unknown,
	Canvas,
	VerticalBox,
	HorizontalBox,
	Border,
	Button,
	TextBlock,
	ProgressBar,
	Image
};

enum class EUIAssetSizeRule
{
	Auto,
	Fill
};

struct FUIAssetCanvasSlot
{
	FVector2f position = FVector2f(0.0f, 0.0f);
	FVector2f size = FVector2f(100.0f, 40.0f);
	FVector2f anchor = FVector2f(0.0f, 0.0f);
	FVector2f alignment = FVector2f(0.0f, 0.0f);
	int zOrder = 0;
};

struct FUIAssetBoxSlot
{
	FMargin margin = FMargin(0.0f);
	EUIAssetSizeRule sizeRule = EUIAssetSizeRule::Auto;
	float fillWeight = 1.0f;
};

enum class EUIAssetSlotType
{
	None,
	Canvas,
	Box
};

struct FUIAssetSlotDesc
{
	EUIAssetSlotType type = EUIAssetSlotType::None;
	FUIAssetCanvasSlot canvas;
	FUIAssetBoxSlot box;
};

struct FUIAssetNodeDesc
{
	std::string id;
	EUIAssetWidgetType type = EUIAssetWidgetType::Unknown;
	bool visible = true;

	FVector2f desiredSize = FVector2f(0.0f, 0.0f);
	FMargin padding = FMargin(0.0f);
	FUIAssetSlotDesc slot;

	std::string styleName;
	std::string text;
	float percent = 0.0f;
	std::string actionName;

	std::vector<FUIAssetNodeDesc> children;
};

struct FUIPageAsset
{
	std::string pageId;
	std::string defaultAction;
	std::string cancelAction;

	// Dialog / Popup 等宿主可用的页面级元数据
	std::string dialogTitle;
	FVector2f dialogSize = FVector2f(340.0f, 240.0f);

	FUIAssetNodeDesc root;
};

}