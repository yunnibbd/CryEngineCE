// Copyright 2011-2021 Crytek GmbH / Crytek Group. All rights reserved.

// -------------------------------------------------------------------------
//  File name:   UIMenuEvents.cpp
//  Version:     v1.00
//  Created:     21/11/2011 by Paul Reindell.
//  Description: 
// -------------------------------------------------------------------------
//  History:
//
////////////////////////////////////////////////////////////////////////////
#include "StdAfx.h"
#include "UIMenuEvents.h"

#include "Game.h"
#include "UIManager.h"
#include "GameUI/IGameUIService.h"
#include <ILevelSystem.h>

////////////////////////////////////////////////////////////////////////////
CUIMenuEvents::CUIMenuEvents()
	: m_bIsIngameMenuStarted(false)
{
}

////////////////////////////////////////////////////////////////////////////
void CUIMenuEvents::InitEventSystem()
{
}

////////////////////////////////////////////////////////////////////////////
void CUIMenuEvents::UnloadEventSystem()
{
}

////////////////////////////////////////////////////////////////////////////
void CUIMenuEvents::Reset()
{
	DisplayIngameMenu(false);
}

////////////////////////////////////////////////////////////////////////////
void CUIMenuEvents::DisplayIngameMenu(bool bDisplay)
{
	if (m_bIsIngameMenuStarted == bDisplay) return;

	m_bIsIngameMenuStarted = bDisplay;
	if (bDisplay)
		StartIngameMenu();
	else
		StopIngameMenu();
}

////////////////////////////////////////////////////////////////////////////
// ui events
////////////////////////////////////////////////////////////////////////////
void CUIMenuEvents::StartIngameMenu()
{
	if (!gEnv->bMultiplayer && !gEnv->IsEditor())
	{
		g_pGame->GetIGameFramework()->PauseGame( true, true );
	}

	IActionMapManager* pAmMgr = g_pGame->GetIGameFramework()->GetIActionMapManager();
	if (pAmMgr)
	{
		pAmMgr->Enable(true);
		pAmMgr->EnableFilter("only_ui", true);
	}

	if (CUIManager* const pUI = g_pGame->GetUI())
	{
		if (GameUI::IGameUIService* const pService = pUI->GetGameUIService())
		{
			const Cry::FairyGUI::SFairyGuiBusinessEventField fields[] = {
				{ GameUI::Field::Name, Cry::FairyGUI::SFairyGuiBusinessValue::Utf8Literal("InGameMenu") }
			};
			pService->Publish(GameUI::Event::OpenScreen, GameUI::Schema::Screen, fields, CRY_ARRAY_COUNT(fields));
		}
	}
}

////////////////////////////////////////////////////////////////////////////
void CUIMenuEvents::StopIngameMenu()
{
	if (!gEnv->bMultiplayer && !gEnv->IsEditor())
	{
		g_pGame->GetIGameFramework()->PauseGame( false, true );
	}

	IActionMapManager* pAmMgr = g_pGame->GetIGameFramework()->GetIActionMapManager();
	if (pAmMgr)
	{
		pAmMgr->EnableFilter("only_ui", false);
	}

	if (CUIManager* const pUI = g_pGame->GetUI())
	{
		if (GameUI::IGameUIService* const pService = pUI->GetGameUIService())
		{
			const Cry::FairyGUI::SFairyGuiBusinessEventField fields[] = {
				{ GameUI::Field::Name, Cry::FairyGUI::SFairyGuiBusinessValue::Utf8Literal("InGameMenu") }
			};
			pService->Publish(GameUI::Event::CloseScreen, GameUI::Schema::Screen, fields, CRY_ARRAY_COUNT(fields));
		}
	}
}

////////////////////////////////////////////////////////////////////////////
REGISTER_UI_EVENTSYSTEM( CUIMenuEvents );
