#pragma once

#include "Runtime/Assets/IUIPageAssetSource.h"

#include <string>
#include <unordered_map>
#include <utility>

namespace CryUI
{

struct FUIExternalPageDesc
{
	std::string pageId;
	std::string filePath;
	std::string presenterId;
	std::string pageType;
};

class CUIExternalPageAssetSource : public IUIPageAssetSource
{
public:
	void RegisterPageFile(
		const std::string& pageId,
		const std::string& filePath,
		const std::string& presenterId = std::string(),
		const std::string& pageType = std::string())
	{
		FUIExternalPageDesc& desc = m_pages[pageId];
		desc.pageId = pageId;
		desc.filePath = filePath;
		desc.presenterId = presenterId;
		desc.pageType = pageType;
	}

	bool HasPageFile(const std::string& pageId) const
	{
		return m_pages.find(pageId) != m_pages.end();
	}

	bool GetPageDesc(const std::string& pageId, FUIExternalPageDesc& outDesc) const
	{
		auto it = m_pages.find(pageId);
		if (it == m_pages.end())
		{
			return false;
		}

		outDesc = it->second;
		return true;
	}

	bool LoadManifest(const std::string& manifestPath, const std::string& assetRoot);

	virtual bool LoadPageAsset(const std::string& pageId, FUIPageAsset& outAsset) const override;

private:
	bool LoadPageAssetFromFile(const std::string& filePath, FUIPageAsset& outAsset) const;
	bool ReadAllTextFile(const std::string& filePath, std::string& outText) const;

private:
	std::unordered_map<std::string, FUIExternalPageDesc> m_pages;
};

}