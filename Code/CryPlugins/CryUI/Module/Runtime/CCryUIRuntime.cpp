#include "StdAfx.h"
#include "CCryUIRuntime.h"

#include "Runtime/Assets/PauseMenuAsset.h"
#include "Runtime/Assets/PauseMenuPresenter.h"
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

	m_pauseMenuPresenter.reset();
	m_pauseMenuBuiltPage = FUIBuiltPage{};
	m_pauseDialog.reset();
	m_hudPage.reset();
	m_rootLayer.reset();

	m_eventBus = nullptr;
	m_window = nullptr;
	m_pauseMenuFocusIndex = -1;
}

void CCryUIRuntime::Tick(float deltaTime)
{
	if (m_pauseMenuPresenter)
	{
		m_pauseMenuPresenter->Tick(deltaTime);
	}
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

			FocusPauseMenuDefaultButton();

			if (m_pauseMenuPresenter)
			{
				m_pauseMenuPresenter->OnPageShown();
			}
		});

	m_rootLayer->SetOnPopupClosed([this]()
		{
			CryLogAlways("[CryUI] Pause popup closed");

			ClearPauseMenuNavigation();

			if (m_pauseMenuPresenter)
			{
				m_pauseMenuPresenter->OnPageHidden();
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
	const FUIPageAsset asset = CreatePauseMenuAsset();
	m_pauseMenuBuiltPage = m_pageBuilder.Build(asset);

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

	presenter->Bind(m_pauseMenuBuiltPage);
	m_pauseMenuPresenter = std::move(presenter);

	auto dialog = MakeShared<SDialog>();
	dialog->SetTitle("Pause Menu");
	dialog->SetDesiredSize(FVector2f(340.0f, 240.0f));
	dialog->SetContent(m_pauseMenuBuiltPage.rootWidget);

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
	for (auto& pair : m_pauseMenuBuiltPage.orderedButtons)
	{
		if (pair.second)
		{
			pair.second->SetFocused(false);
		}
	}

	m_pauseMenuFocusIndex = -1;
}

void CCryUIRuntime::FocusPauseMenuButton(int index)
{
	if (m_pauseMenuBuiltPage.orderedButtons.empty())
	{
		m_pauseMenuFocusIndex = -1;
		return;
	}

	index = std::max(0, std::min(index, static_cast<int>(m_pauseMenuBuiltPage.orderedButtons.size()) - 1));

	for (int i = 0; i < static_cast<int>(m_pauseMenuBuiltPage.orderedButtons.size()); ++i)
	{
		auto button = m_pauseMenuBuiltPage.orderedButtons[i].second;
		if (button)
		{
			const bool focused = (i == index);
			button->SetFocused(focused);

			if (focused && m_window)
			{
				m_window->SetFocusedWidget(button);
			}
		}
	}

	m_pauseMenuFocusIndex = index;
}

void CCryUIRuntime::FocusPauseMenuDefaultButton()
{
	if (m_pauseMenuBuiltPage.defaultButton)
	{
		for (int i = 0; i < static_cast<int>(m_pauseMenuBuiltPage.orderedButtons.size()); ++i)
		{
			if (m_pauseMenuBuiltPage.orderedButtons[i].second == m_pauseMenuBuiltPage.defaultButton)
			{
				FocusPauseMenuButton(i);
				return;
			}
		}
	}

	if (!m_pauseMenuBuiltPage.orderedButtons.empty())
	{
		FocusPauseMenuButton(0);
	}
}

void CCryUIRuntime::MovePauseMenuFocus(int delta)
{
	if (!m_rootLayer || !m_rootLayer->IsPopupVisible())
		return;

	if (m_pauseMenuBuiltPage.orderedButtons.empty())
		return;

	int nextIndex = m_pauseMenuFocusIndex;
	if (nextIndex < 0)
	{
		FocusPauseMenuDefaultButton();
		return;
	}
	else
	{
		nextIndex += delta;
	}

	if (nextIndex < 0)
	{
		nextIndex = static_cast<int>(m_pauseMenuBuiltPage.orderedButtons.size()) - 1;
	}
	else if (nextIndex >= static_cast<int>(m_pauseMenuBuiltPage.orderedButtons.size()))
	{
		nextIndex = 0;
	}

	FocusPauseMenuButton(nextIndex);
}

void CCryUIRuntime::ConfirmPauseMenuSelection()
{
	if (!m_rootLayer || !m_rootLayer->IsPopupVisible())
		return;

	if (m_pauseMenuFocusIndex < 0 || m_pauseMenuFocusIndex >= static_cast<int>(m_pauseMenuBuiltPage.orderedButtons.size()))
	{
		if (m_pauseMenuBuiltPage.defaultButton)
		{
			m_pauseMenuBuiltPage.defaultButton->Click();
		}
		return;
	}

	auto button = m_pauseMenuBuiltPage.orderedButtons[m_pauseMenuFocusIndex].second;
	if (button)
	{
		button->Click();
	}
}

void CCryUIRuntime::ActivatePauseCancel()
{
	if (m_pauseMenuBuiltPage.cancelButton)
	{
		m_pauseMenuBuiltPage.cancelButton->Click();
	}
	else
	{
		SetPauseMenuVisible(false);
	}
}

TSharedPtr<SButton> CCryUIRuntime::GetFocusedPauseButton() const
{
	if (m_pauseMenuFocusIndex < 0 || m_pauseMenuFocusIndex >= static_cast<int>(m_pauseMenuBuiltPage.orderedButtons.size()))
	{
		return nullptr;
	}

	return m_pauseMenuBuiltPage.orderedButtons[m_pauseMenuFocusIndex].second;
}

}