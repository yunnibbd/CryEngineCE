#pragma once

#include "Runtime/Assets/UIPageAsset.h"
#include <string>

namespace CryUI
{

class IUIPageAssetSource
{
public:
	virtual ~IUIPageAssetSource() = default;

	virtual bool LoadPageAsset(const std::string& pageId, FUIPageAsset& outAsset) const = 0;
};

}