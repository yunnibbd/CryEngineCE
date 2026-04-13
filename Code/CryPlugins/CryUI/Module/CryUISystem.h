#pragma once

#include "ICryUISystem.h"
#include "Framework/UIApplication.h"
#include "Widgets/SCanvas.h"
#include "Widgets/SButton.h"
#include "Widgets/STextBlock.h"
#include "Core/UIEvents.h"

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
	void BuildTestUI();
	FPointerEvent MakePointerEvent(bool leftDown = false, bool rightDown = false) const;

private:
	UIApplication m_app;
	TSharedPtr<UIWindow> m_window;
	FVector2f m_viewSize;
	std::unique_ptr<IUIRenderer> m_renderer;
};

}