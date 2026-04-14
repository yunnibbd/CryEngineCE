#pragma once

#include "Core/UIEvents.h"
#include <vector>

namespace CryUI
{

enum class EUIAction
{
	None,
	TogglePause,
	NavigateUp,
	NavigateDown,
	NavigateLeft,
	NavigateRight,
	Confirm,
	Back
};

class CCryUIActionMap
{
public:
	CCryUIActionMap()
	{
		BuildDefaultBindings();
	}

	void ResetToDefault()
	{
		m_bindings.clear();
		BuildDefaultBindings();
	}

	void Bind(EKeyCode key, EUIAction action)
	{
		SBinding binding;
		binding.key = key;
		binding.action = action;
		m_bindings.push_back(binding);
	}

	bool TryMapKeyDown(EKeyCode key, EUIAction& outAction) const
	{
		for (const auto& binding : m_bindings)
		{
			if (binding.key == key)
			{
				outAction = binding.action;
				return true;
			}
		}

		outAction = EUIAction::None;
		return false;
	}

private:
	struct SBinding
	{
		EKeyCode key = EKeyCode::Unknown;
		EUIAction action = EUIAction::None;
	};

	void BuildDefaultBindings()
	{
		Bind(EKeyCode::Escape, EUIAction::TogglePause);

		Bind(EKeyCode::Up, EUIAction::NavigateUp);
		Bind(EKeyCode::Down, EUIAction::NavigateDown);
		Bind(EKeyCode::Left, EUIAction::NavigateLeft);
		Bind(EKeyCode::Right, EUIAction::NavigateRight);

		Bind(EKeyCode::Enter, EUIAction::Confirm);
		Bind(EKeyCode::Space, EUIAction::Confirm);

		Bind(EKeyCode::Backspace, EUIAction::Back);
	}

private:
	std::vector<SBinding> m_bindings;
};

}