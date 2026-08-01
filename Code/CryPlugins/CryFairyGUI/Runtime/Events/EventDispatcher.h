#pragma once

#include "../../Interface/FairyGuiEvents.h"

#include <cstdint>
#include <vector>

namespace Cry::FairyGUI
{
class CEventDispatcher
{
public:
	SFairyGuiListenerHandle AddListener(EFairyGuiEventId eventId, FairyGuiEventCallback callback,
		void* pUserData, bool capture = false, int32_t priority = 0, bool once = false);
	bool RemoveListener(SFairyGuiListenerHandle handle);
	void RemoveAllListeners();
	void DispatchLocal(SFairyGuiEvent& event, bool capture);
	size_t ListenerCount() const { return m_liveCount; }

private:
	struct FListener
	{
		EFairyGuiEventId eventId = EFairyGuiEventId::Changed;
		FairyGuiEventCallback callback = nullptr;
		void* pUserData = nullptr;
		uint32_t generation = 1;
		uint32_t order = 0;
		int32_t priority = 0;
		bool capture = false;
		bool once = false;
		bool active = false;
	};

	void CompactIfPossible();
	std::vector<FListener> m_listeners;
	uint32_t m_nextOrder = 1;
	uint32_t m_dispatchDepth = 0;
	size_t m_liveCount = 0;
};
}
