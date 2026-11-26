#include "BusinessEventBridge.h"

#include "../Text/Utf8.h"

#include <algorithm>
#include <string_view>

namespace Cry::FairyGUI
{
SFairyGuiEventSubscriptionHandle CBusinessEventBridge::Subscribe(
	SFairyGuiBusinessEventType type, SFairyGuiBusinessEventSchema schema,
	FairyGuiBusinessEventCallback callback, void* pUserData, int32_t priority, bool once)
{
	if (!type.IsValid() || !schema.IsValid() || callback == nullptr)
	{
		return {};
	}
	for (uint32_t index = 0; index < m_listeners.size(); ++index)
	{
		FListener& listener = m_listeners[index];
		if (!listener.active)
		{
			listener.type = type;
			listener.schema = schema;
			listener.callback = callback;
			listener.pUserData = pUserData;
			listener.order = m_nextOrder++;
			listener.priority = priority;
			listener.once = once;
			listener.active = true;
			++m_liveCount;
			return { index, listener.generation };
		}
	}
	FListener listener;
	listener.type = type;
	listener.schema = schema;
	listener.callback = callback;
	listener.pUserData = pUserData;
	listener.order = m_nextOrder++;
	listener.priority = priority;
	listener.once = once;
	listener.active = true;
	m_listeners.push_back(listener);
	++m_liveCount;
	return { static_cast<uint32_t>(m_listeners.size() - 1), listener.generation };
}

bool CBusinessEventBridge::Unsubscribe(SFairyGuiEventSubscriptionHandle handle)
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
	return true;
}

EBusinessEventDispatchResult CBusinessEventBridge::Dispatch(const SFairyGuiBusinessEvent& event,
	uint32_t* pDeliveredCount)
{
	if (pDeliveredCount != nullptr)
	{
		*pDeliveredCount = 0;
	}
	const EBusinessEventDispatchResult validation = Validate(event);
	if (validation != EBusinessEventDispatchResult::Success)
	{
		return validation;
	}

	std::vector<SFairyGuiEventSubscriptionHandle> snapshot;
	snapshot.reserve(m_liveCount);
	for (uint32_t index = 0; index < m_listeners.size(); ++index)
	{
		const FListener& listener = m_listeners[index];
		if (listener.active && listener.type == event.type && listener.schema == event.schema)
		{
			snapshot.push_back({ index, listener.generation });
		}
	}
	std::stable_sort(snapshot.begin(), snapshot.end(), [this](
		const SFairyGuiEventSubscriptionHandle& lhs,
		const SFairyGuiEventSubscriptionHandle& rhs)
	{
		const FListener& left = m_listeners[lhs.index];
		const FListener& right = m_listeners[rhs.index];
		return left.priority != right.priority ? left.priority > right.priority
			: left.order < right.order;
	});

	uint32_t delivered = 0;
	for (const SFairyGuiEventSubscriptionHandle& handle : snapshot)
	{
		FListener& listener = m_listeners[handle.index];
		if (!listener.active || listener.generation != handle.generation
			|| listener.type != event.type || listener.schema != event.schema)
		{
			continue;
		}
		const FairyGuiBusinessEventCallback callback = listener.callback;
		void* const pUserData = listener.pUserData;
		if (listener.once)
		{
			Unsubscribe(handle);
		}
		callback(event, pUserData);
		++delivered;
	}
	if (pDeliveredCount != nullptr)
	{
		*pDeliveredCount = delivered;
	}
	return EBusinessEventDispatchResult::Success;
}

void CBusinessEventBridge::Reset()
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
}

EBusinessEventDispatchResult CBusinessEventBridge::Validate(const SFairyGuiBusinessEvent& event)
{
	if (!event.type.IsValid())
	{
		return EBusinessEventDispatchResult::InvalidType;
	}
	if (!event.schema.IsValid())
	{
		return EBusinessEventDispatchResult::InvalidSchema;
	}
	if (event.fieldCount != 0 && event.pFields == nullptr)
	{
		return EBusinessEventDispatchResult::InvalidFields;
	}
	for (uint32_t index = 0; index < event.fieldCount; ++index)
	{
		const SFairyGuiBusinessEventField& field = event.pFields[index];
		if (field.id == 0 || field.value.type > EFairyGuiBusinessValueType::ColorRgba)
		{
			return EBusinessEventDispatchResult::InvalidFields;
		}
		for (uint32_t previous = 0; previous < index; ++previous)
		{
			if (event.pFields[previous].id == field.id)
			{
				return EBusinessEventDispatchResult::DuplicateField;
			}
		}
		if (field.value.type == EFairyGuiBusinessValueType::Utf8)
		{
			if (field.value.pUtf8Value == nullptr && field.value.utf8Length != 0)
			{
				return EBusinessEventDispatchResult::InvalidFields;
			}
			const std::string_view text(field.value.pUtf8Value != nullptr
				? field.value.pUtf8Value : "", field.value.utf8Length);
			if (!CUtf8::IsValid(text))
			{
				return EBusinessEventDispatchResult::InvalidUtf8;
			}
		}
	}
	return EBusinessEventDispatchResult::Success;
}
}
