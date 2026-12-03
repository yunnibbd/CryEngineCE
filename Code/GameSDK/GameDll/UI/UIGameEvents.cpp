// Copyright 2012-2021 Crytek GmbH / Crytek Group. All rights reserved.

// -------------------------------------------------------------------------
//  File name:   UIGameEvents.cpp
//  Version:     v1.00
//  Created:     19/03/2012 by Paul Reindell.
//  Description: 
// -------------------------------------------------------------------------
//  History:
//
////////////////////////////////////////////////////////////////////////////
#include "StdAfx.h"
#include "UIGameEvents.h"

#include <CryGame/IGameFramework.h>
#include "Game.h"
#include "Actor.h"
#include "GameRules.h"
#include "UIManager.h"
#include "UIMenuEvents.h"
#include "GameUI/IGameUIService.h"

namespace GameEventsMigration
{
const GameUI::SBusinessValue* FindField(
	const GameUI::SBusinessEvent& event, uint64_t id)
{
	for (uint32_t i = 0; i < event.fieldCount; ++i)
	{
		if (event.pFields[i].id == id)
			return &event.pFields[i].value;
	}
	return nullptr;
}

string ReadText(const GameUI::SBusinessEvent& event, uint64_t id)
{
	const GameUI::SBusinessValue* const pValue = FindField(event, id);
	if (pValue == nullptr || pValue->type != GameUI::EBusinessValueType::Utf8 || pValue->pUtf8Value == nullptr)
		return string();
	return string(pValue->pUtf8Value, pValue->utf8Length);
}

bool ReadBool(const GameUI::SBusinessEvent& event, uint64_t id, bool defaultValue = false)
{
	const GameUI::SBusinessValue* const pValue = FindField(event, id);
	if (pValue == nullptr)
		return defaultValue;
	if (pValue->type == GameUI::EBusinessValueType::Boolean)
		return pValue->booleanValue;
	if (pValue->type == GameUI::EBusinessValueType::SignedInteger)
		return pValue->signedIntegerValue != 0;
	if (pValue->type == GameUI::EBusinessValueType::UnsignedInteger)
		return pValue->unsignedIntegerValue != 0;
	return defaultValue;
}

GameUI::IGameUIService* GetService()
{
	return g_pGame && g_pGame->GetUI() ? g_pGame->GetUI()->GetGameUIService() : nullptr;
}

void PublishResult(const char* operation, bool success)
{
	if (GameUI::IGameUIService* const ui = GetService())
	{
		const GameUI::SBusinessEventField fields[] = {
			{ GameUI::Field::Name, GameUI::SBusinessValue::Utf8(operation, static_cast<uint32>(strlen(operation))) },
			{ GameUI::Field::Result, GameUI::SBusinessValue::SignedInteger(success ? 1 : 0) },
		};
		ui->Publish(GameUI::Event::GameStateChanged, GameUI::Schema::State, fields, CRY_ARRAY_COUNT(fields));
	}
}
}

////////////////////////////////////////////////////////////////////////////
CUIGameEvents::CUIGameEvents()
	: m_pGameFramework(NULL)
	, m_pLevelSystem(NULL)
{
}

////////////////////////////////////////////////////////////////////////////
void CUIGameEvents::InitEventSystem()
{
	m_pGameFramework = gEnv->pGameFramework;
	m_pLevelSystem = m_pGameFramework ? m_pGameFramework->GetILevelSystem() : NULL;

	assert(m_pLevelSystem && m_pGameFramework);
	if (!m_pLevelSystem || !m_pGameFramework)
		return;

	if (GameUI::IGameUIService* const pService = GameEventsMigration::GetService())
	{
		m_commandSubscription = pService->Subscribe(GameUI::Event::ExecuteCommand,
			GameUI::Schema::Command, &CUIGameEvents::OnBusinessEvent, this);
	}
}

////////////////////////////////////////////////////////////////////////////
void CUIGameEvents::UnloadEventSystem()
{
	if (GameUI::IGameUIService* const pService = GameEventsMigration::GetService())
		pService->Unsubscribe(m_commandSubscription);
	m_commandSubscription.Reset();
}

void CUIGameEvents::OnBusinessEvent(const GameUI::SBusinessEvent& event, void* pUserData)
{
	CUIGameEvents* const pThis = static_cast<CUIGameEvents*>(pUserData);
	if (pThis == nullptr)
		return;

	const string command = GameEventsMigration::ReadText(event, GameUI::Field::Name);
	if (command == "Game.LoadLevel")
	{
		const string levelName = GameEventsMigration::ReadText(event, GameUI::Field::LevelName);
		const string gameRules = GameEventsMigration::ReadText(event, GameUI::Field::GameRules);
		pThis->OnLoadLevel(levelName.c_str(),
			GameEventsMigration::ReadBool(event, GameUI::Field::Server), gameRules.c_str());
	}
	else if (command == "Game.ReloadLevel") pThis->OnReloadLevel();
	else if (command == "Game.Save") pThis->OnSaveGame(GameEventsMigration::ReadBool(event, GameUI::Field::Resume));
	else if (command == "Game.Load") pThis->OnLoadGame(GameEventsMigration::ReadBool(event, GameUI::Field::Resume));
	else if (command == "Game.Pause") pThis->OnPauseGame();
	else if (command == "Game.Resume") pThis->OnResumeGame();
	else if (command == "Game.ClosePauseMenu")
	{
		if (CUIMenuEvents* const pMenu = UIEvents::Get<CUIMenuEvents>())
			pMenu->DisplayIngameMenu(false);
	}
	else if (command == "Game.ReturnToMenu")
	{
		if (CUIMenuEvents* const pMenu = UIEvents::Get<CUIMenuEvents>())
			pMenu->DisplayIngameMenu(false);
		if (!gEnv->IsEditor() && pThis->m_pGameFramework != nullptr)
			pThis->m_pGameFramework->ExecuteCommandNextFrame("disconnect");
	}
	else if (command == "Game.Exit") pThis->OnExitGame();
	else if (command == "Game.Start") pThis->OnStartGame();
}


////////////////////////////////////////////////////////////////////////////
// ui events
///////////////////////////////////////////////////////////////////////////////////////////////////////////
void CUIGameEvents::OnLoadLevel( const char* mapname, bool isServer, const char* gamerules )
{
	if (gEnv->IsEditor()) return;
	const string command = string().Format("map %s%s", mapname, isServer ? " s" : "");
	if (!g_pGame->GetUI()->QueueLevelLoad(command))
		return;

	ICVar* pGameRulesVar = gEnv->pConsole->GetCVar("sv_GameRules");
	if (pGameRulesVar) pGameRulesVar->Set( gamerules );
	if ( m_pGameFramework->IsGamePaused() )
		m_pGameFramework->PauseGame(false, true);
}

///////////////////////////////////////////////////////////////////////////////////////////////////////////
void CUIGameEvents::OnReloadLevel()
{
	if (gEnv->IsEditor()) return;

	ILevelInfo* pLevel = m_pLevelSystem->GetCurrentLevel();
	if (pLevel)
	{
		m_pGameFramework->ExecuteCommandNextFrame(string().Format("map %s", pLevel->GetName()));
		if ( m_pGameFramework->IsGamePaused() )
			m_pGameFramework->PauseGame(false, true);
	}
}

///////////////////////////////////////////////////////////////////////////////////////////////////////////
void CUIGameEvents::OnSaveGame(bool shouldResume)
{
	if (gEnv->IsEditor())
		return;
	bool saved = false;
	if (!gEnv->bMultiplayer && m_pGameFramework->CanSave())
	{
		const auto name = m_pGameFramework->CreateSaveGameName();
		saved = !name.empty() && m_pGameFramework->SaveGame(name.c_str(), false, true, eSGR_Command);
	}
	GameEventsMigration::PublishResult("Game.SaveCompleted", saved);
	if (saved && shouldResume)
		if (CUIMenuEvents* menu = UIEvents::Get<CUIMenuEvents>())
			menu->DisplayIngameMenu(false);
}

///////////////////////////////////////////////////////////////////////////////////////////////////////////
void CUIGameEvents::OnLoadGame(bool shouldResume)
{
	if (gEnv->IsEditor())
		return;
	ELoadGameResult result = eLGR_Failed;
	const string name = g_pGame->GetLastSaveGame();
	if (!gEnv->bMultiplayer && !name.empty())
	{
		const bool quick = m_pLevelSystem->GetCurrentLevel() != nullptr;
		result = m_pGameFramework->LoadGame(name.c_str(), quick);
		if (result == eLGR_CantQuick_NeedFullLoad)
			result = m_pGameFramework->LoadGame(name.c_str(), false);
	}
	GameEventsMigration::PublishResult("Game.LoadCompleted", result == eLGR_Ok);
	if (result == eLGR_Ok && shouldResume)
		if (CUIMenuEvents* menu = UIEvents::Get<CUIMenuEvents>())
			menu->DisplayIngameMenu(false);
}

///////////////////////////////////////////////////////////////////////////////////////////////////////////
void CUIGameEvents::OnPauseGame()
{
	if (gEnv->IsEditor()) return;

	m_pGameFramework->PauseGame(true, true);
}

///////////////////////////////////////////////////////////////////////////////////////////////////////////
void CUIGameEvents::OnResumeGame()
{
	if (gEnv->IsEditor()) return;

	m_pGameFramework->PauseGame(false, true);
}

///////////////////////////////////////////////////////////////////////////////////////////////////////////
void CUIGameEvents::OnExitGame()
{
	if (gEnv->IsEditor()) return;

	gEnv->pSystem->Quit();
}

///////////////////////////////////////////////////////////////////////////////////////////////////////////
void CUIGameEvents::OnStartGame()
{
	if (gEnv->IsEditor()) return;

	gEnv->pSystem->GetISystemEventDispatcher()->OnSystemEvent(ESYSTEM_EVENT_LEVEL_GAMEPLAY_START, 0, 0);
}

///////////////////////////////////////////////////////////////////////////////////////////////////////////
REGISTER_UI_EVENTSYSTEM( CUIGameEvents );
