#include "StdAfx.h"
#include "CryUISystem.h"

#include "Rendering/IUIRenderer.h"
#include "Rendering/CryUIRenderer2D.h"
#include "Rendering/UIFontService.h"

#include <CryRenderer/ITexture.h>
#include <CryRenderer/IRenderer.h>
#include <CrySystem/ISystem.h>
#include <CrySystem/IProjectManager.h>
#include <CryInput/IHardwareMouse.h>

#include <algorithm>

namespace CryUI
{

static CryUI::EKeyCode MapInputKey(const EKeyId keyId)
{
	switch (keyId)
	{
	case eKI_Backspace: return CryUI::EKeyCode::Backspace;
	case eKI_Delete:    return CryUI::EKeyCode::DeleteKey;
	case eKI_Left:      return CryUI::EKeyCode::Left;
	case eKI_Right:     return CryUI::EKeyCode::Right;
	case eKI_Up:        return CryUI::EKeyCode::Up;
	case eKI_Down:      return CryUI::EKeyCode::Down;
	case eKI_Home:      return CryUI::EKeyCode::Home;
	case eKI_End:       return CryUI::EKeyCode::End;
	case eKI_Enter:     return CryUI::EKeyCode::Enter;
	case eKI_Escape:    return CryUI::EKeyCode::Escape;
	case eKI_Tab:       return CryUI::EKeyCode::Tab;
	case eKI_Space:     return CryUI::EKeyCode::Space;
	default:            return CryUI::EKeyCode::Unknown;
	}
}

static bool IsSingleAsciiKeyName(const string& keyName)
{
	return keyName.length() == 1;
}

CCryUISystem::CCryUISystem() = default;

CCryUISystem::~CCryUISystem()
{
	m_runtime.Shutdown();
	m_fontDebug.Shutdown();

	if (gEnv && gEnv->pInput)
	{
		gEnv->pInput->RemoveEventListener(this);
	}
}

void CCryUISystem::Initialize(int width, int height)
{
	m_viewSize = FVector2f(static_cast<float>(width), static_cast<float>(height));

	if (!CUIFontService::Get().Initialize())
	{
		CryLogAlways("[CryUI] Failed to initialize FreeType backend");
	}
	else
	{
		const char* assetPath = gEnv->pSystem->GetIProjectManager()->GetCurrentAssetDirectoryAbsolute();
		std::string fontPath(assetPath);
		const bool fontOk = CUIFontService::Get().RegisterFontFromFile(
			"DefaultUI",
			fontPath+"/UI/Fonts/AlibabPuHuiTi.ttf");

		CUIFontService::Get().SetDefaultFontName("DefaultUI");
		m_fontDebug.Initialize((fontPath + "/UI/Fonts/AlibabPuHuiTi.ttf").c_str());
		if (fontOk)
		{
			CryLogAlways("[CryUI] FreeType default UI font registered");
		}
		else
		{
			CryLogAlways("[CryUI] Failed to register FreeType UI font");
		}
	}

	auto pRenderer = std::make_unique<CCryUIRenderer2D>(&CUIFontService::Get());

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

int CCryUISystem::LoadIconTextureId(const char* path)
{
	if (!gEnv || !gEnv->pRenderer || !path || !path[0])
	{
		return 0;
	}

	ITexture* pTexture = gEnv->pRenderer->EF_LoadTexture(
		path,
		FT_DONT_STREAM | FT_DONT_RELEASE);

	if (!pTexture)
	{
		CryLogAlways("[CryUI] Failed to load tree icon: %s", path);
		return 0;
	}

	const int texId = pTexture->GetTextureID();
	CryLogAlways("[CryUI] Loaded tree icon: %s -> %d", path, texId);
	return texId;
}

void CCryUISystem::LoadTreeIcons()
{
	m_treeIcons.folder = LoadIconTextureId("Assets/UI/Icons/folder.dds");
	m_treeIcons.model = LoadIconTextureId("Assets/UI/Icons/model.dds");
	m_treeIcons.material = LoadIconTextureId("Assets/UI/Icons/material.dds");
	m_treeIcons.animation = LoadIconTextureId("Assets/UI/Icons/animation.dds");
	m_treeIcons.file = LoadIconTextureId("Assets/UI/Icons/file.dds");

	CryLogAlways(
		"[CryUI] Tree icons loaded: folder=%d model=%d material=%d animation=%d file=%d",
		m_treeIcons.folder,
		m_treeIcons.model,
		m_treeIcons.material,
		m_treeIcons.animation,
		m_treeIcons.file);
}

void CCryUISystem::Update(float deltaTime)
{
	m_runtime.Tick(deltaTime);
	m_app.Tick(deltaTime);

	if (m_renderer)
	{
		m_renderer->Render(m_app.GetDrawList());
	}

#if 0
	if (m_fontDebug.IsReady())
	{
		m_fontDebug.DrawText(48.0f, 48.0f, "FreeType Smoke Test", 30.0f, FColor(1.0f, 0.95f, 0.25f, 1.0f));
		m_fontDebug.DrawText(48.0f, 84.0f, u8"Ag 123555 ?", 28.0f, FColor(1, 1, 1, 1));
		m_fontDebug.DrawText(48.0f, 118.0f, u8"UTF8 sample: жа", 28.0f, FColor(0.85f, 0.92f, 1.0f, 1.0f));
	}
#endif
}

void CCryUISystem::BuildTestUI()
{
	BuildRuntimeTestUI();
}

void CCryUISystem::BuildDevToolsTestUI()
{
	BuildRuntimeTestUI();
}

void CCryUISystem::BuildRuntimeTestUI()
{
	m_runtime.Initialize(m_window.get(), m_viewSize, &m_uiEventBus);

	m_uiEventBus.EmitHealthChanged(72.0f, 100.0f);
	m_uiEventBus.EmitManaChanged(40.0f, 70.0f);
	m_uiEventBus.EmitQuestChanged("Reach the old ruins\nand investigate the entrance.");
	m_uiEventBus.EmitHintChanged("Press ESC to toggle pause menu");
}

FPointerEvent CCryUISystem::MakePointerEvent(bool leftDown, bool rightDown) const
{
	FPointerEvent evt;

	if (gEnv && gEnv->pHardwareMouse)
	{
		float x = 0.0f;
		float y = 0.0f;
		gEnv->pHardwareMouse->GetHardwareMouseClientPosition(&x, &y);

		evt.screenPosition = FVector2f(x, y);
	}
	else
	{
		evt.screenPosition = FVector2f(0.0f, 0.0f);
	}

	evt.bLeftButtonDown = leftDown;
	evt.bRightButtonDown = rightDown;
	evt.wheelDelta = 0.0f;

	return evt;
}

bool CCryUISystem::OnInputEvent(const SInputEvent& event)
{
	if (!m_window)
		return false;

	if (event.deviceType == eIDT_Mouse)
	{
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

		return false;
	}

	if (event.deviceType == eIDT_Keyboard && event.state == eIS_Pressed)
	{
		const EKeyCode key = MapInputKey(event.keyId);
		if (key != EKeyCode::Unknown)
		{
			FKeyEvent keyEvent;
			keyEvent.key = key;
			keyEvent.bPressed = true;

			if (m_runtime.HandlePauseMenuNavigationKey(keyEvent))
			{
				return false;
			}

			m_app.OnKeyDown(keyEvent);

			EUIAction action = EUIAction::None;
			if (m_uiActionMap.TryMapKeyDown(key, action))
			{
				m_uiEventBus.EmitUIAction(action);
			}

			return false;
		}

		if (IsSingleAsciiKeyName(event.keyName.key))
		{
			FCharacterEvent charEvent;
			charEvent.codepoint = static_cast<uint32_t>(event.keyName[0]);
			m_app.OnChar(charEvent);
			return false;
		}

		return false;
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