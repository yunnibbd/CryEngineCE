#include "TimerScheduler.h"

#include "../Foundation/UIContext.h"

#include <algorithm>

namespace Cry::FairyGUI
{
uint32_t CTimerScheduler::NextGeneration(uint32_t generation)
{
	++generation;
	return generation == 0 ? 1 : generation;
}

bool CTimerScheduler::Resolve(SFairyGuiTimerHandle handle, size_t& outIndex) const
{
	if (!handle.IsValid() || handle.index >= m_slots.size()) return false;
	const FSlot& slot = m_slots[handle.index];
	if (!slot.active || slot.generation != handle.generation) return false;
	if (slot.owner.IsValid() && m_context.Objects().Resolve(slot.owner) == nullptr) return false;
	outIndex = handle.index;
	return true;
}

SFairyGuiTimerHandle CTimerScheduler::Add(float delay, float interval, uint32_t repeatCount,
	FCallback callback, SFairyGuiObjectHandle owner)
{
	if (!callback || (owner.IsValid() && m_context.Objects().Resolve(owner) == nullptr)) return {};
	size_t index = 0;
	for (; index < m_slots.size() && m_slots[index].active; ++index) {}
	if (index == m_slots.size()) m_slots.emplace_back();
	FSlot& slot = m_slots[index];
	slot.callback = std::move(callback);
	slot.owner = owner;
	slot.remaining = std::max(0.0f, delay);
	slot.interval = std::max(0.0f, interval);
	slot.repeatCount = repeatCount;
	slot.active = true;
	return { static_cast<uint32_t>(index), slot.generation };
}

void CTimerScheduler::Invalidate(size_t index)
{
	if (index >= m_slots.size()) return;
	FSlot& slot = m_slots[index];
	slot.callback = {};
	slot.owner.Reset();
	slot.remaining = 0.0f;
	slot.interval = 0.0f;
	slot.repeatCount = 0;
	slot.active = false;
	slot.generation = NextGeneration(slot.generation);
}

bool CTimerScheduler::Cancel(SFairyGuiTimerHandle handle)
{
	size_t index = 0;
	if (!Resolve(handle, index)) return false;
	Invalidate(index);
	return true;
}

void CTimerScheduler::CancelTarget(SFairyGuiObjectHandle owner)
{
	if (!owner.IsValid()) return;
	for (size_t index = 0; index < m_slots.size(); ++index)
		if (m_slots[index].active && m_slots[index].owner == owner) Invalidate(index);
}

bool CTimerScheduler::IsActive(SFairyGuiTimerHandle handle) const
{
	size_t index = 0;
	return Resolve(handle, index);
}

void CTimerScheduler::Update(float deltaTime)
{
	const size_t count = m_slots.size();
	for (size_t index = 0; index < count; ++index)
	{
		FSlot& slot = m_slots[index];
		if (!slot.active) continue;
		const SFairyGuiTimerHandle handle{ static_cast<uint32_t>(index), slot.generation };
		if (slot.owner.IsValid() && m_context.Objects().Resolve(slot.owner) == nullptr)
		{
			Invalidate(index);
			continue;
		}
		slot.remaining -= std::max(0.0f, deltaTime);
		while (slot.active && slot.remaining <= 0.0f)
		{
			FCallback callback = slot.callback;
			callback(handle);
			size_t resolved = 0;
			if (!Resolve(handle, resolved)) break;
			if (slot.repeatCount == 1)
			{
				Invalidate(index);
				break;
			}
			if (slot.repeatCount > 1) --slot.repeatCount;
			if (slot.interval <= 0.0f)
			{
				slot.remaining = 0.0f;
				break;
			}
			slot.remaining += slot.interval;
		}
	}
}

void CTimerScheduler::Clear()
{
	for (size_t index = 0; index < m_slots.size(); ++index) Invalidate(index);
}

size_t CTimerScheduler::ActiveCount() const
{
	return static_cast<size_t>(std::count_if(m_slots.begin(), m_slots.end(),
		[](const FSlot& slot) { return slot.active; }));
}
}
