#pragma once

#include "../../Interface/FairyGuiHandles.h"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace Cry::FairyGUI
{
class CTransition;
class CUIContext;

class CTransitionManager
{
public:
	explicit CTransitionManager(CUIContext& context) : m_context(context) {}
	SFairyGuiTransitionHandle Start(CTransition& transition,
		SFairyGuiObjectHandle owner, uint32_t repeatCount, float delay = 0.0f);
	bool Stop(SFairyGuiTransitionHandle handle);
	bool IsActive(SFairyGuiTransitionHandle handle) const;
	void ApplyItem(SFairyGuiTransitionHandle handle, size_t itemIndex);
	void UpdateItem(SFairyGuiTransitionHandle handle, size_t itemIndex,
		float x, float y, float z, float w);
	void CycleCompleted(SFairyGuiTransitionHandle handle);
	void Clear();
	size_t ActiveCount() const;

private:
	struct FSlot
	{
		CTransition* pTransition = nullptr;
		SFairyGuiObjectHandle owner;
		uint32_t remainingCycles = 0;
		uint32_t generation = 1;
		bool active = false;
	};

	bool Resolve(SFairyGuiTransitionHandle handle, size_t& outIndex) const;
	void Invalidate(size_t index);
	static uint32_t NextGeneration(uint32_t generation);

	CUIContext& m_context;
	std::vector<FSlot> m_slots;
};
}
