#pragma once

#include "../../Interface/FairyGuiHandles.h"

#include <cstdint>
#include <functional>
#include <vector>

namespace Cry::FairyGUI
{
struct SFairyGuiTimerTag;
using SFairyGuiTimerHandle = TGenerationHandle<SFairyGuiTimerTag>;

class CUIContext;

class CTimerScheduler
{
public:
	using FCallback = std::function<void(SFairyGuiTimerHandle)>;

	explicit CTimerScheduler(CUIContext& context) : m_context(context) {}
	SFairyGuiTimerHandle Add(float delay, float interval, uint32_t repeatCount,
		FCallback callback, SFairyGuiObjectHandle owner = {});
	bool Cancel(SFairyGuiTimerHandle handle);
	void CancelTarget(SFairyGuiObjectHandle owner);
	bool IsActive(SFairyGuiTimerHandle handle) const;
	void Update(float deltaTime);
	void Clear();
	size_t ActiveCount() const;

private:
	struct FSlot
	{
		FCallback callback;
		SFairyGuiObjectHandle owner;
		float remaining = 0.0f;
		float interval = 0.0f;
		uint32_t repeatCount = 1;
		uint32_t generation = 1;
		bool active = false;
	};
	bool Resolve(SFairyGuiTimerHandle handle, size_t& outIndex) const;
	void Invalidate(size_t index);
	static uint32_t NextGeneration(uint32_t generation);

	CUIContext& m_context;
	std::vector<FSlot> m_slots;
};
}
