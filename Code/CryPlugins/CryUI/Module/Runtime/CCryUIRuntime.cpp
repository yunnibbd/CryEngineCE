#include "StdAfx.h"
#include "CCryUIRuntime.h"

#include "Widgets/SBorder.h"
#include "Widgets/SVerticalBox.h"
#include "Widgets/SButton.h"
#include "Widgets/STextBlock.h"
#include "Core/UIStyle.h"

#include <algorithm>

namespace CryUI
{

void CCryUIRuntime::Initialize(UIWindow* window, const FVector2f& viewSize, CCryUIEventBus* eventBus)
{
	m_window = window;
	m_viewSize = viewSize;
	m_eventBus = eventBus;

	m_screenLayout.Initialize(viewSize);
	m_screenLayout.SetDesignSize(FVector2f(1920.0f, 1080.0f));
	m_screenLayout.SetSafePadding(FMargin(40.0f, 40.0f, 40.0f, 40.0f));

	BuildUI();
	BindEventBus();
}

void CCryUIRuntime::Shutdown()
{
	UnbindEventBus();

	m_pauseMenuButtons.clear();
	m_pauseMenuFocusIndex = -1;

	m_pauseDialog.reset();
	m_hudPage.reset();
	m_rootLayer.reset();

	m_eventBus = nullptr;
	m_window = nullptr;
}

void CCryUIRuntime::Tick(float deltaTime)
{
	(void)deltaTime;
}

void CCryUIRuntime::Resize(const FVector2f& viewSize)
{
	m_viewSize = viewSize;
	m_screenLayout.UpdateRenderSize(viewSize);

	ApplyScreenMetricsToPages();

	if (m_window && m_rootLayer)
	{
		m_window->SetRoot(m_rootLayer);
		m_window->Resize(m_viewSize);
	}
}

void CCryUIRuntime::SetDesignResolution(const FVector2f& designSize)
{
	m_screenLayout.SetDesignSize(designSize);
	ApplyScreenMetricsToPages();

	if (m_window && m_rootLayer)
	{
		m_window->Resize(m_viewSize);
	}
}

void CCryUIRuntime::SetSafePadding(const FMargin& padding)
{
	m_screenLayout.SetSafePadding(padding);
	ApplyScreenMetricsToPages();

	if (m_window && m_rootLayer)
	{
		m_window->Resize(m_viewSize);
	}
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

void CCryUIRuntime::HandleUIAction(EUIAction action)
{
	switch (action)
	{
	case EUIAction::TogglePause:
		TogglePauseMenu();
		break;

	case EUIAction::Back:
		if (IsPauseMenuVisible())
		{
			SetPauseMenuVisible(false);
		}
		break;

	case EUIAction::NavigateUp:
		MovePauseMenuFocus(-1);
		break;

	case EUIAction::NavigateDown:
		MovePauseMenuFocus(1);
		break;

	case EUIAction::NavigateLeft:
		CryLogAlways("[CryUI] UIAction: NavigateLeft");
		break;

	case EUIAction::NavigateRight:
		CryLogAlways("[CryUI] UIAction: NavigateRight");
		break;

	case EUIAction::Confirm:
		ConfirmPauseMenuSelection();
		break;

	default:
		break;
	}
}

bool CCryUIRuntime::HandlePauseMenuNavigationKey(const FKeyEvent& event)
{
	if (!m_rootLayer || !m_rootLayer->IsPopupVisible())
	{
		return false;
	}

	switch (event.key)
	{
	case EKeyCode::Up:
		MovePauseMenuFocus(-1);
		return true;

	case EKeyCode::Down:
		MovePauseMenuFocus(1);
		return true;

	case EKeyCode::Enter:
	case EKeyCode::Space:
		ConfirmPauseMenuSelection();
		return true;

	case EKeyCode::Backspace:
	case EKeyCode::Escape:
		SetPauseMenuVisible(false);
		return true;

	default:
		break;
	}

	return false;
}

void CCryUIRuntime::BuildUI()
{
	m_hudPage = MakeShared<SHUDPage>();
	m_pauseDialog = BuildPauseDialog();

	ApplyScreenMetricsToPages();

	m_rootLayer = MakeShared<SPopupLayer>();
	m_rootLayer->SetBaseContent(m_hudPage);
	m_rootLayer->SetPopup(m_pauseDialog);
	m_rootLayer->SetPopupVisible(false);

	// Pause 开关由更上层输入语义控制
	m_rootLayer->SetToggleOnEscape(false);

	m_rootLayer->SetCloseOnDimClick(false);
	m_rootLayer->SetAnimationSpeed(8.0f);
	m_rootLayer->SetOpenScaleFrom(0.92f);

	m_rootLayer->SetOnPopupOpened([this]()
		{
			CryLogAlways("[CryUI] Pause popup opened");
			FocusPauseMenuButton(0);
		});

	m_rootLayer->SetOnPopupClosed([this]()
		{
			CryLogAlways("[CryUI] Pause popup closed");
			ClearPauseMenuNavigation();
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

	ClearPauseMenuNavigation();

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

			m_pauseMenuButtons.push_back(btn);
			return btn;
		};

	auto resumeBtn = makeDialogButton("Resume", [this]()
		{
			SetPauseMenuVisible(false);
		});

	auto settingsBtn = makeDialogButton("Settings", [this]()
		{
			if (m_eventBus)
			{
				m_eventBus->EmitHintChanged("Settings clicked");
			}
			CryLogAlways("[CryUI] Settings clicked");
		});

	auto quitBtn = makeDialogButton("Quit", [this]()
		{
			if (m_eventBus)
			{
				m_eventBus->EmitHintChanged("Quit clicked");
			}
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

void CCryUIRuntime::BindEventBus()
{
	if (!m_eventBus)
		return;

	if (m_eventListenerId != 0)
		return;

	m_eventListenerId = m_eventBus->AddListener(
		[this](const SUIEvent& event)
		{
			HandleUIEvent(event);
		});
}

void CCryUIRuntime::UnbindEventBus()
{
	if (!m_eventBus || m_eventListenerId == 0)
		return;

	m_eventBus->RemoveListener(m_eventListenerId);
	m_eventListenerId = 0;
}

void CCryUIRuntime::HandleUIEvent(const SUIEvent& event)
{
	switch (event.type)
	{
	case EUIEventType::HealthChanged:
		SetHealth(event.value0, event.value1);
		break;

	case EUIEventType::ManaChanged:
		SetMana(event.value0, event.value1);
		break;

	case EUIEventType::QuestChanged:
		SetQuestText(event.text);
		break;

	case EUIEventType::HintChanged:
		SetHintText(event.text);
		break;

	case EUIEventType::TogglePause:
		TogglePauseMenu();
		break;

	case EUIEventType::SetPauseVisible:
		SetPauseMenuVisible(event.boolValue);
		break;

	case EUIEventType::UIAction:
		HandleUIAction(event.action);
		break;

	default:
		break;
	}
}

void CCryUIRuntime::ApplyScreenMetricsToPages()
{
	if (m_hudPage)
	{
		m_hudPage->ApplyScreenMetrics(m_screenLayout.GetMetrics());
	}
}

void CCryUIRuntime::ClearPauseMenuNavigation()
{
	for (auto& button : m_pauseMenuButtons)
	{
		if (button)
		{
			button->SetFocused(false);
		}
	}

	m_pauseMenuFocusIndex = -1;
}

void CCryUIRuntime::FocusPauseMenuButton(int index)
{
	if (m_pauseMenuButtons.empty())
	{
		m_pauseMenuFocusIndex = -1;
		return;
	}

	index = std::max(0, std::min(index, static_cast<int>(m_pauseMenuButtons.size()) - 1));

	for (int i = 0; i < static_cast<int>(m_pauseMenuButtons.size()); ++i)
	{
		if (m_pauseMenuButtons[i])
		{
			const bool focused = (i == index);
			m_pauseMenuButtons[i]->SetFocused(focused);

			if (focused && m_window)
			{
				m_window->SetFocusedWidget(m_pauseMenuButtons[i]);
			}
		}
	}

	m_pauseMenuFocusIndex = index;
}

void CCryUIRuntime::MovePauseMenuFocus(int delta)
{
	if (!m_rootLayer || !m_rootLayer->IsPopupVisible())
		return;

	if (m_pauseMenuButtons.empty())
		return;

	int nextIndex = m_pauseMenuFocusIndex;
	if (nextIndex < 0)
	{
		nextIndex = 0;
	}
	else
	{
		nextIndex += delta;
	}

	if (nextIndex < 0)
	{
		nextIndex = static_cast<int>(m_pauseMenuButtons.size()) - 1;
	}
	else if (nextIndex >= static_cast<int>(m_pauseMenuButtons.size()))
	{
		nextIndex = 0;
	}

	FocusPauseMenuButton(nextIndex);
}

void CCryUIRuntime::ConfirmPauseMenuSelection()
{
	if (!m_rootLayer || !m_rootLayer->IsPopupVisible())
		return;

	if (m_pauseMenuFocusIndex < 0 || m_pauseMenuFocusIndex >= static_cast<int>(m_pauseMenuButtons.size()))
		return;

	auto button = m_pauseMenuButtons[m_pauseMenuFocusIndex];
	if (button)
	{
		button->Click();
	}
}

}