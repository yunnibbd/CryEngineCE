#include "TransitionManager.h"

#include <limits>

#include "Transition.h"
#include "../Controls/GObject.h"
#include "../Foundation/UIContext.h"

namespace Cry::FairyGUI
{
uint32_t CTransitionManager::NextGeneration(uint32_t generation)
{
	++generation;
	return generation == 0 ? 1 : generation;
}

bool CTransitionManager::Resolve(SFairyGuiTransitionHandle handle, size_t& outIndex) const
{
	if (!handle.IsValid() || handle.index >= m_slots.size()) return false;
	const FSlot& slot = m_slots[handle.index];
	if (!slot.active || slot.generation != handle.generation
		|| m_context.Objects().Resolve(slot.owner) == nullptr) return false;
	outIndex = handle.index;
	return true;
}

SFairyGuiTransitionHandle CTransitionManager::Start(CTransition& transition,
	SFairyGuiObjectHandle owner, uint32_t repeatCount, float delay)
{
	if (m_context.Objects().Resolve(owner) == nullptr) return {};
	if (repeatCount == 0) repeatCount = 1;
	size_t index = 0;
	for (; index < m_slots.size() && m_slots[index].active; ++index) {}
	if (index == m_slots.size()) m_slots.emplace_back();
	FSlot& slot = m_slots[index];
	slot.pTransition = &transition;
	slot.owner = owner;
	slot.remainingCycles = repeatCount;
	slot.active = true;
	const SFairyGuiTransitionHandle handle{ static_cast<uint32_t>(index), slot.generation };
	transition.ScheduleCycle(handle, delay < 0.0f ? 0.0f : delay);
	return handle;
}

void CTransitionManager::Invalidate(size_t index)
{
	if (index >= m_slots.size()) return;
	FSlot& slot = m_slots[index];
	slot.pTransition = nullptr;
	slot.owner.Reset();
	slot.remainingCycles = 0;
	slot.active = false;
	slot.generation = NextGeneration(slot.generation);
}

bool CTransitionManager::Stop(SFairyGuiTransitionHandle handle)
{
	size_t index = 0;
	if (!Resolve(handle, index)) return false;
	CTransition* pTransition = m_slots[index].pTransition;
	if (pTransition != nullptr)
	{
		pTransition->CancelTweens(handle);
		pTransition->OnPlayEnded(handle);
	}
	Invalidate(index);
	return true;
}

bool CTransitionManager::IsActive(SFairyGuiTransitionHandle handle) const
{
	size_t index = 0;
	return Resolve(handle, index);
}

void CTransitionManager::ApplyItem(SFairyGuiTransitionHandle handle, size_t itemIndex)
{
	size_t index = 0;
	if (!Resolve(handle, index)) return;
	m_slots[index].pTransition->ApplyItem(handle, itemIndex);
}

void CTransitionManager::UpdateItem(SFairyGuiTransitionHandle handle, size_t itemIndex,
	float x, float y, float z, float w)
{
	size_t index = 0;
	if (!Resolve(handle, index)) return;
	m_slots[index].pTransition->ApplyCustomTween(handle, itemIndex, { x, y, z, w });
}

void CTransitionManager::CycleCompleted(SFairyGuiTransitionHandle handle)
{
	size_t index = 0;
	if (!Resolve(handle, index)) return;
	FSlot& slot = m_slots[index];
	if (slot.remainingCycles > 1)
	{
		if (slot.remainingCycles != std::numeric_limits<uint32_t>::max())
			--slot.remainingCycles;
		slot.pTransition->ScheduleCycle(handle);
		return;
	}
	CTransition* pTransition = slot.pTransition;
	const SFairyGuiObjectHandle owner = slot.owner;
	if (pTransition != nullptr) pTransition->OnPlayEnded(handle);
	Invalidate(index);
	// Retire the manager slot before invoking user code. A completion listener may
	// dispose the owner, unload its package, or start another transition reentrantly.
	if (CGObject* pOwner = m_context.Objects().ResolveAs<CGObject>(owner))
	{
		pOwner->DispatchEvent(EFairyGuiEventId::TransitionComplete);
	}
}

void CTransitionManager::Clear()
{
	for (size_t index = 0; index < m_slots.size(); ++index)
	{
		if (m_slots[index].active && m_slots[index].pTransition != nullptr)
		{
			const SFairyGuiTransitionHandle handle{
				static_cast<uint32_t>(index), m_slots[index].generation };
			m_slots[index].pTransition->CancelTweens(handle);
			m_slots[index].pTransition->OnPlayEnded(handle);
		}
		Invalidate(index);
	}
}

size_t CTransitionManager::ActiveCount() const
{
	size_t count = 0;
	for (const FSlot& slot : m_slots)
	{
		if (slot.active && m_context.Objects().Resolve(slot.owner) != nullptr)
		{
			++count;
		}
	}
	return count;
}
}
