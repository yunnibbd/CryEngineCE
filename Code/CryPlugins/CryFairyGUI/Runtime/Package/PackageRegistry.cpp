#include "PackageRegistry.h"

namespace Cry::FairyGUI
{
SFairyGuiPackageHandle CPackageRegistry::Add(std::string path, Format::FPackageData package)
{
	const SFairyGuiPackageHandle existing = FindByPath(path);
	if (Resolve(existing) != nullptr)
	{
		return existing;
	}
	const std::string id = package.header.id;
	const std::string name = package.header.name;
	if (FindById(id) != nullptr || FindByName(name) != nullptr)
	{
		return {};
	}
	uint32_t index = 0;
	if (m_firstFree != UINT32_MAX)
	{
		index = m_firstFree;
		FSlot& slot = m_slots[index];
		m_firstFree = slot.nextFree;
		slot.nextFree = UINT32_MAX;
		slot.package = std::make_shared<CUIPackage>(path, std::move(package));
	}
	else
	{
		if (m_slots.size() >= static_cast<size_t>(UINT32_MAX))
		{
			return {};
		}
		index = static_cast<uint32_t>(m_slots.size());
		FSlot slot;
		slot.package = std::make_shared<CUIPackage>(path, std::move(package));
		m_slots.push_back(std::move(slot));
	}
	const SFairyGuiPackageHandle handle{ index, m_slots[index].generation };
	m_byPath[std::move(path)] = handle;
	m_byId[id] = handle;
	m_byName[name] = handle;
	return handle;
}

bool CPackageRegistry::Replace(SFairyGuiPackageHandle handle, Format::FPackageData package)
{
	CUIPackage* const pExisting = Resolve(handle);
	if (pExisting == nullptr || package.header.id != pExisting->Id()
		|| package.header.name != pExisting->Name())
	{
		return false;
	}
	// Live objects retain shared ownership of the previous immutable package.
	// Only future resolutions through the stable public handle see this copy.
	m_slots[handle.index].package = std::make_shared<CUIPackage>(
		pExisting->Path(), std::move(package));
	return true;
}

bool CPackageRegistry::Remove(SFairyGuiPackageHandle handle)
{
	CUIPackage* pPackage = Resolve(handle);
	if (pPackage == nullptr)
	{
		return false;
	}
	m_byPath.erase(pPackage->Path());
	m_byId.erase(pPackage->Id());
	m_byName.erase(pPackage->Name());
	FSlot& slot = m_slots[handle.index];
	slot.package.reset();
	++slot.generation;
	if (slot.generation == 0)
	{
		slot.generation = 1;
	}
	slot.nextFree = m_firstFree;
	m_firstFree = handle.index;
	return true;
}

CUIPackage* CPackageRegistry::Resolve(SFairyGuiPackageHandle handle)
{
	if (!handle.IsValid() || handle.index >= m_slots.size())
	{
		return nullptr;
	}
	FSlot& slot = m_slots[handle.index];
	return slot.generation == handle.generation ? slot.package.get() : nullptr;
}

const CUIPackage* CPackageRegistry::Resolve(SFairyGuiPackageHandle handle) const
{
	return const_cast<CPackageRegistry*>(this)->Resolve(handle);
}

std::shared_ptr<CUIPackage> CPackageRegistry::Acquire(SFairyGuiPackageHandle handle) const
{
	if (!handle.IsValid() || handle.index >= m_slots.size()) return {};
	const FSlot& slot = m_slots[handle.index];
	return slot.generation == handle.generation ? slot.package : std::shared_ptr<CUIPackage>{};
}

std::shared_ptr<CUIPackage> CPackageRegistry::Share(const CUIPackage* pPackage) const
{
	if (pPackage == nullptr) return {};
	for (const FSlot& slot : m_slots)
		if (slot.package.get() == pPackage) return slot.package;
	return {};
}

CUIPackage* CPackageRegistry::FindById(const std::string& id)
{
	const auto iterator = m_byId.find(id);
	return iterator != m_byId.end() ? Resolve(iterator->second) : nullptr;
}

CUIPackage* CPackageRegistry::FindByName(const std::string& name)
{
	const auto iterator = m_byName.find(name);
	return iterator != m_byName.end() ? Resolve(iterator->second) : nullptr;
}

SFairyGuiPackageHandle CPackageRegistry::FindByPath(const std::string& path) const
{
	const auto iterator = m_byPath.find(path);
	return iterator != m_byPath.end() ? iterator->second : SFairyGuiPackageHandle{};
}

void CPackageRegistry::Clear()
{
	m_byPath.clear();
	m_byId.clear();
	m_byName.clear();
	m_firstFree = UINT32_MAX;
	for (size_t index = m_slots.size(); index > 0; --index)
	{
		FSlot& slot = m_slots[index - 1];
		slot.package.reset();
		++slot.generation;
		if (slot.generation == 0)
		{
			slot.generation = 1;
		}
		slot.nextFree = m_firstFree;
		m_firstFree = static_cast<uint32_t>(index - 1);
	}
}
}
