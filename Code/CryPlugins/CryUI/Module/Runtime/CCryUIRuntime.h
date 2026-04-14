#pragma once

#include "Framework/UIWindow.h"
#include "Widgets/SPopupLayer.h"
#include "Widgets/SDialog.h"
#include "Runtime/Pages/SHUDPage.h"

namespace CryUI
{

class CCryUIRuntime
{
public:
	void Initialize(UIWindow* window, const FVector2f& viewSize);
	void Shutdown();

	void Tick(float deltaTime);

	void TogglePauseMenu();
	void SetPauseMenuVisible(bool visible);
	bool IsPauseMenuVisible() const;

	void SetHealth(float current, float max);
	void SetMana(float current, float max);
	void SetQuestText(const std::string& text);
	void SetHintText(const std::string& text);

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

private:
	UIWindow* m_window = nullptr;
	FVector2f m_viewSize = FVector2f(1920.0f, 1080.0f);

	TSharedPtr<SPopupLayer> m_rootLayer;
	TSharedPtr<SHUDPage> m_hudPage;
	TSharedPtr<SDialog> m_pauseDialog;
};

}