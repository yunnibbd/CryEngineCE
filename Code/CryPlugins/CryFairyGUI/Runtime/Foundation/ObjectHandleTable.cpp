#include "ObjectHandleTable.h"

#include <limits>

namespace Cry::FairyGUI
{
SFairyGuiObjectHandle CObjectHandleTable::Insert(void* pObject)
{
	if (pObject == nullptr)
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
		slot.pObject = pObject;
	}
	else
	{
		if (m_slots.size() >= static_cast<size_t>(UINT32_MAX))
		{
			return {};
		}
		index = static_cast<uint32_t>(m_slots.size());
		m_slots.push_back({ pObject, 1, UINT32_MAX });
	}
	++m_liveCount;
	return { index, m_slots[index].generation };
}

void* CObjectHandleTable::Resolve(SFairyGuiObjectHandle handle) const
{
	if (!handle.IsValid() || handle.index >= m_slots.size())
	{
		return nullptr;
	}
	const FSlot& slot = m_slots[handle.index];
	return slot.generation == handle.generation ? slot.pObject : nullptr;
}

bool CObjectHandleTable::Remove(SFairyGuiObjectHandle handle)
{
	if (Resolve(handle) == nullptr)
	{
		return false;
	}
	FSlot& slot = m_slots[handle.index];
	slot.pObject = nullptr;
	++slot.generation;
	if (slot.generation == 0)
	{
		slot.generation = 1;
	}
	slot.nextFree = m_firstFree;
	m_firstFree = handle.index;
	--m_liveCount;
	return true;
}

void CObjectHandleTable::Clear()
{
	m_firstFree = UINT32_MAX;
	m_liveCount = 0;
	for (size_t i = m_slots.size(); i > 0; --i)
	{
		FSlot& slot = m_slots[i - 1];
		slot.pObject = nullptr;
		++slot.generation;
		if (slot.generation == 0)
		{
			slot.generation = 1;
		}
		slot.nextFree = m_firstFree;
		m_firstFree = static_cast<uint32_t>(i - 1);
	}
}
}
