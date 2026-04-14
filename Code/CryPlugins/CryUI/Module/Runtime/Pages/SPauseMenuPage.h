#pragma once

#include "Runtime/Pages/SMenuPageBase.h"
#include "Widgets/SVerticalBox.h"
#include "Widgets/SButton.h"
#include "Widgets/STextBlock.h"
#include "Core/UIStyle.h"

#include <functional>
#include <utility>

namespace CryUI
{

class SPauseMenuPage : public SMenuPageBase
{
public:
	using FSimpleCallback = std::function<void()>;

	SPauseMenuPage()
	{
		BuildUI();
	}

	void SetOnResume(FSimpleCallback callback)
	{
		m_onResume = std::move(callback);
		RebindCallbacks();
	}

	void SetOnSettings(FSimpleCallback callback)
	{
		m_onSettings = std::move(callback);
		RebindCallbacks();
	}

	void SetOnQuit(FSimpleCallback callback)
	{
		m_onQuit = std::move(callback);
		RebindCallbacks();
	}

private:
	TSharedPtr<SButton> BuildMenuButton(const char* label, const FUITheme& theme)
	{
		auto txt = MakeShared<STextBlock>();
		txt->SetText(label);
		txt->ApplyStyle(theme.text);

		auto btn = MakeShared<SButton>();
		btn->ApplyStyle(theme.button);
		btn->SetChild(txt);

		RegisterMenuButton(btn);
		return btn;
	}

	void BuildUI()
	{
		const FUITheme& theme = FUIStyleRegistry::Get().GetTheme();

		ResetMenuButtons();

		auto contentBox = MakeShared<SVerticalBox>();

		m_resumeButton = BuildMenuButton("Resume", theme);
		m_settingsButton = BuildMenuButton("Settings", theme);
		m_quitButton = BuildMenuButton("Quit", theme);

		contentBox->AddSlot(m_resumeButton, FMargin(0.0f, 0.0f, 0.0f, 12.0f));
		contentBox->AddSlot(m_settingsButton, FMargin(0.0f, 0.0f, 0.0f, 12.0f));
		contentBox->AddSlot(m_quitButton, FMargin(0.0f));

		SetChild(contentBox);

		// Pause Menu 语义：
		// 默认按钮 = Resume
		// 取消按钮 = Resume
		SetDefaultButtonIndex(0);
		SetCancelButtonIndex(0);

		RebindCallbacks();
	}

	void RebindCallbacks()
	{
		if (m_resumeButton)
		{
			m_resumeButton->SetOnClicked([this]()
				{
					if (m_onResume)
					{
						m_onResume();
					}
				});
		}

		if (m_settingsButton)
		{
			m_settingsButton->SetOnClicked([this]()
				{
					if (m_onSettings)
					{
						m_onSettings();
					}
				});
		}

		if (m_quitButton)
		{
			m_quitButton->SetOnClicked([this]()
				{
					if (m_onQuit)
					{
						m_onQuit();
					}
				});
		}
	}

private:
	TSharedPtr<SButton> m_resumeButton;
	TSharedPtr<SButton> m_settingsButton;
	TSharedPtr<SButton> m_quitButton;

	FSimpleCallback m_onResume;
	FSimpleCallback m_onSettings;
	FSimpleCallback m_onQuit;
};

}