#pragma once

#include "../../Format/ComponentBlueprint.h"
#include "../../Format/PackageData.h"
#include "../../Interface/FairyGuiHandles.h"

#include <memory>
#include <string>
#include <unordered_map>

namespace Cry::FairyGUI
{
class CUIPackage
{
public:
	CUIPackage(std::string path, Format::FPackageData data);

	const std::string& Path() const { return m_path; }
	const std::string& Id() const { return m_data.header.id; }
	const std::string& Name() const { return m_data.header.name; }
	const Format::FPackageData& Data() const { return m_data; }
	const Format::FPackageItem* FindItemByName(const char* name) const;
	const Format::FPackageItem* FindItemById(const char* id) const;
	Format::TResult<const Format::FComponentBlueprint*> GetComponentBlueprint(const Format::FPackageItem& item);

private:
	std::string m_path;
	Format::FPackageData m_data;
	std::unordered_map<std::string, std::unique_ptr<Format::FComponentBlueprint>> m_blueprints;
};
}
