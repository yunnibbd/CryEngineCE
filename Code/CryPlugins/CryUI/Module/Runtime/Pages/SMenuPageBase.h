#pragma once

#include "Framework/SCompoundWidget.h"
#include "Widgets/SVerticalBox.h"
#include "Widgets/SButton.h"

#include <vector>
#include <algorithm>

namespace CryUI
{

class SMenuPageBase : public SCompoundWidget
{
public:
	virtual const SWidgetType getType() const override
	{
		return SWidgetType::eType_SCompoundWidget;
	}

	void ClearNavigation()
	{
		for (auto& button : m_menuButtons)
		{
			if (button)
			{
				button->SetFocused(false);
			}
		}

		m_focusIndex = -1;
	}

	void FocusButton(int index)
	{
		if (m_menuButtons.empty())
		{
			m_focusIndex = -1;
			return;
		}

		index = ClampButtonIndex(index);

		for (int i = 0; i < static_cast<int>(m_menuButtons.size()); ++i)
		{
			if (m_menuButtons[i])
			{
				m_menuButtons[i]->SetFocused(i == index);
			}
		}

		m_focusIndex = index;
	}

	void FocusDefaultButton()
	{
		if (m_defaultButtonIndex >= 0)
		{
			FocusButton(m_defaultButtonIndex);
		}
		else if (!m_menuButtons.empty())
		{
			FocusButton(0);
		}
	}

	void MoveFocus(int delta)
	{
		if (m_menuButtons.empty())
			return;

		int nextIndex = m_focusIndex;
		if (nextIndex < 0)
		{
			nextIndex = (m_defaultButtonIndex >= 0) ? m_defaultButtonIndex : 0;
		}
		else
		{
			nextIndex += delta;
		}

		if (nextIndex < 0)
		{
			nextIndex = static_cast<int>(m_menuButtons.size()) - 1;
		}
		else if (nextIndex >= static_cast<int>(m_menuButtons.size()))
		{
			nextIndex = 0;
		}

		FocusButton(nextIndex);
	}

	void ConfirmFocused()
	{
		if (m_focusIndex < 0 || m_focusIndex >= static_cast<int>(m_menuButtons.size()))
		{
			ActivateDefault();
			return;
		}

		auto button = m_menuButtons[m_focusIndex];
		if (button)
		{
			button->Click();
		}
	}

	void ActivateDefault()
	{
		if (m_defaultButtonIndex < 0 || m_defaultButtonIndex >= static_cast<int>(m_menuButtons.size()))
			return;

		auto button = m_menuButtons[m_defaultButtonIndex];
		if (button)
		{
			button->Click();
		}
	}

	void ActivateCancel()
	{
		if (m_cancelButtonIndex < 0 || m_cancelButtonIndex >= static_cast<int>(m_menuButtons.size()))
			return;

		auto button = m_menuButtons[m_cancelButtonIndex];
		if (button)
		{
			button->Click();
		}
	}

	TSharedPtr<SButton> GetFocusedButton() const
	{
		if (m_focusIndex < 0 || m_focusIndex >= static_cast<int>(m_menuButtons.size()))
			return nullptr;

		return m_menuButtons[m_focusIndex];
	}

	int GetFocusIndex() const
	{
		return m_focusIndex;
	}

	void SetDefaultButtonIndex(int index)
	{
		m_defaultButtonIndex = ClampButtonIndex(index);
	}

	int GetDefaultButtonIndex() const
	{
		return m_defaultButtonIndex;
	}

	void SetCancelButtonIndex(int index)
	{
		m_cancelButtonIndex = ClampButtonIndex(index);
	}

	int GetCancelButtonIndex() const
	{
		return m_cancelButtonIndex;
	}

protected:
	void ResetMenuButtons()
	{
		m_menuButtons.clear();
		m_focusIndex = -1;
		m_defaultButtonIndex = -1;
		m_cancelButtonIndex = -1;
	}

	void RegisterMenuButton(const TSharedPtr<SButton>& button)
	{
		if (!button)
			return;

		m_menuButtons.push_back(button);
	}

	int ClampButtonIndex(int index) const
	{
		if (m_menuButtons.empty())
		{
			return -1;
		}

		return std::max(0, std::min(index, static_cast<int>(m_menuButtons.size()) - 1));
	}

protected:
	std::vector<TSharedPtr<SButton>> m_menuButtons;
	int m_focusIndex = -1;
	int m_defaultButtonIndex = -1;
	int m_cancelButtonIndex = -1;
};

}