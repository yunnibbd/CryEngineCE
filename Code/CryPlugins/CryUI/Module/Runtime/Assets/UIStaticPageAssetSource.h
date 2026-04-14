#pragma once

#include "Runtime/Assets/IUIPageAssetSource.h"

#include <functional>
#include <string>
#include <unordered_map>
#include <utility>

namespace CryUI
{

class CUIStaticPageAssetSource : public IUIPageAssetSource
{
public:
	using FAssetFactory = std::function<FUIPageAsset()>;

	void RegisterFactory(const std::string& pageId, FAssetFactory factory)
	{
		m_factories[pageId] = std::move(factory);
	}

	bool HasPage(const std::string& pageId) const
	{
		return m_factories.find(pageId) != m_factories.end();
	}

	virtual bool LoadPageAsset(const std::string& pageId, FUIPageAsset& outAsset) const override
	{
		auto it = m_factories.find(pageId);
		if (it == m_factories.end() || !it->second)
		{
			return false;
		}

		outAsset = it->second();
		return true;
	}

private:
	std::unordered_map<std::string, FAssetFactory> m_factories;
};

}