#include "StdAfx.h"
#include "CCryUIRuntime.h"

#include "Core/UIStyle.h"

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

	m_pauseMenuPage.reset();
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
		if (IsPauseMenuVisible() && m_pauseMenuPage)
		{
			m_pauseMenuPage->ActivateCancel();
		}
		break;

	case EUIAction::NavigateUp:
		if (m_pauseMenuPage)
		{
			m_pauseMenuPage->FocusDefaultButton();

			if (m_window)
			{
				auto focused = m_pauseMenuPage->GetFocusedButton();
				if (focused)
				{
					m_window->SetFocusedWidget(focused);
				}
			}
		}
		break;

	case EUIAction::NavigateDown:
		if (m_pauseMenuPage)
		{
			m_pauseMenuPage->MoveFocus(1);

			if (m_window)
			{
				auto focused = m_pauseMenuPage->GetFocusedButton();
				if (focused)
				{
					m_window->SetFocusedWidget(focused);
				}
			}
		}
		break;

	case EUIAction::NavigateLeft:
		CryLogAlways("[CryUI] UIAction: NavigateLeft");
		break;

	case EUIAction::NavigateRight:
		CryLogAlways("[CryUI] UIAction: NavigateRight");
		break;

	case EUIAction::Confirm:
		if (m_pauseMenuPage)
		{
			m_pauseMenuPage->ConfirmFocused();
		}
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
		HandleUIAction(EUIAction::NavigateUp);
		return true;

	case EKeyCode::Down:
		HandleUIAction(EUIAction::NavigateDown);
		return true;

	case EKeyCode::Enter:
	case EKeyCode::Space:
		HandleUIAction(EUIAction::Confirm);
		return true;

	case EKeyCode::Backspace:
	case EKeyCode::Escape:
		if (m_pauseMenuPage)
		{
			m_pauseMenuPage->ActivateCancel();
		}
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

	m_rootLayer->SetToggleOnEscape(false);
	m_rootLayer->SetCloseOnDimClick(false);
	m_rootLayer->SetAnimationSpeed(8.0f);
	m_rootLayer->SetOpenScaleFrom(0.92f);

	m_rootLayer->SetOnPopupOpened([this]()
		{
			CryLogAlways("[CryUI] Pause popup opened");

			if (m_pauseMenuPage)
			{
				m_pauseMenuPage->FocusButton(0);

				if (m_window)
				{
					auto focused = m_pauseMenuPage->GetFocusedButton();
					if (focused)
					{
						m_window->SetFocusedWidget(focused);
					}
				}
			}
		});

	m_rootLayer->SetOnPopupClosed([this]()
		{
			CryLogAlways("[CryUI] Pause popup closed");

			if (m_pauseMenuPage)
			{
				m_pauseMenuPage->ClearNavigation();
			}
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
	m_pauseMenuPage = MakeShared<SPauseMenuPage>();

	m_pauseMenuPage->SetOnResume([this]()
		{
			SetPauseMenuVisible(false);
		});

	m_pauseMenuPage->SetOnSettings([this]()
		{
			if (m_eventBus)
			{
				m_eventBus->EmitHintChanged("Settings clicked");
			}
			CryLogAlways("[CryUI] Settings clicked");
		});

	m_pauseMenuPage->SetOnQuit([this]()
		{
			if (m_eventBus)
			{
				m_eventBus->EmitHintChanged("Quit clicked");
			}
			CryLogAlways("[CryUI] Quit clicked");
		});

	auto dialog = MakeShared<SDialog>();
	dialog->SetTitle("Pause Menu");
	dialog->SetDesiredSize(FVector2f(340.0f, 240.0f));
	dialog->SetContent(m_pauseMenuPage);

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

}