#pragma once

#include "Runtime/Assets/IUIPagePresenter.h"
#include "Runtime/Assets/PauseMenuContract.h"

#include <functional>
#include <utility>

namespace CryUI
{

class CPauseMenuPresenter : public IUIPagePresenter
{
public:
	using FSimpleCallback = std::function<void()>;

	virtual void Bind(FUIBuiltPage& page) override
	{
		auto bindAction = [&](const char* actionName, const FSimpleCallback& callback)
			{
				auto it = page.buttonsByAction.find(actionName);
				if (it != page.buttonsByAction.end() && it->second)
				{
					it->second->SetOnClicked(callback);
				}
			};

		bindAction("resume", [this]()
			{
				if (m_onResume)
				{
					m_onResume();
				}
			});

		bindAction("settings", [this]()
			{
				if (m_onSettings)
				{
					m_onSettings();
				}
			});

		bindAction("quit", [this]()
			{
				if (m_onQuit)
				{
					m_onQuit();
				}
			});
	}

	virtual bool BindActionHandler(const std::string& key, const std::function<void()>& fn) override
	{
		if (key == kPauseMenuCommand_Resume)
		{
			m_onResume = fn;
			return true;
		}

		if (key == kPauseMenuCommand_Settings)
		{
			m_onSettings = fn;
			return true;
		}

		if (key == kPauseMenuCommand_Quit)
		{
			m_onQuit = fn;
			return true;
		}

		return false;
	}

private:
	FSimpleCallback m_onResume;
	FSimpleCallback m_onSettings;
	FSimpleCallback m_onQuit;
};

}