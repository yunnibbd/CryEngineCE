#pragma once

#include "../../Interface/FairyGuiBusinessEvents.h"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace Cry::FairyGUI
{
enum class EBusinessEventDispatchResult : uint8_t
{
	Success,
	InvalidType,
	InvalidSchema,
	InvalidFields,
	DuplicateField,
	InvalidUtf8
};

class CBusinessEventBridge
{
public:
	SFairyGuiEventSubscriptionHandle Subscribe(SFairyGuiBusinessEventType type,
		SFairyGuiBusinessEventSchema schema, FairyGuiBusinessEventCallback callback,
		void* pUserData, int32_t priority = 0, bool once = false);
	bool Unsubscribe(SFairyGuiEventSubscriptionHandle handle);
	EBusinessEventDispatchResult Dispatch(const SFairyGuiBusinessEvent& event,
		uint32_t* pDeliveredCount = nullptr);
	void Reset();
	size_t ListenerCount() const { return m_liveCount; }

private:
	struct FListener
	{
		SFairyGuiBusinessEventType type;
		SFairyGuiBusinessEventSchema schema;
		FairyGuiBusinessEventCallback callback = nullptr;
		void* pUserData = nullptr;
		uint32_t generation = 1;
		uint32_t order = 0;
		int32_t priority = 0;
		bool once = false;
		bool active = false;
	};

	static EBusinessEventDispatchResult Validate(const SFairyGuiBusinessEvent& event);
	std::vector<FListener> m_listeners;
	uint32_t m_nextOrder = 1;
	size_t m_liveCount = 0;
};
}
