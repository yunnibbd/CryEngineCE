#pragma once

#include "Runtime/Assets/UIPageAsset.h"
#include "Runtime/Assets/UIBuiltPage.h"

namespace CryUI
{

class CUIPageBuilder
{
public:
	FUIBuiltPage Build(const FUIPageAsset& asset);

private:
	TSharedPtr<SWidget> BuildNode(const FUIAssetNodeDesc& node, FUIBuiltPage& outPage);

	void ApplyCommonProps(const FUIAssetNodeDesc& node, const TSharedPtr<SWidget>& widget);
	void RegisterNode(const FUIAssetNodeDesc& node, const TSharedPtr<SWidget>& widget, FUIBuiltPage& outPage);

private:
	std::string m_defaultActionName;
	std::string m_cancelActionName;
};

}