#include "UIPackage.h"

#include "../../Format/ComponentBlueprintParser.h"

namespace Cry::FairyGUI
{
CUIPackage::CUIPackage(std::string path, Format::FPackageData data)
	: m_path(std::move(path))
	, m_data(std::move(data))
{
}

const Format::FPackageItem* CUIPackage::FindItemByName(const char* name) const
{
	if (name == nullptr)
	{
		return nullptr;
	}
	const auto iterator = m_data.itemByName.find(name);
	return iterator != m_data.itemByName.end() ? &m_data.items[iterator->second] : nullptr;
}

const Format::FPackageItem* CUIPackage::FindItemById(const char* id) const
{
	return id != nullptr ? m_data.FindItemById(id) : nullptr;
}

Format::TResult<const Format::FComponentBlueprint*> CUIPackage::GetComponentBlueprint(const Format::FPackageItem& item)
{
	const auto existing = m_blueprints.find(item.id);
	if (existing != m_blueprints.end())
	{
		return Format::TResult<const Format::FComponentBlueprint*>::Success(existing->second.get());
	}
	auto parsed = Format::CComponentBlueprintParser::Parse(m_data, item);
	if (!parsed)
	{
		return Format::TResult<const Format::FComponentBlueprint*>::Failure(parsed.Error());
	}
	auto blueprint = std::make_unique<Format::FComponentBlueprint>(parsed.TakeValue());
	const Format::FComponentBlueprint* pResult = blueprint.get();
	m_blueprints[item.id] = std::move(blueprint);
	return Format::TResult<const Format::FComponentBlueprint*>::Success(pResult);
}
}
