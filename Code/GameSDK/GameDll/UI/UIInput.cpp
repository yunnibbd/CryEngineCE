// Copyright 2010-2021 Crytek GmbH / Crytek Group. All rights reserved.

// -------------------------------------------------------------------------
//  File name:   UIInput.cpp
//  Version:     v1.00
//  Created:     17/9/2010 by Paul Reindell.
//  Description: 
// -------------------------------------------------------------------------
//  History:
//
////////////////////////////////////////////////////////////////////////////
#include "StdAfx.h"
#include "UIInput.h"
#include "UIMenuEvents.h"
#include "UIManager.h"
#include "GameUI/IGameUIService.h"

#include "Game.h"
#include "GameActions.h"

TActionHandler<CUIInput> CUIInput::s_actionHandler;

///////////////////////////////////////////////////////////////////////////////////////////////////////////
CUIInput::CUIInput()
{
}

namespace
{
void PublishInputEvent(const char* name, int activationMode, float amount)
{
	if (g_pGame == nullptr || name == nullptr)
		return;

	if (CUIManager* const pUI = g_pGame->GetUI())
	{
		if (GameUI::IGameUIService* const pService = pUI->GetGameUIService())
		{
			const GameUI::SBusinessEventField fields[] = {
				{ GameUI::Field::Name, GameUI::SBusinessValue::Utf8(name, static_cast<uint32_t>(strlen(name))) },
				{ GameUI::Field::ActivationMode, GameUI::SBusinessValue::SignedInteger(activationMode) },
				{ GameUI::Field::Amount, GameUI::SBusinessValue::Number(amount) }
			};
			pService->Publish(GameUI::Event::InputChanged, GameUI::Schema::Command, fields, CRY_ARRAY_COUNT(fields));
		}
	}
}

void PublishKeyboardEvent(const char* name, const char* value)
{
	if (g_pGame == nullptr || name == nullptr)
		return;

	if (CUIManager* const pUI = g_pGame->GetUI())
	{
		if (GameUI::IGameUIService* const pService = pUI->GetGameUIService())
		{
			const char* const safeValue = value != nullptr ? value : "";
			const GameUI::SBusinessEventField fields[] = {
				{ GameUI::Field::Name, GameUI::SBusinessValue::Utf8(name, static_cast<uint32_t>(strlen(name))) },
				{ GameUI::Field::Value, GameUI::SBusinessValue::Utf8(safeValue, static_cast<uint32_t>(strlen(safeValue))) }
			};
			pService->Publish(GameUI::Event::InputChanged, GameUI::Schema::Command, fields, CRY_ARRAY_COUNT(fields));
		}
	}
}
}

///////////////////////////////////////////////////////////////////////////////////////////////////////////
CUIInput::~CUIInput()
{
}

///////////////////////////////////////////////////////////////////////////////////////////////////////////
void CUIInput::Shutdown()
{
	s_actionHandler.Clear();
}

///////////////////////////////////////////////////////////////////////////////////////////////////////////
void CUIInput::InitEventSystem()
{
	if ( !g_pGame->GetIGameFramework()
		|| !g_pGame->GetIGameFramework()->GetIActionMapManager() )
	{
		return;
	}

	// set up the handlers
	if (s_actionHandler.GetNumHandlers() == 0)
	{
		#define ADD_HANDLER(action, func) s_actionHandler.AddHandler(actions.action, &CUIInput::func)
		const CGameActions& actions = g_pGame->Actions();

		ADD_HANDLER(ui_toggle_pause, OnActionTogglePause);
		ADD_HANDLER(ui_start_pause, OnActionStartPause);

		ADD_HANDLER(ui_up, OnActionUp);
		ADD_HANDLER(ui_down, OnActionDown);
		ADD_HANDLER(ui_left, OnActionLeft);	
		ADD_HANDLER(ui_right, OnActionRight);

		ADD_HANDLER(ui_click, OnActionClick);	
		ADD_HANDLER(ui_back, OnActionBack);	

		ADD_HANDLER(ui_confirm, OnActionConfirm);	
		ADD_HANDLER(ui_reset, OnActionReset);	
		ADD_HANDLER(menu_scoreboard_open, OnActionGameHud);
		ADD_HANDLER(menu_scoreboard_close, OnActionGameHud);
		ADD_HANDLER(hud_openchat, OnActionGameHud);

		#undef ADD_HANDLER
	}

	IActionMapManager* pAMMgr = g_pGame->GetIGameFramework()->GetIActionMapManager();
	if (pAMMgr)
	{
		pAMMgr->AddAlwaysActionListener(shared_from_this());
	}

}

///////////////////////////////////////////////////////////////////////////////////////////////////////////
void CUIInput::UnloadEventSystem()
{
	if (g_pGame && g_pGame->GetIGameFramework())
	{
		IActionMapManager* pAMMgr = g_pGame->GetIGameFramework()->GetIActionMapManager();
		if (pAMMgr)
		{
			pAMMgr->RemoveAlwaysActionListener(shared_from_this());
		}
	}
}

///////////////////////////////////////////////////////////////////////////////////////////////////////////
void CUIInput::KeyboardCancelled()
{
	PublishKeyboardEvent("KeyboardCancelled", "");
}

///////////////////////////////////////////////////////////////////////////////////////////////////////////
void CUIInput::KeyboardFinished(const char *pInString)
{
	PublishKeyboardEvent("KeyboardFinished", pInString);
}

///////////////////////////////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////// UI Functions ////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////////////
void CUIInput::OnDisplayVirtualKeyboard( const char* title, const char* initialStr, int maxchars )
{
	if (gEnv->pSystem)
	{
		if (IPlatformOS* const pPlatformOS = gEnv->pSystem->GetPlatformOS())
			pPlatformOS->KeyboardStart(0, IPlatformOS::KbdFlag_Default, title, initialStr, maxchars, this);
	}
}

///////////////////////////////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////// Actions /////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////////////
void CUIInput::OnActionInput( const ActionId& action, int activationMode, float value )
{
	s_actionHandler.Dispatch( this, 0, action, activationMode, value );
}

///////////////////////////////////////////////////////////////////////////////////////////////////////////
bool CUIInput::OnAction( const ActionId& action, int activationMode, float value, const SInputEvent &inputEvent )
{
	return s_actionHandler.Dispatch( this, 0, action, activationMode, value );
}

///////////////////////////////////////////////////////////////////////////////////////////////////////////
bool CUIInput::OnActionTogglePause(EntityId entityId, const ActionId& actionId, int activationMode, float value)
{
	if (!(activationMode & eAAM_OnPress))
		return true;
	CUIMenuEvents* pMenuEvents = UIEvents::Get<CUIMenuEvents>();
	if (g_pGame->GetIGameFramework()->IsGameStarted() && pMenuEvents)
	{
		const bool bIsIngameMenu = pMenuEvents->IsIngameMenuStarted();
		pMenuEvents->DisplayIngameMenu(!bIsIngameMenu);
	}
	return true;
}

///////////////////////////////////////////////////////////////////////////////////////////////////////////
bool CUIInput::OnActionStartPause(EntityId entityId, const ActionId& actionId, int activationMode, float value)
{
	if (!(activationMode & eAAM_OnPress))
		return true;
	CUIMenuEvents* pMenuEvents = UIEvents::Get<CUIMenuEvents>();
	if (g_pGame->GetIGameFramework()->IsGameStarted() && pMenuEvents && !pMenuEvents->IsIngameMenuStarted())
	{
			pMenuEvents->DisplayIngameMenu(true);
	}
	return true;
}

bool CUIInput::OnActionGameHud(EntityId entityId, const ActionId& action, int activationMode, float value)
{
	if (!gEnv->bMultiplayer || !g_pGame->IsGameActive())
		return false;
	const CGameActions& actions = g_pGame->Actions();
	if (action == actions.menu_scoreboard_open && (activationMode & (eAAM_OnPress | eAAM_OnHold)))
		PublishInputEvent("Hud.ShowScoreboard", activationMode, value);
	else if (action == actions.menu_scoreboard_close && (activationMode & eAAM_OnRelease))
		PublishInputEvent("Hud.HideScoreboard", activationMode, value);
	else if (action == actions.hud_openchat && (activationMode & eAAM_OnPress))
		PublishInputEvent("Hud.OpenChat", activationMode, value);
	return true;
}


///////////////////////////////////////////////////////////////////////////////////////////////////////////
bool CUIInput::OnActionUp(EntityId entityId, const ActionId& actionId, int activationMode, float value)
{
	PublishInputEvent("Up", activationMode, value);
	return true;
}

///////////////////////////////////////////////////////////////////////////////////////////////////////////
bool CUIInput::OnActionDown(EntityId entityId, const ActionId& actionId, int activationMode, float value)
{
	PublishInputEvent("Down", activationMode, value);
	return true;
}

///////////////////////////////////////////////////////////////////////////////////////////////////////////
bool CUIInput::OnActionLeft(EntityId entityId, const ActionId& actionId, int activationMode, float value)
{
	PublishInputEvent("Left", activationMode, value);
	return true;
}

///////////////////////////////////////////////////////////////////////////////////////////////////////////
bool CUIInput::OnActionRight(EntityId entityId, const ActionId& actionId, int activationMode, float value)
{
	PublishInputEvent("Right", activationMode, value);
	return true;
}

///////////////////////////////////////////////////////////////////////////////////////////////////////////
bool CUIInput::OnActionClick(EntityId entityId, const ActionId& actionId, int activationMode, float value)
{
	PublishInputEvent("Action", activationMode, value);
	return true;
}

///////////////////////////////////////////////////////////////////////////////////////////////////////////
bool CUIInput::OnActionBack(EntityId entityId, const ActionId& actionId, int activationMode, float value)
{
	PublishInputEvent("Back", activationMode, value);
	return true;
}

///////////////////////////////////////////////////////////////////////////////////////////////////////////
bool CUIInput::OnActionConfirm(EntityId entityId, const ActionId& actionId, int activationMode, float value)
{
	PublishInputEvent("Confirm", activationMode, value);
	return true;
}

///////////////////////////////////////////////////////////////////////////////////////////////////////////
bool CUIInput::OnActionReset(EntityId entityId, const ActionId& actionId, int activationMode, float value)
{
	PublishInputEvent("Reset", activationMode, value);
	return true;
}

///////////////////////////////////////////////////////////////////////////////////////////////////////////
void CUIInput::ExclusiveControllerDisconnected()
{
	PublishInputEvent("ExclusiveControllerDisconnected", eAAM_OnPress, 1.0f);
}

///////////////////////////////////////////////////////////////////////////////////////////////////////////
REGISTER_UI_EVENTSYSTEM( CUIInput );
