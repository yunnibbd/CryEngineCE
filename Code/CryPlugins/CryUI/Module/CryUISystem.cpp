#include "StdAfx.h"
#include "CryUISystem.h"
#include "Core/UIStyle.h"
#include "Core/UITypes.h"
#include "Widgets/SBorder.h"
#include "Widgets/SScrollBox.h"
#include "Widgets/SVerticalBox.h"
#include "Widgets/SEditableText.h"
#include "Widgets/SCheckBox.h"
#include "Widgets/SSlider.h"
#include "Widgets/STabBar.h"
#include "Widgets/STabButton.h"
#include "Rendering/IUIRenderer.h"
#include "Widgets/SHorizontalBox.h"
#include "Rendering/CrySimpleUIRenderer.h"
#include "Widgets/SImage.h"
#include <CryRenderer/ITexture.h>
#include <CryFont/IFont.h>
#include <CryInput/IHardwareMouse.h>

namespace CryUI
{

CryUI::EKeyCode MapInputKey(const EKeyId keyId)
{
	switch (keyId)
	{
	case eKI_Backspace: return CryUI::EKeyCode::Backspace;
	case eKI_Delete:    return CryUI::EKeyCode::DeleteKey;
	case eKI_Left:      return CryUI::EKeyCode::Left;
	case eKI_Right:     return CryUI::EKeyCode::Right;
	case eKI_Home:      return CryUI::EKeyCode::Home;
	case eKI_End:       return CryUI::EKeyCode::End;
	case eKI_Enter:     return CryUI::EKeyCode::Enter;
	case eKI_Escape:    return CryUI::EKeyCode::Escape;
	case eKI_Tab:       return CryUI::EKeyCode::Tab;
	case eKI_Space:     return CryUI::EKeyCode::Space;
	default:            return CryUI::EKeyCode::Unknown;
	}
}

bool IsSingleAsciiKeyName(const string& keyName)
{
	return keyName.length() == 1;
}

CCryUISystem::CCryUISystem() = default;

CCryUISystem::~CCryUISystem()
{
	if (gEnv && gEnv->pInput)
	{
		gEnv->pInput->RemoveEventListener(this);
	}
}

void CCryUISystem::Initialize(int width, int height)
{
	m_viewSize = FVector2f((float)width, (float)height);
	auto pRenderer = std::make_unique<CCrySimpleUIRenderer>();

	if (gEnv && gEnv->pCryFont)
	{
		IFFont* pFont = gEnv->pCryFont->GetFont("default");
		if (!pFont)
		{
			pFont = gEnv->pCryFont->GetFont("default.xml");
		}
		pRenderer->SetDefaultFont(pFont);

		if (pFont)
		{
			CryLogAlways("[CryUI] Default font assigned");
		}
		else
		{
			CryLogAlways("[CryUI] Default font not found");
		}
	}

	if (gEnv && gEnv->pInput)
	{
		gEnv->pInput->AddEventListener(this);
	}

	m_renderer = std::move(pRenderer);

	m_window = MakeShared<UIWindow>();
	m_app.SetMainWindow(m_window);
	m_app.Resize(m_viewSize);

	BuildTestUI();
}

void CCryUISystem::Update(float deltaTime)
{
	m_app.Tick(deltaTime);

	if (m_renderer)
	{
		m_renderer->Render(m_app.GetDrawList());
	}
}

void CCryUISystem::BuildTestUI()
{
	const FUITheme& theme = FUIStyleRegistry::Get().GetTheme();

	auto root = MakeShared<SCanvas>();

	// -------------------------
	// Tab 1: General
	// -------------------------
	auto generalPanel = MakeShared<SVerticalBox>();

	{
		auto title = MakeShared<STextBlock>();
		title->SetText("General Settings");
		title->ApplyStyle(theme.defaultText);
		title->SetFontSize(22.0f);

		generalPanel->AddSlot(
			title,
			FMargin(0.0f, 0.0f, 0.0f, 12.0f),
			EVerticalBoxSizeRule::Auto);

		auto checkAutoSave = MakeShared<SCheckBox>();
		checkAutoSave->ApplyStyle(theme.checkBox);
		checkAutoSave->SetChecked(true);
		checkAutoSave->SetOnCheckStateChanged([](bool checked)
			{
				CryLogAlways("[CryUI] Auto Save = %s", checked ? "true" : "false");
			});
		{
			auto text = MakeShared<STextBlock>();
			text->SetText("Enable Auto Save");
			text->ApplyStyle(theme.checkBox.textStyle);
			checkAutoSave->SetChild(text);
		}

		generalPanel->AddSlot(
			checkAutoSave,
			FMargin(0.0f, 0.0f, 0.0f, 8.0f),
			EVerticalBoxSizeRule::Auto,
			1.0f,
			24.0f);

		auto buttonRow = MakeShared<SHorizontalBox>();

		auto buttonApply = MakeShared<SButton>();
		buttonApply->ApplyStyle(theme.button);
		buttonApply->SetOnClicked([]()
			{
				CryLogAlways("[CryUI] General Apply Clicked");
			});
		{
			auto text = MakeShared<STextBlock>();
			text->SetText("Apply");
			text->ApplyStyle(theme.button.textStyle);
			buttonApply->SetChild(text);
		}

		auto buttonReset = MakeShared<SButton>();
		buttonReset->ApplyStyle(theme.button);
		buttonReset->SetOnClicked([]()
			{
				CryLogAlways("[CryUI] General Reset Clicked");
			});
		{
			auto text = MakeShared<STextBlock>();
			text->SetText("Reset");
			text->ApplyStyle(theme.button.textStyle);
			buttonReset->SetChild(text);
		}

		buttonRow->AddSlot(buttonApply, FMargin(0.0f, 0.0f, 8.0f, 0.0f), EHorizontalBoxSizeRule::Auto, 1.0f, 120.0f);
		buttonRow->AddSlot(buttonReset, FMargin(0.0f), EHorizontalBoxSizeRule::Auto, 1.0f, 120.0f);

		generalPanel->AddSlot(
			buttonRow,
			FMargin(0.0f, 12.0f, 0.0f, 0.0f),
			EVerticalBoxSizeRule::Auto,
			1.0f,
			40.0f);
	}

	// -------------------------
	// Tab 2: Graphics
	// -------------------------
	auto graphicsPanel = MakeShared<SVerticalBox>();

	{
		auto title = MakeShared<STextBlock>();
		title->SetText("Graphics Settings");
		title->ApplyStyle(theme.defaultText);
		title->SetFontSize(22.0f);

		graphicsPanel->AddSlot(
			title,
			FMargin(0.0f, 0.0f, 0.0f, 12.0f),
			EVerticalBoxSizeRule::Auto);

		auto checkBloom = MakeShared<SCheckBox>();
		checkBloom->ApplyStyle(theme.checkBox);
		checkBloom->SetChecked(true);
		checkBloom->SetOnCheckStateChanged([](bool checked)
			{
				CryLogAlways("[CryUI] Bloom = %s", checked ? "true" : "false");
			});
		{
			auto text = MakeShared<STextBlock>();
			text->SetText("Enable Bloom");
			text->ApplyStyle(theme.checkBox.textStyle);
			checkBloom->SetChild(text);
		}

		graphicsPanel->AddSlot(
			checkBloom,
			FMargin(0.0f, 0.0f, 0.0f, 8.0f),
			EVerticalBoxSizeRule::Auto,
			1.0f,
			24.0f);

		auto checkVsync = MakeShared<SCheckBox>();
		checkVsync->ApplyStyle(theme.checkBox);
		checkVsync->SetChecked(false);
		checkVsync->SetOnCheckStateChanged([](bool checked)
			{
				CryLogAlways("[CryUI] VSync = %s", checked ? "true" : "false");
			});
		{
			auto text = MakeShared<STextBlock>();
			text->SetText("Enable VSync");
			text->ApplyStyle(theme.checkBox.textStyle);
			checkVsync->SetChild(text);
		}

		graphicsPanel->AddSlot(
			checkVsync,
			FMargin(0.0f, 0.0f, 0.0f, 12.0f),
			EVerticalBoxSizeRule::Auto,
			1.0f,
			24.0f);

		auto sliderLabel = MakeShared<STextBlock>();
		sliderLabel->SetText("Master Volume");
		sliderLabel->ApplyStyle(theme.defaultText);
		sliderLabel->SetFontSize(18.0f);

		graphicsPanel->AddSlot(
			sliderLabel,
			FMargin(0.0f, 0.0f, 0.0f, 8.0f),
			EVerticalBoxSizeRule::Auto);

		auto volumeSlider = MakeShared<SSlider>();
		volumeSlider->ApplyStyle(theme.slider);
		volumeSlider->SetRange(0.0f, 100.0f);
		volumeSlider->SetStepSize(1.0f);
		volumeSlider->SetKeyboardStep(5.0f);
		volumeSlider->SetValue(65.0f);
		volumeSlider->SetOnValueChanged([](float value)
			{
				CryLogAlways("[CryUI] Volume = %.0f", value);
			});

		graphicsPanel->AddSlot(
			volumeSlider,
			FMargin(0.0f, 0.0f, 0.0f, 12.0f),
			EVerticalBoxSizeRule::Auto,
			1.0f,
			28.0f);

		auto listTitle = MakeShared<STextBlock>();
		listTitle->SetText("Recent Presets");
		listTitle->ApplyStyle(theme.defaultText);
		listTitle->SetFontSize(18.0f);

		graphicsPanel->AddSlot(
			listTitle,
			FMargin(0.0f, 0.0f, 0.0f, 8.0f),
			EVerticalBoxSizeRule::Auto);

		auto listPanel = MakeShared<SVerticalBox>();

		for (int i = 0; i < 12; ++i)
		{
			auto rowBorder = MakeShared<SBorder>();
			rowBorder->ApplyStyle(theme.panelBorder);
			rowBorder->SetPadding(FMargin(8.0f));
			rowBorder->SetBackgroundColor(FColor(0.14f, 0.14f, 0.18f, 0.95f));
			rowBorder->SetBorderColor(FColor(0.28f, 0.28f, 0.34f, 1.0f));
			rowBorder->SetBorderThickness(1.0f);

			auto rowText = MakeShared<STextBlock>();

			char buffer[64];
			cry_sprintf(buffer, "Preset %d", i + 1);

			rowText->SetText(buffer);
			rowText->ApplyStyle(theme.defaultText);
			rowText->SetFontSize(18.0f);

			rowBorder->SetChild(rowText);

			listPanel->AddSlot(
				rowBorder,
				FMargin(0.0f, 0.0f, 0.0f, 8.0f),
				EVerticalBoxSizeRule::Auto,
				1.0f,
				36.0f);
		}

		auto scrollBox = MakeShared<SScrollBox>();
		scrollBox->ApplyStyle(theme.scrollBar);
		scrollBox->SetWheelScrollAmount(36.0f);
		scrollBox->SetPageScrollFraction(0.9f);
		scrollBox->SetReserveScrollbarSpace(true);
		scrollBox->SetChild(listPanel);

		graphicsPanel->AddSlot(
			scrollBox,
			FMargin(0.0f),
			EVerticalBoxSizeRule::Fill,
			1.0f);
	}

	// -------------------------
	// Tab 3: About
	// -------------------------
	auto aboutPanel = MakeShared<SVerticalBox>();

	{
		auto title = MakeShared<STextBlock>();
		title->SetText("About CryUI");
		title->ApplyStyle(theme.defaultText);
		title->SetFontSize(22.0f);

		aboutPanel->AddSlot(
			title,
			FMargin(0.0f, 0.0f, 0.0f, 12.0f),
			EVerticalBoxSizeRule::Auto);

		auto desc1 = MakeShared<STextBlock>();
		desc1->SetText("CryUI is a custom runtime UI framework for CryEngine 5.7.1.");
		desc1->ApplyStyle(theme.defaultText);
		desc1->SetFontSize(18.0f);

		aboutPanel->AddSlot(
			desc1,
			FMargin(0.0f, 0.0f, 0.0f, 8.0f),
			EVerticalBoxSizeRule::Auto);

		auto desc2 = MakeShared<STextBlock>();
		desc2->SetText("Current widgets: Button, CheckBox, Slider, ScrollBox, TabBar.");
		desc2->ApplyStyle(theme.defaultText);
		desc2->SetFontSize(18.0f);

		aboutPanel->AddSlot(
			desc2,
			FMargin(0.0f),
			EVerticalBoxSizeRule::Auto);
	}

	// -------------------------
	// TabBar
	// -------------------------
	auto tabBar = MakeShared<STabBar>();
	tabBar->ApplyStyle(theme.tabBar, theme.tabButton);
	tabBar->AddTab("general", "General", generalPanel);
	tabBar->AddTab("graphics", "Graphics", graphicsPanel);
	tabBar->AddTab("about", "About", aboutPanel);
	tabBar->SetOnTabChanged([](int index)
		{
			CryLogAlways("[CryUI] Active Tab Changed = %d", index);
		});

	// 外层边框
	auto outerBorder = MakeShared<SBorder>();
	outerBorder->ApplyStyle(theme.panelBorder);
	outerBorder->SetChild(tabBar);

	root->AddChildAt(
		outerBorder,
		FVector2f(100.0f, 100.0f),
		FVector2f(520.0f, 620.0f));

	m_window->SetRoot(root);
	m_window->Resize(m_viewSize);

	CryLogAlways("[CryUI] TabBar Test UI Built");
}

FPointerEvent CCryUISystem::MakePointerEvent(bool leftDown, bool rightDown) const
{
	FPointerEvent evt;

	float x = 0.0f;
	float y = 0.0f;

	if (gEnv && gEnv->pHardwareMouse)
	{
		gEnv->pHardwareMouse->GetHardwareMouseClientPosition(&x, &y);
	}

	evt.screenPosition = FVector2f(x, y);
	evt.bLeftButtonDown = leftDown;
	evt.bRightButtonDown = rightDown;
	evt.wheelDelta = 0.0f;
	return evt;
}

bool CCryUISystem::OnInputEvent(const SInputEvent& event)
{
	if (!m_window)
		return false;

	if (event.deviceType != eIDT_Mouse)
		return false;

	switch (event.keyId)
	{
	case eKI_MouseX:
	case eKI_MouseY:
	{
		const FPointerEvent evt = MakePointerEvent();
		m_app.OnMouseMove(evt);
		return false;
	}

	case eKI_Mouse1:
	{
		if (event.state & eIS_Pressed)
		{
			const FPointerEvent evt = MakePointerEvent(true, false);
			m_app.OnMouseButtonDown(evt);
			return false;
		}
		else if (event.state & eIS_Released)
		{
			const FPointerEvent evt = MakePointerEvent(false, false);
			m_app.OnMouseButtonUp(evt);
			return false;
		}
		break;
	}

	case eKI_Mouse2:
	{
		if (event.state & eIS_Pressed)
		{
			const FPointerEvent evt = MakePointerEvent(false, true);
			m_app.OnMouseButtonDown(evt);
			return false;
		}
		else if (event.state & eIS_Released)
		{
			const FPointerEvent evt = MakePointerEvent(false, false);
			m_app.OnMouseButtonUp(evt);
			return false;
		}
		break;
	}

	case eKI_MouseWheelUp:
	{
		FPointerEvent evt = MakePointerEvent(false, false);
		evt.wheelDelta = 1.0f;
		m_app.OnMouseWheel(evt);
		return false;
	}

	case eKI_MouseWheelDown:
	{
		FPointerEvent evt = MakePointerEvent(false, false);
		evt.wheelDelta = -1.0f;
		m_app.OnMouseWheel(evt);
		return false;
	}

	default:
		break;
	}

	if (event.deviceType == eIDT_Keyboard && event.state == eIS_Pressed)
	{
		const EKeyCode key = MapInputKey(event.keyId);
		if (key != EKeyCode::Unknown)
		{
			FKeyEvent keyEvent;
			keyEvent.key = key;
			keyEvent.bPressed = true;
			m_app.OnKeyDown(keyEvent);
			return false;
		}

		// 先做最小字符输入：
		// 没有 Unicode 回调时，用 keyName 兜底支持 ASCII 单字符
		if (IsSingleAsciiKeyName(event.keyName.key))
		{
			FCharacterEvent charEvent;
			charEvent.codepoint = static_cast<uint32_t>(event.keyName[0]);
			m_app.OnChar(charEvent);
			return false;
		}
	}

	return false;
}

bool CCryUISystem::OnInputEventUI(const SUnicodeEvent& event)
{
	if (!m_window)
		return false;

	FCharacterEvent charEvent;
	charEvent.codepoint = event.inputChar;
	m_app.OnChar(charEvent);
	return false;
}

}