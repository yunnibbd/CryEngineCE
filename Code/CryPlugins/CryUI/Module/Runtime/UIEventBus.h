#pragma once

#include "Runtime/UIActionMap.h"

#include <functional>
#include <string>
#include <vector>
#include <cstdint>
#include <algorithm>

namespace CryUI
{

enum class EUIEventType
{
	HealthChanged,
	ManaChanged,
	QuestChanged,
	HintChanged,
	TogglePause,
	SetPauseVisible,
	UIAction
};

struct SUIEvent
{
	EUIEventType type = EUIEventType::HealthChanged;

	float value0 = 0.0f;
	float value1 = 0.0f;
	bool boolValue = false;

	std::string text;

	EUIAction action = EUIAction::None;
};

class CCryUIEventBus
{
public:
	using ListenerId = std::uint32_t;
	using FListener = std::function<void(const SUIEvent&)>;

	ListenerId AddListener(FListener listener)
	{
		const ListenerId id = ++m_nextListenerId;

		SListenerEntry entry;
		entry.id = id;
		entry.fn = std::move(listener);
		entry.enabled = true;

		m_listeners.push_back(std::move(entry));
		return id;
	}

	void RemoveListener(ListenerId id)
	{
		m_listeners.erase(
			std::remove_if(
				m_listeners.begin(),
				m_listeners.end(),
				[id](const SListenerEntry& e)
				{
					return e.id == id;
				}),
			m_listeners.end());
	}

	void SetListenerEnabled(ListenerId id, bool enabled)
	{
		for (auto& entry : m_listeners)
		{
			if (entry.id == id)
			{
				entry.enabled = enabled;
				return;
			}
		}
	}

	void Broadcast(const SUIEvent& event)
	{
		const auto listeners = m_listeners;

		for (const auto& entry : listeners)
		{
			if (!entry.enabled)
				continue;

			if (entry.fn)
			{
				entry.fn(event);
			}
		}
	}

	void EmitHealthChanged(float current, float max)
	{
		SUIEvent e;
		e.type = EUIEventType::HealthChanged;
		e.value0 = current;
		e.value1 = max;
		Broadcast(e);
	}

	void EmitManaChanged(float current, float max)
	{
		SUIEvent e;
		e.type = EUIEventType::ManaChanged;
		e.value0 = current;
		e.value1 = max;
		Broadcast(e);
	}

	void EmitQuestChanged(const std::string& text)
	{
		SUIEvent e;
		e.type = EUIEventType::QuestChanged;
		e.text = text;
		Broadcast(e);
	}

	void EmitHintChanged(const std::string& text)
	{
		SUIEvent e;
		e.type = EUIEventType::HintChanged;
		e.text = text;
		Broadcast(e);
	}

	void EmitTogglePause()
	{
		SUIEvent e;
		e.type = EUIEventType::TogglePause;
		Broadcast(e);
	}

	void EmitSetPauseVisible(bool visible)
	{
		SUIEvent e;
		e.type = EUIEventType::SetPauseVisible;
		e.boolValue = visible;
		Broadcast(e);
	}

	void EmitUIAction(EUIAction action)
	{
		SUIEvent e;
		e.type = EUIEventType::UIAction;
		e.action = action;
		Broadcast(e);
	}

private:
	struct SListenerEntry
	{
		ListenerId id = 0;
		FListener fn;
		bool enabled = true;
	};

private:
	std::vector<SListenerEntry> m_listeners;
	ListenerId m_nextListenerId = 0;
};

}