#pragma once

#include "../../Interface/FairyGuiHandles.h"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace Cry::FairyGUI
{
class CObjectHandleTable
{
public:
	SFairyGuiObjectHandle Insert(void* pObject);
	void* Resolve(SFairyGuiObjectHandle handle) const;
	bool Remove(SFairyGuiObjectHandle handle);
	void Clear();
	size_t LiveCount() const { return m_liveCount; }

	template<typename FVisitor>
	void ForEachLive(FVisitor&& visitor) const
	{
		for (const FSlot& slot : m_slots)
		{
			if (slot.pObject != nullptr)
			{
				visitor(slot.pObject);
			}
		}
	}

	template<typename TObject>
	TObject* ResolveAs(SFairyGuiObjectHandle handle) const
	{
		return static_cast<TObject*>(Resolve(handle));
	}

private:
	struct FSlot
	{
		void* pObject = nullptr;
		uint32_t generation = 1;
		uint32_t nextFree = UINT32_MAX;
	};

	std::vector<FSlot> m_slots;
	uint32_t m_firstFree = UINT32_MAX;
	size_t m_liveCount = 0;
};
}
