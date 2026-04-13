#include "StdAfx.h"
#include "CryUISystem.h"
#include "Widgets/SBorder.h"
#include "Widgets/SScrollBox.h"
#include "Widgets/SVerticalBox.h"
#include "Widgets/SEditableText.h"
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
	/*auto root = MakeShared<SCanvas>();

	auto panel = MakeShared<SVerticalBox>();

	auto title = MakeShared<STextBlock>();
	title->SetText("CryUI Panel");
	title->SetFontSize(24.0f);
	title->SetColor(FColor(1.0f, 1.0f, 1.0f, 1.0f));

	auto row = MakeShared<SHorizontalBox>();

	auto buttonA = MakeShared<SButton>();
	buttonA->SetOnClicked([]()
		{
			CryLogAlways("[CryUI] Button A Clicked");
		});
	{
		auto text = MakeShared<STextBlock>();
		text->SetText("Button A");
		buttonA->SetChild(text);
	}

	auto buttonB = MakeShared<SButton>();
	buttonB->SetOnClicked([]()
		{
			CryLogAlways("[CryUI] Button B Clicked");
		});
	{
		auto text = MakeShared<STextBlock>();
		text->SetText("Button B");
		buttonB->SetChild(text);
	}

	row->AddSlot(buttonA, FMargin(0.0f, 0.0f, 8.0f, 0.0f), EHorizontalBoxSizeRule::Auto, 1.0f, 120.0f);
	row->AddSlot(buttonB, FMargin(0.0f), EHorizontalBoxSizeRule::Auto, 1.0f, 120.0f);

	panel->AddSlot(title, FMargin(0.0f, 0.0f, 0.0f, 12.0f), EVerticalBoxSizeRule::Auto);
	panel->AddSlot(row, FMargin(0.0f, 0.0f, 0.0f, 12.0f), EVerticalBoxSizeRule::Auto, 1.0f, 40.0f);

	if (gEnv && gEnv->pRenderer)
	{
		ITexture* pWhite = gEnv->pRenderer->EF_LoadTexture(
			"%ENGINE%/EngineAssets/Textures/White.dds",
			FT_DONT_RELEASE | FT_DONT_STREAM);

		if (pWhite)
		{
			auto image = MakeShared<SImage>();
			image->SetTextureId(pWhite->GetTextureID());
			image->SetDesiredSize(FVector2f(64.0f, 64.0f));
			image->SetTintColor(FColor(0.2f, 0.7f, 1.0f, 1.0f));

			panel->AddSlot(image, FMargin(0.0f), EVerticalBoxSizeRule::Auto);

			auto clippedBorder = MakeShared<SBorder>();
			clippedBorder->SetPadding(FMargin(4.0f));
			clippedBorder->SetBorderThickness(1.0f);
			clippedBorder->SetBackgroundColor(FColor(0.12f, 0.12f, 0.15f, 0.95f));
			clippedBorder->SetBorderColor(FColor(0.4f, 0.4f, 0.5f, 1.0f));
			clippedBorder->SetClipToBounds(true);

			auto bigImage = MakeShared<SImage>();
			bigImage->SetTextureId(pWhite->GetTextureID());
			bigImage->SetDesiredSize(FVector2f(180.0f, 180.0f));
			bigImage->SetTintColor(FColor(1.0f, 0.2f, 0.2f, 1.0f));

			clippedBorder->SetChild(bigImage);

			root->AddChildAt(
				clippedBorder,
				FVector2f(500.0f, 100.0f),
				FVector2f(100.0f, 100.0f));
		}
	}

	auto border = MakeShared<SBorder>();
	border->SetPadding(FMargin(12.0f));
	border->SetBorderThickness(1.0f);
	border->SetBackgroundColor(FColor(0.10f, 0.10f, 0.12f, 0.95f));
	border->SetBorderColor(FColor(0.35f, 0.35f, 0.42f, 1.0f));
	border->SetChild(panel);

	root->AddChildAt(
		border,
		FVector2f(100.0f, 100.0f),
		FVector2f(360.0f, 260.0f));

	m_window->SetRoot(root);
	m_window->Resize(m_viewSize);

	CryLogAlways("[CryUI] Test UI Built");*/

	//auto root = MakeShared<SCanvas>();

	//auto list = MakeShared<SVerticalBox>();

	//for (int i = 0; i < 20; ++i)
	//{
	//	auto rowBorder = MakeShared<SBorder>();
	//	rowBorder->SetPadding(FMargin(8.0f));
	//	rowBorder->SetBorderThickness(1.0f);
	//	rowBorder->SetBackgroundColor(FColor(0.14f, 0.14f, 0.18f, 0.95f));
	//	rowBorder->SetBorderColor(FColor(0.32f, 0.32f, 0.38f, 1.0f));

	//	auto text = MakeShared<STextBlock>();
	//	text->SetFontSize(20.0f);

	//	char buffer[64];
	//	cry_sprintf(buffer, "Scroll Item %d", i + 1);
	//	text->SetText(buffer);

	//	rowBorder->SetChild(text);

	//	list->AddSlot(
	//		rowBorder,
	//		FMargin(0.0f, 0.0f, 0.0f, 8.0f),
	//		EVerticalBoxSizeRule::Auto,
	//		1.0f,
	//		40.0f);
	//}

	//auto scrollBox = MakeShared<SScrollBox>();
	//scrollBox->SetWheelScrollAmount(36.0f);
	////scrollBox->SetPageScrollFraction(0.9f);
	//scrollBox->SetScrollbarWidth(10.0f);
	//scrollBox->SetScrollbarPadding(3.0f);
	//scrollBox->SetMinThumbHeight(24.0f);
	//scrollBox->SetTrackColor(FColor(0.08f, 0.08f, 0.10f, 0.85f));
	//scrollBox->SetThumbColor(FColor(0.45f, 0.45f, 0.52f, 0.95f));
	//scrollBox->SetThumbHoverColor(FColor(0.65f, 0.65f, 0.75f, 1.0f));
	//scrollBox->SetReserveScrollbarSpace(true);
	//scrollBox->SetChild(list);

	//auto outer = MakeShared<SBorder>();
	//outer->SetPadding(FMargin(8.0f));
	//outer->SetBorderThickness(1.0f);
	//outer->SetBackgroundColor(FColor(0.08f, 0.08f, 0.10f, 0.96f));
	//outer->SetBorderColor(FColor(0.35f, 0.35f, 0.42f, 1.0f));
	//outer->SetChild(scrollBox);

	//root->AddChildAt(
	//	outer,
	//	FVector2f(100.0f, 100.0f),
	//	FVector2f(320.0f, 260.0f));

	//m_window->SetRoot(root);
	//m_window->Resize(m_viewSize);


	auto root = MakeShared<SCanvas>();

	auto panel = MakeShared<SVerticalBox>();

	auto title = MakeShared<STextBlock>();
	title->SetText("CryUI Input Test");
	title->SetFontSize(24.0f);

	auto input = MakeShared<SEditableText>();
	input->SetPlaceholderText("Enter name...");
	input->SetFontSize(18.0f);

	panel->AddSlot(title, FMargin(0.0f, 0.0f, 0.0f, 12.0f), EVerticalBoxSizeRule::Auto);
	panel->AddSlot(input, FMargin(0.0f), EVerticalBoxSizeRule::Auto, 1.0f, 36.0f);

	auto border = MakeShared<SBorder>();
	border->SetPadding(FMargin(12.0f));
	border->SetChild(panel);

	root->AddChildAt(
		border,
		FVector2f(100.0f, 100.0f),
		FVector2f(360.0f, 120.0f));

	m_window->SetRoot(root);
	m_window->Resize(m_viewSize);
	CryLogAlways("[CryUI] Test UI Built");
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