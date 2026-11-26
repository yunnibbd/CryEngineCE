#pragma once

#include "UIPackage.h"

#include <cstdint>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace Cry::FairyGUI
{
class CPackageRegistry
{
public:
	SFairyGuiPackageHandle Add(std::string path, Format::FPackageData package);
	bool Replace(SFairyGuiPackageHandle handle, Format::FPackageData package);
	bool Remove(SFairyGuiPackageHandle handle);
	CUIPackage* Resolve(SFairyGuiPackageHandle handle);
	const CUIPackage* Resolve(SFairyGuiPackageHandle handle) const;
	std::shared_ptr<CUIPackage> Acquire(SFairyGuiPackageHandle handle) const;
	std::shared_ptr<CUIPackage> Share(const CUIPackage* pPackage) const;
	CUIPackage* FindById(const std::string& id);
	CUIPackage* FindByName(const std::string& name);
	SFairyGuiPackageHandle FindByPath(const std::string& path) const;
	void Clear();
	size_t EntryCount() const { return m_byPath.size(); }

private:
	struct FSlot
	{
		std::shared_ptr<CUIPackage> package;
		uint32_t generation = 1;
		uint32_t nextFree = UINT32_MAX;
	};
	std::vector<FSlot> m_slots;
	std::unordered_map<std::string, SFairyGuiPackageHandle> m_byPath;
	std::unordered_map<std::string, SFairyGuiPackageHandle> m_byId;
	std::unordered_map<std::string, SFairyGuiPackageHandle> m_byName;
	uint32_t m_firstFree = UINT32_MAX;
};
}
