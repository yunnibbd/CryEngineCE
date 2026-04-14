#pragma once

#include "ICryUISystem.h"
#include "Framework/UIApplication.h"
#include "Widgets/SCanvas.h"
#include "Widgets/SButton.h"
#include "Widgets/STextBlock.h"
#include "Widgets/SPopupLayer.h"
#include "Core/UIEvents.h"

#include "Runtime/CCryUIRuntime.h"

#include <CryInput/IInput.h>

namespace CryUI
{

class IUIRenderer;

class CCryUISystem 
	: public ICryUISystem,
	public IInputEventListener
{
public:
	CCryUISystem();
	virtual ~CCryUISystem();

	void Initialize(int width, int height) override;
	void Update(float deltaTime) override;

	UIApplication& GetApplication() { return m_app; }

	virtual bool OnInputEvent(const SInputEvent& event) override;
	virtual bool OnInputEventUI(const SUnicodeEvent& event) override;
private:
	void BuildRuntimeTestUI();
	void BuildDevToolsTestUI();
	void BuildTestUI();
	FPointerEvent MakePointerEvent(bool leftDown = false, bool rightDown = false) const;

	void LoadTreeIcons();
	int LoadIconTextureId(const char* path);
private:
	struct STreeIconSet
	{
		int folder = 0;
		int model = 0;
		int material = 0;
		int animation = 0;
		int file = 0;
	};

private:
	UIApplication m_app;
	TSharedPtr<UIWindow> m_window;
	FVector2f m_viewSize;
	std::unique_ptr<IUIRenderer> m_renderer;

	STreeIconSet m_treeIcons;

private:
	TSharedPtr<CryUI::SPopupLayer> m_runtimePopupLayer;
	TSharedPtr<CryUI::SDialog> m_pauseDialog;
	CryUI::CCryUIRuntime m_runtime;
};

}