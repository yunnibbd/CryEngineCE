// Copyright 2011-2021 Crytek GmbH / Crytek Group. All rights reserved.

// -------------------------------------------------------------------------
//  File name:   UIMultiPlayer.cpp
//  Version:     v1.00
//  Created:     26/8/2011 by Paul Reindell.
//  Description: 
// -------------------------------------------------------------------------
//  History:
//
////////////////////////////////////////////////////////////////////////////
#include "StdAfx.h"
#include "UIMultiPlayer.h"

#include <CryGame/IGameFramework.h>
#include "Game.h"
#include "Actor.h"
#include "GameRules.h"
#include "UIManager.h"
#include "GameUI/IGameUIService.h"
#include "Network/Lobby/GameLobby.h"
#include "GameRulesModules/IGameRulesPlayerStatsModule.h"
#include "GameRulesModules/IGameRulesPlayerStatsModule.h"

////////////////////////////////////////////////////////////////////////////
CUIMultiPlayer::CUIMultiPlayer()
	: m_LocalPlayerName("Dude")
{
}

namespace UIMultiPlayerMigration
{
using TBusinessField = Cry::FairyGUI::SFairyGuiBusinessEventField;
using TBusinessValue = Cry::FairyGUI::SFairyGuiBusinessValue;

GameUI::IGameUIService* GetService()
{
	if (g_pGame)
	{
		if (CUIManager* const pUI = g_pGame->GetUI())
			return pUI->GetGameUIService();
	}
	return nullptr;
}

TBusinessField MakeTextField(uint64_t id, const char* value)
{
	const char* const safeValue = value != nullptr ? value : "";
	return { id, TBusinessValue::Utf8(safeValue, static_cast<uint32_t>(strlen(safeValue))) };
}

TBusinessField MakeIntegerField(uint64_t id, int64_t value)
{
	return { id, TBusinessValue::SignedInteger(value) };
}

void PublishLobby(const TBusinessField* pFields, uint32_t fieldCount)
{
	if (GameUI::IGameUIService* const pService = GetService())
		pService->Publish(GameUI::Event::LobbyChanged, GameUI::Schema::State, pFields, fieldCount);
}

const Cry::FairyGUI::SFairyGuiBusinessValue* FindField(
	const Cry::FairyGUI::SFairyGuiBusinessEvent& event, uint64_t id)
{
	for (uint32_t i = 0; i < event.fieldCount; ++i)
	{
		if (event.pFields[i].id == id)
			return &event.pFields[i].value;
	}
	return nullptr;
}

string ReadText(const Cry::FairyGUI::SFairyGuiBusinessEvent& event, uint64_t id)
{
	const Cry::FairyGUI::SFairyGuiBusinessValue* const pValue = FindField(event, id);
	if (pValue == nullptr || pValue->type != Cry::FairyGUI::EFairyGuiBusinessValueType::Utf8 || pValue->pUtf8Value == nullptr)
		return string();
	return string(pValue->pUtf8Value, pValue->utf8Length);
}
}

////////////////////////////////////////////////////////////////////////////
void CUIMultiPlayer::InitEventSystem()
{
	ICVar* pServerVar = gEnv->pConsole->GetCVar("cl_serveraddr");
	m_ServerName = pServerVar ? pServerVar->GetString() : "";
	if (m_ServerName == "")
		m_ServerName = "localhost";

	if (GameUI::IGameUIService* const pService = UIMultiPlayerMigration::GetService())
	{
		m_commandSubscription = pService->Subscribe(GameUI::Event::ExecuteCommand,
			GameUI::Schema::Command, &CUIMultiPlayer::OnBusinessEvent, this);
	}
}

////////////////////////////////////////////////////////////////////////////
void CUIMultiPlayer::UnloadEventSystem()
{
	if (GameUI::IGameUIService* const pService = UIMultiPlayerMigration::GetService())
		pService->Unsubscribe(m_commandSubscription);
	m_commandSubscription.Reset();
}

////////////////////////////////////////////////////////////////////////////
void CUIMultiPlayer::Reset()
{
	m_Players.clear();
}

////////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////
// ui functions
void CUIMultiPlayer::EnteredGame()
{
	const Cry::FairyGUI::SFairyGuiBusinessEventField fields[] =
	{
		UIMultiPlayerMigration::MakeTextField(GameUI::Field::Name, "Multiplayer.EnteredGame")
	};
	UIMultiPlayerMigration::PublishLobby(fields, CRY_ARRAY_COUNT(fields));
}

////////////////////////////////////////////////////////////////////////////
void CUIMultiPlayer::PlayerJoined(EntityId playerid, const string& name)
{
	CryLogAlways("[CUIMultiPlayer] PlayerJoined %i %s", playerid, name.c_str() );

	m_Players[playerid].name = name;

	if (gEnv->pGameFramework->GetClientActorId() == playerid)
	{
		SubmitNewName();
		return;
	}

	const Cry::FairyGUI::SFairyGuiBusinessEventField fields[] =
	{
		UIMultiPlayerMigration::MakeTextField(GameUI::Field::Name, "Multiplayer.PlayerJoined"),
		UIMultiPlayerMigration::MakeIntegerField(GameUI::Field::EntityId, playerid),
		UIMultiPlayerMigration::MakeTextField(GameUI::Field::Value, name.c_str())
	};
	UIMultiPlayerMigration::PublishLobby(fields, CRY_ARRAY_COUNT(fields));
}

////////////////////////////////////////////////////////////////////////////
void CUIMultiPlayer::UpdateScoreBoardItem(EntityId playerid, const string& name, int kills, int deaths, const string& team)
{
	const Cry::FairyGUI::SFairyGuiBusinessEventField fields[] =
	{
		UIMultiPlayerMigration::MakeTextField(GameUI::Field::Name, "Multiplayer.ScoreBoardItemUpdated"),
		UIMultiPlayerMigration::MakeIntegerField(GameUI::Field::EntityId, playerid),
		UIMultiPlayerMigration::MakeTextField(GameUI::Field::Value, name.c_str()),
		UIMultiPlayerMigration::MakeIntegerField(GameUI::Field::Kills, kills),
		UIMultiPlayerMigration::MakeIntegerField(GameUI::Field::Deaths, deaths),
		UIMultiPlayerMigration::MakeTextField(GameUI::Field::Context, team.c_str())
	};
	UIMultiPlayerMigration::PublishLobby(fields, CRY_ARRAY_COUNT(fields));
}

////////////////////////////////////////////////////////////////////////////
void CUIMultiPlayer::PlayerLeft(EntityId playerid, const string& name)
{
	CryLogAlways("[CUIMultiPlayer] PlayerLeft %i %s", playerid, name.c_str() );

	if (gEnv->pGameFramework->GetClientActorId() == playerid)
		return;

	// fix up player id in case that the entity was already removed and the Network was not able to resolve entity id
	if (playerid == 0)
	{
		for (TPlayers::const_iterator it = m_Players.begin(); it != m_Players.end(); ++it)
		{
			if (it->second.name == name)
			{
				playerid = it->first;
			}
		}
	}

#if defined(USE_CRY_ASSERT)
	const bool ok = stl::member_find_and_erase(m_Players, playerid);
 	assert( ok );
#else
	stl::member_find_and_erase(m_Players, playerid);
#endif

	const Cry::FairyGUI::SFairyGuiBusinessEventField fields[] =
	{
		UIMultiPlayerMigration::MakeTextField(GameUI::Field::Name, "Multiplayer.PlayerLeft"),
		UIMultiPlayerMigration::MakeIntegerField(GameUI::Field::EntityId, playerid),
		UIMultiPlayerMigration::MakeTextField(GameUI::Field::Value, name.c_str())
	};
	UIMultiPlayerMigration::PublishLobby(fields, CRY_ARRAY_COUNT(fields));
}

////////////////////////////////////////////////////////////////////////////
void CUIMultiPlayer::PlayerKilled(EntityId playerid, EntityId shooterid)
{
	const string playerName = GetPlayerNameById(playerid);
	const string shooterName = GetPlayerNameById(shooterid);
	const Cry::FairyGUI::SFairyGuiBusinessEventField fields[] =
	{
		UIMultiPlayerMigration::MakeTextField(GameUI::Field::Name, "Multiplayer.PlayerKilled"),
		UIMultiPlayerMigration::MakeIntegerField(GameUI::Field::EntityId, playerid),
		UIMultiPlayerMigration::MakeTextField(GameUI::Field::Value, playerName.c_str()),
		UIMultiPlayerMigration::MakeIntegerField(GameUI::Field::RelatedEntityId, shooterid),
		UIMultiPlayerMigration::MakeTextField(GameUI::Field::Context, shooterName.c_str())
	};
	UIMultiPlayerMigration::PublishLobby(fields, CRY_ARRAY_COUNT(fields));
}

////////////////////////////////////////////////////////////////////////////
void CUIMultiPlayer::PlayerRenamed(EntityId playerid, const string& newName)
{
	CryLogAlways("[CUIMultiPlayer] PlayerRenamed %i %s", playerid, newName.c_str() );

	m_Players[playerid].name = newName;

	const Cry::FairyGUI::SFairyGuiBusinessEventField fields[] =
	{
		UIMultiPlayerMigration::MakeTextField(GameUI::Field::Name, "Multiplayer.PlayerRenamed"),
		UIMultiPlayerMigration::MakeIntegerField(GameUI::Field::EntityId, playerid),
		UIMultiPlayerMigration::MakeTextField(GameUI::Field::Value, newName.c_str())
	};
	UIMultiPlayerMigration::PublishLobby(fields, CRY_ARRAY_COUNT(fields));
}

void CUIMultiPlayer::OnChatReceived(EntityId senderId, int teamFaction, const char* message)
{
	const string playerName = GetPlayerNameById(senderId);
	const Cry::FairyGUI::SFairyGuiBusinessEventField fields[] =
	{
		UIMultiPlayerMigration::MakeTextField(GameUI::Field::Name, "Multiplayer.ChatMessageReceived"),
		UIMultiPlayerMigration::MakeIntegerField(GameUI::Field::EntityId, senderId),
		UIMultiPlayerMigration::MakeTextField(GameUI::Field::Context, playerName.c_str()),
		UIMultiPlayerMigration::MakeTextField(GameUI::Field::Value, message),
		UIMultiPlayerMigration::MakeIntegerField(GameUI::Field::TeamFaction, teamFaction)
	};
	UIMultiPlayerMigration::PublishLobby(fields, CRY_ARRAY_COUNT(fields));
}

////////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////
void CUIMultiPlayer::RequestPlayers()
{
	IActorIteratorPtr actors = gEnv->pGameFramework->GetIActorSystem()->CreateActorIterator();
	while (IActor* pActor = actors->Next())
	{
		if (pActor->IsPlayer() && m_Players.find(pActor->GetEntityId()) == m_Players.end())
		{
			PlayerJoined(pActor->GetEntityId(), pActor->GetEntity()->GetName());
		}
	}
}

////////////////////////////////////////////////////////////////////////////
void CUIMultiPlayer::GetPlayerName()
{
	const Cry::FairyGUI::SFairyGuiBusinessEventField fields[] =
	{
		UIMultiPlayerMigration::MakeTextField(GameUI::Field::Name, "Multiplayer.PlayerName"),
		UIMultiPlayerMigration::MakeTextField(GameUI::Field::Value, m_LocalPlayerName.c_str())
	};
	UIMultiPlayerMigration::PublishLobby(fields, CRY_ARRAY_COUNT(fields));
}

////////////////////////////////////////////////////////////////////////////
void CUIMultiPlayer::RequestUpdatedScores()
{
	CGameRules* pGameRules = g_pGame->GetGameRules();
	if (!pGameRules)
		return;
	IGameRulesPlayerStatsModule* pPlayerStats = pGameRules->GetPlayerStatsModule();
	int statCount = pPlayerStats->GetNumPlayerStats();
	
	for (int i = 0; i < statCount; i++)
	{
		const SGameRulesPlayerStat* pPlayerStat = pPlayerStats->GetNthPlayerStats(i);
		UpdateScoreBoardItem(pPlayerStat->playerId, GetPlayerNameById(pPlayerStat->playerId), pPlayerStat->kills, pPlayerStat->deaths, GetPlayerTeamById(pPlayerStat->playerId));
	}
}

////////////////////////////////////////////////////////////////////////////
void CUIMultiPlayer::SetPlayerName( const string& newname )
{
	m_LocalPlayerName = newname;
	SubmitNewName();
}

////////////////////////////////////////////////////////////////////////////
void CUIMultiPlayer::ConnectToServer( const string& server )
{
	if (gEnv->IsEditor()) return;

	m_ServerName = server;
	g_pGame->GetIGameFramework()->ExecuteCommandNextFrame(string().Format("connect %s", server.c_str()));
}

////////////////////////////////////////////////////////////////////////////
void CUIMultiPlayer::GetServerName()
{
	const Cry::FairyGUI::SFairyGuiBusinessEventField fields[] =
	{
		UIMultiPlayerMigration::MakeTextField(GameUI::Field::Name, "Multiplayer.ServerName"),
		UIMultiPlayerMigration::MakeTextField(GameUI::Field::Value, m_ServerName.c_str())
	};
	UIMultiPlayerMigration::PublishLobby(fields, CRY_ARRAY_COUNT(fields));
}

////////////////////////////////////////////////////////////////////////////
void CUIMultiPlayer::OnSendChatMessage( const string& message )
{
	//chat to all
#if ENABLE_CHAT_MESSAGES
	CGameLobby* lobby = g_pGame->GetGameLobby();
	if(lobby)
	{
		lobby->SendChatMessage(false, message.c_str());
	}
#endif
}

////////////////////////////////////////////////////////////////////////////
void CUIMultiPlayer::OnBusinessEvent(
	const Cry::FairyGUI::SFairyGuiBusinessEvent& event, void* pUserData)
{
	CUIMultiPlayer* const pThis = static_cast<CUIMultiPlayer*>(pUserData);
	if (pThis == nullptr)
		return;

	const string command = UIMultiPlayerMigration::ReadText(event, GameUI::Field::Name);
	if (command == "Multiplayer.GetPlayers")
		pThis->RequestPlayers();
	else if (command == "Multiplayer.GetPlayerName")
		pThis->GetPlayerName();
	else if (command == "Multiplayer.RequestUpdatedScores")
		pThis->RequestUpdatedScores();
	else if (command == "Multiplayer.SetPlayerName")
		pThis->SetPlayerName(UIMultiPlayerMigration::ReadText(event, GameUI::Field::Value));
	else if (command == "Multiplayer.ConnectToServer")
		pThis->ConnectToServer(UIMultiPlayerMigration::ReadText(event, GameUI::Field::Value));
	else if (command == "Multiplayer.GetServerName")
		pThis->GetServerName();
	else if (command == "Multiplayer.SendChatMessage")
		pThis->OnSendChatMessage(UIMultiPlayerMigration::ReadText(event, GameUI::Field::Value));
}


////////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////
void CUIMultiPlayer::SubmitNewName()
{
	if (m_LocalPlayerName.empty())
		return;

	INetChannel* pNetChannel = g_pGame->GetIGameFramework()->GetClientChannel();
	if (pNetChannel && pNetChannel->GetNickname() && strcmp(pNetChannel->GetNickname(), m_LocalPlayerName.c_str()) == 0 )
		return;

	CActor* pLocalPlayer = (CActor*) g_pGame->GetIGameFramework()->GetClientActor();
	if (pLocalPlayer && g_pGame->GetGameRules())
		g_pGame->GetGameRules()->RenamePlayer( pLocalPlayer, m_LocalPlayerName.c_str() );
};

////////////////////////////////////////////////////////////////////////////
string CUIMultiPlayer::GetPlayerNameById( EntityId playerid )
{
	TPlayers::const_iterator it = m_Players.find(playerid);
	if (it != m_Players.end() )
	{
		return it->second.name;
	}

	IEntity* pEntity = gEnv->pEntitySystem->GetEntity(playerid);
	return pEntity ? pEntity->GetName() : "<UNDEFINED>";
}

////////////////////////////////////////////////////////////////////////////
string CUIMultiPlayer::GetPlayerTeamById( EntityId playerid )
{
	IGameFramework * const pGameFramework = gEnv->pGameFramework;
	IActorSystem * const pActorSystem = pGameFramework ? pGameFramework->GetIActorSystem() : NULL;
	IActor * const pActor = pActorSystem ? pActorSystem->GetActor(playerid) : NULL;
	if (pActor)
	{
		const int teamId = pActor->GetTeamId();
		if (teamId > 0)
		{
			IGameRulesSystem * const pGameRulesSystem = pGameFramework ? pGameFramework->GetIGameRulesSystem() : NULL;
			IGameRules * const pGameRules = pGameRulesSystem ? pGameRulesSystem->GetCurrentGameRules() : NULL;
			const char * const pTeamName = pGameRules ? pGameRules->GetTeamName(teamId) : NULL;
			if (pTeamName)
			{
				return pTeamName;
			}
		}
	}

	return string();
}

////////////////////////////////////////////////////////////////////////////
void CUIMultiPlayer::LoadProfile(IPlayerProfile* pProfile)
{
	pProfile->GetAttribute( "mp_username", m_LocalPlayerName);
	pProfile->GetAttribute( "mp_server",  m_ServerName);

	// override if setup in system cfg
	if (ICVar* pServerVar = gEnv->pConsole->GetCVar("cl_serveraddr"))
	{
		const string serverName = pServerVar->GetString();
		if (!serverName.empty())
			m_ServerName = serverName;
	}
}

////////////////////////////////////////////////////////////////////////////
void CUIMultiPlayer::SaveProfile(IPlayerProfile* pProfile) const
{
	pProfile->SetAttribute( "mp_username", m_LocalPlayerName);
	pProfile->SetAttribute( "mp_server",  m_ServerName);
}

////////////////////////////////////////////////////////////////////////////
void CUIMultiPlayer::OnEntityKilled( const HitInfo &hitInfo )
{
	PlayerKilled(hitInfo.targetId, hitInfo.shooterId);
}

////////////////////////////////////////////////////////////////////////////
REGISTER_UI_EVENTSYSTEM( CUIMultiPlayer );
