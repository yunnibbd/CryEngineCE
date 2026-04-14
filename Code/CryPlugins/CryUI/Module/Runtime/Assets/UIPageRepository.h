#pragma once

#include "Runtime/Assets/IUIPageAssetSource.h"

#include <vector>

namespace CryUI
{

class CUIPageAssetRepository
{
public:
	void AddSource(const IUIPageAssetSource* source)
	{
		if (!source)
		{
			return;
		}

		m_sources.push_back(source);
	}

	bool LoadPageAsset(const std::string& pageId, FUIPageAsset& outAsset) const
	{
		// 后添加的 source 优先级更高
		for (auto it = m_sources.rbegin(); it != m_sources.rend(); ++it)
		{
			const IUIPageAssetSource* source = *it;
			if (!source)
			{
				continue;
			}

			if (source->LoadPageAsset(pageId, outAsset))
			{
				return true;
			}
		}

		return false;
	}

private:
	std::vector<const IUIPageAssetSource*> m_sources;
};

}