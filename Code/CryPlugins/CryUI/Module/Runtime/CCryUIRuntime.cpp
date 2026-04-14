#include "StdAfx.h"
#include "CCryUIRuntime.h"

#include "Widgets/SBorder.h"
#include "Widgets/SVerticalBox.h"
#include "Widgets/SButton.h"
#include "Widgets/STextBlock.h"
#include "Core/UIStyle.h"

namespace CryUI
{

void CCryUIRuntime::Initialize(UIWindow* window, const FVector2f& viewSize)
{
	m_window = window;
	m_viewSize = viewSize;

	BuildUI();
}

void CCryUIRuntime::Shutdown()
{
	m_pauseDialog.reset();
	m_hudPage.reset();
	m_rootLayer.reset();
	m_window = nullptr;
}

void CCryUIRuntime::Tick(float deltaTime)
{
	(void)deltaTime;
}

void CCryUIRuntime::TogglePauseMenu()
{
	if (m_rootLayer)
	{
		m_rootLayer->TogglePopup();
	}
}

void CCryUIRuntime::SetPauseMenuVisible(bool visible)
{
	if (m_rootLayer)
	{
		m_rootLayer->SetPopupVisible(visible);
	}
}

bool CCryUIRuntime::IsPauseMenuVisible() const
{
	return m_rootLayer ? m_rootLayer->IsPopupVisible() : false;
}

void CCryUIRuntime::SetHealth(float current, float max)
{
	if (m_hudPage)
	{
		m_hudPage->SetHealth(current, max);
	}
}

void CCryUIRuntime::SetMana(float current, float max)
{
	if (m_hudPage)
	{
		m_hudPage->SetMana(current, max);
	}
}

void CCryUIRuntime::SetQuestText(const std::string& text)
{
	if (m_hudPage)
	{
		m_hudPage->SetQuestText(text);
	}
}

void CCryUIRuntime::SetHintText(const std::string& text)
{
	if (m_hudPage)
	{
		m_hudPage->SetHintText(text);
	}
}

void CCryUIRuntime::BuildUI()
{
	m_hudPage = MakeShared<SHUDPage>();
	m_pauseDialog = BuildPauseDialog();

	m_rootLayer = MakeShared<SPopupLayer>();
	m_rootLayer->SetBaseContent(m_hudPage);
	m_rootLayer->SetPopup(m_pauseDialog);
	m_rootLayer->SetPopupVisible(false);
	m_rootLayer->SetToggleOnEscape(true);
	m_rootLayer->SetCloseOnDimClick(false);
	m_rootLayer->SetAnimationSpeed(8.0f);
	m_rootLayer->SetOpenScaleFrom(0.92f);

	m_rootLayer->SetOnPopupOpened([]()
		{
			CryLogAlways("[CryUI] Pause popup opened");
		});

	m_rootLayer->SetOnPopupClosed([]()
		{
			CryLogAlways("[CryUI] Pause popup closed");
		});

	if (m_window)
	{
		m_window->SetRoot(m_rootLayer);
		m_window->Resize(m_viewSize);
	}

	CryLogAlways("[CryUI] Runtime UI Built via CCryUIRuntime");
}

TSharedPtr<SDialog> CCryUIRuntime::BuildPauseDialog()
{
	const FUITheme& theme = FUIStyleRegistry::Get().GetTheme();

	auto dialogContent = MakeShared<SVerticalBox>();

	auto makeDialogButton = [&](const char* label, const std::function<void()>& onClick)
		{
			auto txt = MakeShared<STextBlock>();
			txt->SetText(label);
			txt->ApplyStyle(theme.text);

			auto btn = MakeShared<SButton>();
			btn->ApplyStyle(theme.button);
			btn->SetChild(txt);
			btn->SetOnClicked(onClick);
			return btn;
		};

	auto resumeBtn = makeDialogButton("Resume", [this]()
		{
			SetPauseMenuVisible(false);
		});

	auto settingsBtn = makeDialogButton("Settings", []()
		{
			CryLogAlways("[CryUI] Settings clicked");
		});

	auto quitBtn = makeDialogButton("Quit", []()
		{
			CryLogAlways("[CryUI] Quit clicked");
		});

	dialogContent->AddSlot(resumeBtn, FMargin(0.0f, 0.0f, 0.0f, 12.0f));
	dialogContent->AddSlot(settingsBtn, FMargin(0.0f, 0.0f, 0.0f, 12.0f));
	dialogContent->AddSlot(quitBtn, FMargin(0.0f));

	auto dialog = MakeShared<SDialog>();
	dialog->SetTitle("Pause Menu");
	dialog->SetDesiredSize(FVector2f(340.0f, 240.0f));
	dialog->SetContent(dialogContent);

	return dialog;
}

}