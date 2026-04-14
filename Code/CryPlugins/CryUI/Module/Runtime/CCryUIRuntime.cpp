#include "StdAfx.h"
#include "CCryUIRuntime.h"

#include "Runtime/Assets/PauseMenuAsset.h"
#include "Runtime/Assets/PauseMenuPresenter.h"
#include "Runtime/Assets/QuestPanelAsset.h"
#include "Runtime/Assets/QuestPanelPresenter.h"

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

	m_pageContext.services = &m_pageServices;

	// PauseMenu
	m_pageServices.RegisterAssetFactory("PauseMenu", []()
		{
			return CreatePauseMenuAsset();
		});

	m_pageServices.RegisterPresenterFactory("PauseMenu", [this]()
		{
			std::unique_ptr<CPauseMenuPresenter> presenter(new CPauseMenuPresenter());

			presenter->SetOnResume([this]()
				{
					SetPauseMenuVisible(false);
				});

			presenter->SetOnSettings([this]()
				{
					if (m_eventBus)
					{
						m_eventBus->EmitHintChanged("Settings clicked");
					}
					CryLogAlways("[CryUI] Settings clicked");
				});

			presenter->SetOnQuit([this]()
				{
					if (m_eventBus)
					{
						m_eventBus->EmitHintChanged("Quit clicked");
					}
					CryLogAlways("[CryUI] Quit clicked");
				});

			return std::unique_ptr<IUIPagePresenter>(std::move(presenter));
		});

	// QuestPanel
	m_pageServices.RegisterAssetFactory("QuestPanel", []()
		{
			return CreateQuestPanelAsset();
		});

	m_pageServices.RegisterPresenterFactory("QuestPanel", []()
		{
			return std::unique_ptr<IUIPagePresenter>(new CQuestPanelPresenter());
		});

	BuildUI();
	BindEventBus();
}

void CCryUIRuntime::Shutdown()
{
	UnbindEventBus();

	m_pauseMenuPage.Reset();
	m_pauseDialog.reset();
	m_hudPage.reset();
	m_rootLayer.reset();

	m_eventBus = nullptr;
	m_window = nullptr;
	m_pageContext.services = nullptr;
}

void CCryUIRuntime::Tick(float deltaTime)
{
	m_pauseMenuPage.Tick(deltaTime);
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
			ActivatePauseCancel();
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
		ActivatePauseCancel();
		return true;

	default:
		break;
	}

	return false;
}

void CCryUIRuntime::BuildUI()
{
	m_hudPage = MakeShared<SHUDPage>();
	m_hudPage->SetPageContext(m_pageContext);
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

			FocusPauseMenuDefaultButton();
			m_pauseMenuPage.OnShown();
		});

	m_rootLayer->SetOnPopupClosed([this]()
		{
			CryLogAlways("[CryUI] Pause popup closed");

			m_pauseMenuPage.ClearNavigation();
			m_pauseMenuPage.OnHidden();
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
	const bool ok = m_pageServices.BuildPageInstance("PauseMenu", m_pauseMenuPage);

	if (!ok)
	{
		CryLogAlways("[CryUI] Failed to build PauseMenu page instance");
		return nullptr;
	}

	auto dialog = MakeShared<SDialog>();
	dialog->SetTitle("Pause Menu");
	dialog->SetDesiredSize(FVector2f(340.0f, 240.0f));
	dialog->SetContent(m_pauseMenuPage.GetRootWidget());

	return dialog;
}

void CCryUIRuntime::BindEventBus()
{
	if (!m_eventBus)
	{
		return;
	}

	if (m_eventListenerId != 0)
	{
		return;
	}

	m_eventListenerId = m_eventBus->AddListener(
		[this](const SUIEvent& event)
		{
			HandleUIEvent(event);
		});
}

void CCryUIRuntime::UnbindEventBus()
{
	if (!m_eventBus || m_eventListenerId == 0)
	{
		return;
	}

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

void CCryUIRuntime::FocusPauseMenuDefaultButton()
{
	m_pauseMenuPage.FocusDefaultButton();
	SyncFocusedPauseButtonToWindow();
}

void CCryUIRuntime::SyncFocusedPauseButtonToWindow()
{
	if (!m_window)
	{
		return;
	}

	auto focused = m_pauseMenuPage.GetFocusedButton();
	if (focused)
	{
		m_window->SetFocusedWidget(focused);
	}
}

void CCryUIRuntime::MovePauseMenuFocus(int delta)
{
	if (!m_rootLayer || !m_rootLayer->IsPopupVisible())
	{
		return;
	}

	m_pauseMenuPage.MoveFocus(delta);
	SyncFocusedPauseButtonToWindow();
}

void CCryUIRuntime::ConfirmPauseMenuSelection()
{
	if (!m_rootLayer || !m_rootLayer->IsPopupVisible())
	{
		return;
	}

	m_pauseMenuPage.ConfirmFocused();
}

void CCryUIRuntime::ActivatePauseCancel()
{
	if (!m_rootLayer || !m_rootLayer->IsPopupVisible())
	{
		return;
	}

	m_pauseMenuPage.ActivateCancel();
}

}