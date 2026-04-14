#pragma once

#include "Framework/UIWindow.h"
#include "Widgets/SPopupLayer.h"
#include "Widgets/SDialog.h"
#include "Runtime/Pages/SHUDPage.h"
#include "Runtime/UIEventBus.h"
#include "Runtime/ScreenLayoutManager.h"

#include "Runtime/Assets/UIPageServices.h"
#include "Runtime/Assets/UIPageContext.h"
#include "Runtime/Assets/UIPageInstance.h"

namespace CryUI
{

class CCryUIRuntime
{
public:
	void Initialize(UIWindow* window, const FVector2f& viewSize, CCryUIEventBus* eventBus);
	void Shutdown();

	void Tick(float deltaTime);

	void Resize(const FVector2f& viewSize);

	void SetDesignResolution(const FVector2f& designSize);
	void SetSafePadding(const FMargin& padding);

	const FCryUIScreenMetrics& GetScreenMetrics() const
	{
		return m_screenLayout.GetMetrics();
	}

	void TogglePauseMenu();
	void SetPauseMenuVisible(bool visible);
	bool IsPauseMenuVisible() const;

	void SetHealth(float current, float max);
	void SetMana(float current, float max);
	void SetQuestText(const std::string& text);
	void SetHintText(const std::string& text);

	void HandleUIAction(EUIAction action);
	bool HandlePauseMenuNavigationKey(const FKeyEvent& event);

	TSharedPtr<SPopupLayer> GetRootLayer() const
	{
		return m_rootLayer;
	}

	TSharedPtr<SHUDPage> GetHUDPage() const
	{
		return m_hudPage;
	}

private:
	void BuildUI();
	TSharedPtr<SDialog> BuildPauseDialog();

	void BindEventBus();
	void UnbindEventBus();
	void HandleUIEvent(const SUIEvent& event);

	void ApplyScreenMetricsToPages();

	void FocusPauseMenuDefaultButton();
	void SyncFocusedPauseButtonToWindow();
	void MovePauseMenuFocus(int delta);
	void ConfirmPauseMenuSelection();
	void ActivatePauseCancel();

private:
	UIWindow* m_window = nullptr;
	FVector2f m_viewSize = FVector2f(1920.0f, 1080.0f);

	CCryUIEventBus* m_eventBus = nullptr;
	CCryUIEventBus::ListenerId m_eventListenerId = 0;

	CCryUIScreenLayoutManager m_screenLayout;

	CUIPageServices m_pageServices;
	FUIPageContext m_pageContext;

	TSharedPtr<SPopupLayer> m_rootLayer;
	TSharedPtr<SHUDPage> m_hudPage;
	TSharedPtr<SDialog> m_pauseDialog;

	// Pause Menu Ò³ÃæÊµÀý
	CUIPageInstance m_pauseMenuPage;
};

}