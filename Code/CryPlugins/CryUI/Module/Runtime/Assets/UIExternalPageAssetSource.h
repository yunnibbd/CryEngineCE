#pragma once

#include "Runtime/Assets/IUIPageAssetSource.h"

#include <string>
#include <unordered_map>
#include <utility>

namespace CryUI
{

class CUIExternalPageAssetSource : public IUIPageAssetSource
{
public:
	void RegisterPageFile(const std::string& pageId, const std::string& filePath)
	{
		m_pageFiles[pageId] = filePath;
	}

	bool HasPageFile(const std::string& pageId) const
	{
		return m_pageFiles.find(pageId) != m_pageFiles.end();
	}

	virtual bool LoadPageAsset(const std::string& pageId, FUIPageAsset& outAsset) const override;

private:
	bool LoadPageAssetFromFile(const std::string& filePath, FUIPageAsset& outAsset) const;
	bool ReadAllTextFile(const std::string& filePath, std::string& outText) const;

private:
	std::unordered_map<std::string, std::string> m_pageFiles;
};

}