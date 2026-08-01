#include "EventDispatcher.h"

#include <algorithm>

namespace Cry::FairyGUI
{
SFairyGuiListenerHandle CEventDispatcher::AddListener(EFairyGuiEventId eventId,
	FairyGuiEventCallback callback, void* pUserData, bool capture, int32_t priority, bool once)
{
	if (callback == nullptr)
	{
		return {};
	}
	for (uint32_t index = 0; index < m_listeners.size(); ++index)
	{
		FListener& listener = m_listeners[index];
		if (!listener.active)
		{
			listener.eventId = eventId;
			listener.callback = callback;
			listener.pUserData = pUserData;
			listener.order = m_nextOrder++;
			listener.priority = priority;
			listener.capture = capture;
			listener.once = once;
			listener.active = true;
			++m_liveCount;
			return { index, listener.generation };
		}
	}
	FListener listener;
	listener.eventId = eventId;
	listener.callback = callback;
	listener.pUserData = pUserData;
	listener.order = m_nextOrder++;
	listener.priority = priority;
	listener.capture = capture;
	listener.once = once;
	listener.active = true;
	m_listeners.push_back(listener);
	++m_liveCount;
	return { static_cast<uint32_t>(m_listeners.size() - 1), listener.generation };
}

bool CEventDispatcher::RemoveListener(SFairyGuiListenerHandle handle)
{
	if (!handle.IsValid() || handle.index >= m_listeners.size())
	{
		return false;
	}
	FListener& listener = m_listeners[handle.index];
	if (!listener.active || listener.generation != handle.generation)
	{
		return false;
	}
	listener.active = false;
	listener.callback = nullptr;
	listener.pUserData = nullptr;
	++listener.generation;
	if (listener.generation == 0)
	{
		listener.generation = 1;
	}
	--m_liveCount;
	CompactIfPossible();
	return true;
}

void CEventDispatcher::RemoveAllListeners()
{
	for (FListener& listener : m_listeners)
	{
		if (listener.active)
		{
			listener.active = false;
			listener.callback = nullptr;
			listener.pUserData = nullptr;
			++listener.generation;
			if (listener.generation == 0)
			{
				listener.generation = 1;
			}
		}
	}
	m_liveCount = 0;
	CompactIfPossible();
}

void CEventDispatcher::DispatchLocal(SFairyGuiEvent& event, bool capture)
{
	std::vector<SFairyGuiListenerHandle> snapshot;
	snapshot.reserve(m_liveCount);
	for (uint32_t index = 0; index < m_listeners.size(); ++index)
	{
		const FListener& listener = m_listeners[index];
		if (listener.active && listener.eventId == event.id && listener.capture == capture)
		{
			snapshot.push_back({ index, listener.generation });
		}
	}
	std::stable_sort(snapshot.begin(), snapshot.end(), [this](const SFairyGuiListenerHandle& lhs, const SFairyGuiListenerHandle& rhs)
	{
		const FListener& left = m_listeners[lhs.index];
		const FListener& right = m_listeners[rhs.index];
		return left.priority != right.priority ? left.priority > right.priority : left.order < right.order;
	});

	++m_dispatchDepth;
	for (const SFairyGuiListenerHandle& handle : snapshot)
	{
		FListener& listener = m_listeners[handle.index];
		if (!listener.active || listener.generation != handle.generation
			|| listener.eventId != event.id || listener.capture != capture)
		{
			continue;
		}
		const FairyGuiEventCallback callback = listener.callback;
		void* const pUserData = listener.pUserData;
		if (listener.once)
		{
			RemoveListener(handle);
		}
		callback(event, pUserData);
		if (event.immediatePropagationStopped)
		{
			break;
		}
	}
	--m_dispatchDepth;
	CompactIfPossible();
}

void CEventDispatcher::CompactIfPossible()
{
	// Slot indices are public handles, so inactive slots remain reusable instead of moving.
}
}
