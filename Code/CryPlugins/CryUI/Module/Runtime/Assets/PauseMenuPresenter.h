#pragma once

#include "Runtime/Assets/IUIPagePresenter.h"

#include <functional>
#include <utility>

namespace CryUI
{

class CPauseMenuPresenter : public IUIPagePresenter
{
public:
	using FSimpleCallback = std::function<void()>;

	void SetOnResume(FSimpleCallback callback)
	{
		m_onResume = std::move(callback);
	}

	void SetOnSettings(FSimpleCallback callback)
	{
		m_onSettings = std::move(callback);
	}

	void SetOnQuit(FSimpleCallback callback)
	{
		m_onQuit = std::move(callback);
	}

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

private:
	FSimpleCallback m_onResume;
	FSimpleCallback m_onSettings;
	FSimpleCallback m_onQuit;
};

}