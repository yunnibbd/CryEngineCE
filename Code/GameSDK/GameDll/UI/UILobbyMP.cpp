// Copyright 2012-2021 Crytek GmbH / Crytek Group. All rights reserved.

// -------------------------------------------------------------------------
//  File name:   UILobbyMP.cpp
//  Version:     v1.00
//  Created:     08/06/2012 by Michiel Meesters.
//  Description: 
// -------------------------------------------------------------------------
//  History:
//
////////////////////////////////////////////////////////////////////////////
#include "StdAfx.h"
#include "UILobbyMP.h"

#include <CryGame/IGameFramework.h>
#include "Actor.h"
#include "Game.h"
#include "GameCVars.h"
#include "GameRules.h"
#include "Network/Lobby/GameLobby.h"
#include "Network/Lobby/GameBrowser.h"
#include "Network/Lobby/GameLobbyData.h"
#include "Network/Lobby/GameLobbyManager.h"
#include <CryCore/Platform/IPlatformOS.h>
#include <CryLobby/ICryLobby.h>
#include <CryLobby/ICryReward.h>
#include <CryLobby/ICryFriends.h>
#include <CryLobby/ICryVoice.h>
#include "Network/Squad/SquadManager.h"
#include "UIManager.h"
#include "GameUI/IGameUIService.h"

static CUILobbyMP *pUILObbyMP = NULL;
static std::map<int, std::vector<CryUserID> > m_FriendsMap; // containerId -> friendList with userID's for invites

namespace LobbyMigration
{
using TField = GameUI::SBusinessEventField;
using TValue = GameUI::SBusinessValue;

GameUI::IGameUIService* GetService()
{
	return g_pGame && g_pGame->GetUI() ? g_pGame->GetUI()->GetGameUIService() : nullptr;
}

TField Text(uint64_t id, const char* value)
{
	const char* const safe = value ? value : "";
	return { id, TValue::Utf8(safe, static_cast<uint32_t>(strlen(safe))) };
}

TField Integer(uint64_t id, int64_t value) { return { id, TValue::SignedInteger(value) }; }
TField Unsigned(uint64_t id, uint64_t value) { return { id, TValue::UnsignedInteger(value) }; }
TField Boolean(uint64_t id, bool value) { return { id, TValue::Boolean(value) }; }

void Publish(const TField* pFields, uint32_t count)
{
	if (GameUI::IGameUIService* const pService = GetService())
		pService->Publish(GameUI::Event::LobbyChanged, GameUI::Schema::State, pFields, count);
}

void PublishResult(const char* name, ECryLobbyError result)
{
	const TField fields[] = { Text(GameUI::Field::Name, name), Integer(GameUI::Field::Result, result) };
	Publish(fields, CRY_ARRAY_COUNT(fields));
}

ICryStats* GetOnlineStats()
{
	ICryLobby* lobby = gEnv->pNetwork ? gEnv->pNetwork->GetLobby() : nullptr;
	ICryLobbyService* service = lobby ? lobby->GetLobbyService(eCLS_Online) : nullptr;
	return service ? service->GetStats() : nullptr;
}

const TValue* Find(const GameUI::SBusinessEvent& event, uint64_t id)
{
	for (uint32_t i = 0; i < event.fieldCount; ++i)
		if (event.pFields[i].id == id)
			return &event.pFields[i].value;
	return nullptr;
}

string ReadText(const GameUI::SBusinessEvent& event, uint64_t id)
{
	const TValue* const pValue = Find(event, id);
	if (!pValue || pValue->type != GameUI::EBusinessValueType::Utf8 || !pValue->pUtf8Value)
		return string();
	return string(pValue->pUtf8Value, pValue->utf8Length);
}

int64_t ReadInteger(const GameUI::SBusinessEvent& event, uint64_t id, int64_t fallback = 0)
{
	const TValue* const pValue = Find(event, id);
	if (!pValue) return fallback;
	if (pValue->type == GameUI::EBusinessValueType::SignedInteger) return pValue->signedIntegerValue;
	if (pValue->type == GameUI::EBusinessValueType::UnsignedInteger) return static_cast<int64_t>(pValue->unsignedIntegerValue);
	if (pValue->type == GameUI::EBusinessValueType::Number) return static_cast<int64_t>(pValue->numberValue);
	return fallback;
}

bool ReadBool(const GameUI::SBusinessEvent& event, uint64_t id, bool fallback = false)
{
	const TValue* const pValue = Find(event, id);
	if (!pValue) return fallback;
	if (pValue->type == GameUI::EBusinessValueType::Boolean) return pValue->booleanValue;
	return ReadInteger(event, id, fallback ? 1 : 0) != 0;
}

std::vector<string> SplitPipe(const char* values)
{
	std::vector<string> result;
	const string input = values ? values : "";
	size_t begin = 0;
	while (begin <= input.length())
	{
		const size_t end = input.find('|', begin);
		result.push_back(input.substr(begin, end == string::npos ? string::npos : end - begin));
		if (end == string::npos) break;
		begin = end + 1;
	}
	return result;
}
}

////////////////////////////////////////////////////////////////////////////
CUILobbyMP::CUILobbyMP()
{
	pUILObbyMP = this;
}

////////////////////////////////////////////////////////////////////////////
void CUILobbyMP::InitEventSystem()
{
	pUILObbyMP = this;
	if (GameUI::IGameUIService* const pService = LobbyMigration::GetService())
		m_commandSubscription = pService->Subscribe(GameUI::Event::ExecuteCommand,
			GameUI::Schema::Command, &CUILobbyMP::OnBusinessEvent, this);
}

////////////////////////////////////////////////////////////////////////////
void CUILobbyMP::UnloadEventSystem()
{
	if (GameUI::IGameUIService* const pService = LobbyMigration::GetService())
		pService->Unsubscribe(m_commandSubscription);
	m_commandSubscription.Reset();
	if (pUILObbyMP == this)
		pUILObbyMP = nullptr;
}

////////////////////////////////////////////////////////////////////////////
void CUILobbyMP::Reset()
{
}

////////////////////////////////////////////////////////////////////////////
// ui events
////////////////////////////////////////////////////////////////////////////

////////////////////////////////////////////////////////////////////////////
void CUILobbyMP::ServerFound(SCrySessionSearchResult session, string sServerName)
{
	char sessionId[CRYSESSIONID_STRINGLEN] = {};
	if (session.m_id)
		session.m_id->AsCStr(sessionId, sizeof(sessionId));
	const char* map = "";
	for (uint32 i = 0; i < session.m_data.m_numData; ++i)
		if (session.m_data.m_data[i].m_id == LID_MATCHDATA_MAP)
		{
			map = GameLobbyData::GetMapFromHash(session.m_data.m_data[i].m_int32, "");
			break;
		}
	const LobbyMigration::TField fields[] = {
		LobbyMigration::Text(GameUI::Field::Name, "Lobby.ServerFound"),
		LobbyMigration::Integer(GameUI::Field::ServerId, static_cast<int64_t>(m_FoundServers.size())),
		LobbyMigration::Text(GameUI::Field::Value, sServerName.c_str()),
		LobbyMigration::Text(GameUI::Field::SessionId, sessionId),
		LobbyMigration::Text(GameUI::Field::LevelName, map),
		LobbyMigration::Integer(GameUI::Field::PlayerCount, session.m_numFilledSlots),
		LobbyMigration::Integer(GameUI::Field::PlayerCapacity, session.m_data.m_numPublicSlots + session.m_data.m_numPrivateSlots),
		LobbyMigration::Integer(GameUI::Field::Ping, session.m_ping)
	};
	LobbyMigration::Publish(fields, CRY_ARRAY_COUNT(fields));
	m_FoundServers.push_back(session);
}

////////////////////////////////////////////////////////////////////////////
void CUILobbyMP::PlayerListReturn()
{
	CGameLobby* const pGameLobby = g_pGame->GetGameLobby();
	if (!pGameLobby)
		return;
	const SSessionNames sessions = pGameLobby->GetSessionNames();
	for (uint i = 0; i < sessions.Size(); ++i)
	{
		const SSessionNames::SSessionName& player = sessions.m_sessionNames[i];
		const LobbyMigration::TField fields[] = {
			LobbyMigration::Text(GameUI::Field::Name, "Lobby.Player"),
			LobbyMigration::Integer(GameUI::Field::Index, i),
			LobbyMigration::Text(GameUI::Field::PlayerName, player.m_name),
			LobbyMigration::Unsigned(GameUI::Field::PlayerId, player.m_conId.m_uid)
		};
		LobbyMigration::Publish(fields, CRY_ARRAY_COUNT(fields));
	}
	const LobbyMigration::TField completed[] = {
		LobbyMigration::Text(GameUI::Field::Name, "Lobby.PlayerListCompleted"),
		LobbyMigration::Integer(GameUI::Field::EntryCount, sessions.Size())
	};
	LobbyMigration::Publish(completed, CRY_ARRAY_COUNT(completed));
}

////////////////////////////////////////////////////////////////////////////
void CUILobbyMP::InviteAccepted()
{
	const LobbyMigration::TField fields[] = { LobbyMigration::Text(GameUI::Field::Name, "Lobby.InviteAccepted") };
	LobbyMigration::Publish(fields, CRY_ARRAY_COUNT(fields));
}

////////////////////////////////////////////////////////////////////////////
void CUILobbyMP::SearchStarted()
{
	const LobbyMigration::TField fields[] = { LobbyMigration::Text(GameUI::Field::Name, "Lobby.SearchStarted") };
	LobbyMigration::Publish(fields, CRY_ARRAY_COUNT(fields));
}

////////////////////////////////////////////////////////////////////////////
void CUILobbyMP::SearchCompleted(ECryLobbyError result)
{
	LobbyMigration::PublishResult("Lobby.SearchCompleted", result);
}

////////////////////////////////////////////////////////////////////////////
void CUILobbyMP::ShowLoadingDialog(const  char* sLoadingDialog)
{
	const LobbyMigration::TField fields[] = {
		LobbyMigration::Text(GameUI::Field::Name, "Lobby.ShowLoadingDialog"),
		LobbyMigration::Text(GameUI::Field::Value, sLoadingDialog)
	};
	LobbyMigration::Publish(fields, CRY_ARRAY_COUNT(fields));
};

////////////////////////////////////////////////////////////////////////////
void CUILobbyMP::HideLoadingDialog(const  char* sLoadingDialog)
{
	const LobbyMigration::TField fields[] = {
		LobbyMigration::Text(GameUI::Field::Name, "Lobby.HideLoadingDialog"),
		LobbyMigration::Text(GameUI::Field::Value, sLoadingDialog)
	};
	LobbyMigration::Publish(fields, CRY_ARRAY_COUNT(fields));
};

////////////////////////////////////////////////////////////////////////////
void CUILobbyMP::UpdateNatType()
{
	CGameBrowser *pGameBrowser = g_pGame->GetGameBrowser();
	if(pGameBrowser)
	{
		string natString = pGameBrowser->GetNatTypeString();
		const LobbyMigration::TField fields[] = {
			LobbyMigration::Text(GameUI::Field::Name, "Lobby.NatTypeUpdated"),
			LobbyMigration::Text(GameUI::Field::Value, natString.c_str())
		};
		LobbyMigration::Publish(fields, CRY_ARRAY_COUNT(fields));
	}
}

void CUILobbyMP::OnBusinessEvent(const GameUI::SBusinessEvent& event, void* pUserData)
{
	CUILobbyMP* const pThis = static_cast<CUILobbyMP*>(pUserData);
	if (!pThis) return;
	const string command = LobbyMigration::ReadText(event, GameUI::Field::Name);
	if (command == "Lobby.HostGame")
		pThis->HostGame(LobbyMigration::ReadBool(event, GameUI::Field::Lan), LobbyMigration::ReadText(event, GameUI::Field::MapPath), LobbyMigration::ReadText(event, GameUI::Field::GameRules));
	else if (command == "Lobby.JoinGame") pThis->JoinGame(static_cast<unsigned int>(LobbyMigration::ReadInteger(event, GameUI::Field::ServerId)));
	else if (command == "Lobby.MutePlayer") pThis->MutePlayer(static_cast<int>(LobbyMigration::ReadInteger(event, GameUI::Field::PlayerId)), LobbyMigration::ReadBool(event, GameUI::Field::Muted));
	else if (command == "Lobby.LeaveGame") pThis->LeaveGame();
	else if (command == "Lobby.SetMultiplayer") pThis->SetMultiplayer(LobbyMigration::ReadBool(event, GameUI::Field::Enabled));
	else if (command == "Lobby.LockController") pThis->LockController(LobbyMigration::ReadBool(event, GameUI::Field::Enabled));
	else if (command == "Lobby.SearchGames") pThis->SearchGames(LobbyMigration::ReadBool(event, GameUI::Field::Lan));
	else if (command == "Lobby.AwardTrophy") pThis->AwardTrophy(static_cast<int>(LobbyMigration::ReadInteger(event, GameUI::Field::TrophyId)));
	else if (command == "Lobby.GetPlayerList") pThis->GetPlayerList();
	else if (command == "Lobby.ReadLeaderboard") pThis->ReadLeaderBoard(static_cast<int>(LobbyMigration::ReadInteger(event, GameUI::Field::LeaderboardId)), static_cast<int>(LobbyMigration::ReadInteger(event, GameUI::Field::Mode)), static_cast<int>(LobbyMigration::ReadInteger(event, GameUI::Field::EntryCount)));
	else if (command == "Lobby.RegisterLeaderboard") pThis->RegisterLeaderBoard(LobbyMigration::ReadText(event, GameUI::Field::Value), static_cast<int>(LobbyMigration::ReadInteger(event, GameUI::Field::LeaderboardId)), static_cast<int>(LobbyMigration::ReadInteger(event, GameUI::Field::ColumnCount)));
	else if (command == "Lobby.WriteLeaderboard")
	{
		const string values = LobbyMigration::ReadText(event, GameUI::Field::Columns);
		pThis->WriteLeaderBoard(static_cast<int>(LobbyMigration::ReadInteger(event, GameUI::Field::LeaderboardId)), values.c_str());
	}
	else if (command == "Lobby.GetFriends") pThis->GetFriends(static_cast<int>(LobbyMigration::ReadInteger(event, GameUI::Field::ContainerId)));
	else if (command == "Lobby.InviteFriend") pThis->InviteFriends(static_cast<int>(LobbyMigration::ReadInteger(event, GameUI::Field::ContainerId)), static_cast<int>(LobbyMigration::ReadInteger(event, GameUI::Field::FriendIndex)));
	else if (command == "Lobby.GetUserStats") pThis->GetUserStats();
}

////////////////////////////////////////////////////////////////////////////
// ui functions
////////////////////////////////////////////////////////////////////////////

//////////////////////////////////////////////////////////////////////////
void CUILobbyMP::JoinGame(unsigned int sessionID)
{
	bool result = false;

	CGameLobby *pGameLobby = g_pGame->GetGameLobby();
	CGameLobbyManager *pGameLobbyMgr = g_pGame->GetGameLobbyManager();
	CSquadManager *pSquadMgr = g_pGame->GetSquadManager();

	if(pGameLobbyMgr)
	{
		pGameLobbyMgr->SetMultiplayer(true);
	}

	if(pSquadMgr)
	{
		pSquadMgr->SetMultiplayer(true);
	}

	if(pGameLobby && m_FoundServers.size() > sessionID)
	{
		if (!pGameLobby->IsOnlineGame())
		{
			SetMultiplayer(true);
			g_pGame->EnsureLobbySessionHandler();
		}
		result = pGameLobby->JoinServer(m_FoundServers[sessionID].m_id, m_FoundServers[sessionID].m_data.m_name, CryMatchMakingInvalidConnectionUID, false);
	}

	return;
}

//////////////////////////////////////////////////////////////////////////
void CUILobbyMP::HostGame(bool bLan, string sMapPath, string sGameRules)
{
	if (CGameLobbyManager* pGameLobbyManager = g_pGame->GetGameLobbyManager())
	{
		pGameLobbyManager->SetMultiplayer(true);
	}

	if (CSquadManager* pSquadManager = g_pGame->GetSquadManager())
	{
		pSquadManager->SetMultiplayer(true);
	}

	if (CGameLobby* pGameLobby = g_pGame->GetGameLobby())
	{
		CGameLobby::SetLobbyService(bLan ? eCLS_LAN : eCLS_Online);
		if (bLan)
		{
			SetMultiplayer(true);
			g_pGame->EnsureLobbySessionHandler();
		}
				
		if(!g_pGame->GetIGameFramework()->GetIGameRulesSystem()->HaveGameRules(sGameRules))
		{
			 sGameRules = "DeathMatch";
		}

		pGameLobby->CreateSessionFromSettings(sGameRules, sMapPath);
	}
}

////////////////////////////////////////////////////////////////////////////
void CUILobbyMP::SearchGames(bool bLan)
{
	//Clear results
	m_FoundServers.clear();
	
	CGameBrowser *pGameBrowser = g_pGame->GetGameBrowser();
	if (pGameBrowser)
	{
		if(bLan)
			CGameLobby::SetLobbyService(eCLS_LAN);
		else
			CGameLobby::SetLobbyService(eCLS_Online);

		pGameBrowser->StartSearchingForServers();
	}
	else
		SearchCompleted(eCLE_ServiceNotSupported);
}

////////////////////////////////////////////////////////////////////////////
void CUILobbyMP::GetPlayerList()
{
	PlayerListReturn();
}

////////////////////////////////////////////////////////////////////////////
void CUILobbyMP::MutePlayer(int playerId, bool mute)
{
	CGameLobby* pGameLobby = g_pGame->GetGameLobby();
	SSessionNames sessions = pGameLobby->GetSessionNames();

	SSessionNames::SSessionName player = sessions.m_sessionNames[playerId];

	if(gEnv->pNetwork->GetLobby() && gEnv->pNetwork->GetLobby()->GetVoice())
	{
		gEnv->pNetwork->GetLobby()->GetVoice()->MuteLocalPlayer(0, mute);
	}
}

////////////////////////////////////////////////////////////////////////////
void CUILobbyMP::LeaveGame()
{
	CGameLobby* pGameLobby = g_pGame->GetGameLobby();
	if (pGameLobby)
	{
    	pGameLobby->LeaveSession(true, true);
		pGameLobby->SetMatchmakingGame(false);
	}
}

////////////////////////////////////////////////////////////////////////////
void CUILobbyMP::AwardTrophy(int trophy)
{
	ICryLobby* pLobby = gEnv->pNetwork->GetLobby();
	unsigned int user = g_pGame->GetExclusiveControllerDeviceIndex();
	if(user != IPlatformOS::Unknown_User)
	{
		uint32 achievementId = trophy;

		//-- Award() only puts awards into a queue to be awarded.
		//-- This code here only asserts that the award was added to the queue successfully, not if the award was successfully unlocked.
		//-- Function has been modified for a CryLobbyTaskId, callback and callback args parameters, similar to most other lobby functions,
		//-- to allow for callback to trigger when the award is successfully unlocked (eCLE_Success) or failed to unlock (eCLE_InternalError).
		//-- In the case of trying to unlock an award that has already been unlocked, the callback will return eCLE_Success.
		//-- Successful return value of the Award function has been changed from incorrect eCRE_Awarded to more sensible eCRE_Queued.
	
		//achievements are only for online lobbies
		if(pLobby && pLobby->GetLobbyService(eCLS_Online) && pLobby->GetLobbyService(eCLS_Online)->GetReward())
		{
			pLobby->GetLobbyService(eCLS_Online)->GetReward()->Award(user, achievementId, NULL, NULL, NULL);
		}
	}
}

////////////////////////////////////////////////////////////////////////////
void CUILobbyMP::RegisterLeaderBoard(string leaderboardName, int leaderBoardIdx, int nrOfColumns)
{
	ICryLobby *Lobby = gEnv->pNetwork->GetLobby();
	ICryLobbyService *Service = (Lobby) ? Lobby->GetLobbyService(eCLS_Online) : NULL;
	ICryStats *pStats = (Service != NULL) ? Service->GetStats() : NULL;

	if(!pStats)
	{
		CryWarning( VALIDATOR_MODULE_GAME, VALIDATOR_ERROR, "CUILobbyMP::RegisterLeaderBoard: online Stats/Service not available");
		return;
	}
	
	ECryLobbyError Error;

	SCryStatsLeaderBoardUserColumn* columns = new SCryStatsLeaderBoardUserColumn[nrOfColumns];
	for (int i = 0; i < nrOfColumns; i++)
	{
		columns[i].columnID = i;
		columns[i].data.m_type = eCLUDT_Int32;
	}

	SCryStatsLeaderBoardWrite leaderboards;
	leaderboards.id = leaderBoardIdx;
	leaderboards.data.numColumns = nrOfColumns;
	leaderboards.data.pColumns = columns;

	pStats->RegisterLeaderboardNameIdPair(leaderboardName, leaderBoardIdx);
	Error = pStats->StatsRegisterLeaderBoards(&leaderboards, 1, NULL, CUILobbyMP::RegisterLeaderboardCB, NULL);

	delete [] columns;
}

////////////////////////////////////////////////////////////////////////////
void CUILobbyMP::GetFriends(int containerIdx)
{
	//Retrieve friendlist
	ICryFriends* pFriends = gEnv->pNetwork->GetLobby()->GetFriends();
	unsigned int user = g_pGame->GetExclusiveControllerDeviceIndex();
	if(pFriends)
	{
		pFriends->FriendsGetFriendsList(user, 0, 10, NULL, CUILobbyMP::GetFriendsCB, (void*)((EXPAND_PTR)containerIdx));
	}
}

////////////////////////////////////////////////////////////////////////////
void CUILobbyMP::GetFriendsCB(CryLobbyTaskID taskID, ECryLobbyError error, SFriendInfo* pFriendInfo, uint32 numFriends, void* pArg)
{
	if(error == eCLE_Success)
	{
		int containerIdx = (int)((TRUNCATE_PTR)pArg);

		IFlowSystemContainerPtr pContainer = gEnv->pFlowSystem->GetContainer(containerIdx);
		if (pContainer)
		{
			std::vector<CryUserID> userIDList;
			for (int i = 0; i < numFriends; i++)
			{
				// load up container
				TFlowInputData name;
				name.Set(string(pFriendInfo[i].name));
				pContainer->AddItem(name);
				userIDList.push_back(pFriendInfo[i].userID);
			}
			m_FriendsMap[containerIdx] = userIDList;
			
			if (pUILObbyMP)
			{
				const LobbyMigration::TField fields[] = {
					LobbyMigration::Text(GameUI::Field::Name, "Lobby.GetFriendsCompleted"),
					LobbyMigration::Integer(GameUI::Field::ContainerId, containerIdx),
					LobbyMigration::Integer(GameUI::Field::EntryCount, numFriends)
				};
				LobbyMigration::Publish(fields, CRY_ARRAY_COUNT(fields));
			}
		}
		else
		{
			CryWarning(VALIDATOR_MODULE_GAME, VALIDATOR_WARNING, "Provided container not found, no friends stored");
		}
	}
}

////////////////////////////////////////////////////////////////////////////
void CUILobbyMP::InviteFriends(int containerIdx, int friendIdx)
{
	unsigned int user = g_pGame->GetExclusiveControllerDeviceIndex();
	ICryFriends* pFriends = gEnv->pNetwork->GetLobby()->GetFriends();
	IFlowSystemContainerPtr pContainer = gEnv->pFlowSystem->GetContainer(containerIdx);

	// assume they send the userId - should be a string
	string userId;
	if(pContainer)
		pContainer->GetItem(friendIdx).GetValueWithConversion(userId);

	CrySessionHandle handle = g_pGame->GetGameLobby()->GetCurrentSessionHandle();

#if !defined(EXCLUDE_NORMAL_LOG)
	ECryLobbyError error = pFriends->FriendsSendGameInvite(user, handle, &(m_FriendsMap[containerIdx][friendIdx]), 1, NULL, CUILobbyMP::InviteFriendsCB, NULL);
	CryLog("UILobbyMP: Sending friend invite to: %s, error: %d", userId.c_str(), error);
#else
	pFriends->FriendsSendGameInvite(user, handle, &(m_FriendsMap[containerIdx][friendIdx]), 1, NULL, CUILobbyMP::InviteFriendsCB, NULL);
#endif
}

////////////////////////////////////////////////////////////////////////////
void CUILobbyMP::InviteFriendsCB(CryLobbyTaskID taskID, ECryLobbyError error, void* pArg)
{
	CryLog("UILobbyMP: Sending friend invite callback error: %d", error);
}

////////////////////////////////////////////////////////////////////////////
void CUILobbyMP::RegisterLeaderboardCB(CryLobbyTaskID TaskID, ECryLobbyError Error, void *Arg)
{
	if (Error > eCLE_SuccessContinue)
		CryWarning(VALIDATOR_MODULE_GAME, VALIDATOR_ERROR, "CUILobbyMP::RegisterLeaderboardCB: Failed to register, code: %i", Error);
}


////////////////////////////////////////////////////////////////////////////
void CUILobbyMP::WriteLeaderBoard(int leaderboardIdx, const char* values)
{
	ICryLobby *Lobby = gEnv->pNetwork->GetLobby();
	CGameLobby* pGameLobby = g_pGame->GetGameLobby();
	ICryLobbyService *Service = (Lobby) ? Lobby->GetLobbyService(eCLS_Online) : NULL;
	ICryStats *Stats = (Service != NULL) ? Service->GetStats() : NULL;

	if(!Stats)
	{
		CryWarning( VALIDATOR_MODULE_GAME, VALIDATOR_ERROR, "CUILobbyMP::WriteLeaderBoard: online Stats/Service not available");
		return;
	}
	
	ECryLobbyError Error;

	const std::vector<string> args = LobbyMigration::SplitPipe(values);
	const int nrOfArgs = static_cast<int>(args.size());

	if(nrOfArgs < 1)
	{
		CryWarning( VALIDATOR_MODULE_GAME, VALIDATOR_ERROR, "CUILobbyMP::WriteLeaderBoard: not enough arguments provided (minimum 1 required)");
		return;
	}

	SCryStatsLeaderBoardUserColumn* columns = NULL;
	if(nrOfArgs > 1)
	{
		// skip score (first element) from the list
		columns = new SCryStatsLeaderBoardUserColumn[nrOfArgs-1];
		for(int i = 0; i < nrOfArgs-1; i++)
		{
			columns[i].columnID = i;
			columns[i].data.m_int32 = atoi(args[i + 1].c_str());
			columns[i].data.m_type = eCLUDT_Int32;	
		}
	}

	SCryStatsLeaderBoardWrite leaderboard;
	leaderboard.id = leaderboardIdx;
	leaderboard.data.numColumns = nrOfArgs-1;
	leaderboard.data.pColumns = columns;
	leaderboard.data.score.score.m_int32 = atoi(args[0].c_str());
	leaderboard.data.score.score.m_type = eCLUDT_Int32;
	leaderboard.data.score.id = 0;

	Error = Stats->StatsWriteLeaderBoards(pGameLobby->GetCurrentSessionHandle(), 0, &leaderboard, 1, NULL, CUILobbyMP::WriteLeaderboardCallback, this);

	if(columns)
	{
		delete [] columns;
	}
}

////////////////////////////////////////////////////////////////////////////
void CUILobbyMP::WriteLeaderboardCallback(CryLobbyTaskID TaskID, ECryLobbyError Error, void *Arg)
{
	if (Error > eCLE_SuccessContinue)
		GameWarning("CQuerySystem::WriteLeaderboardCallback: Failed to write, code: %i", Error);
}

////////////////////////////////////////////////////////////////////////////
void CUILobbyMP::ReadLeaderBoard(int leaderboardIdx, int mode, int nrOfEntries)
{
	ICryStats* stats = LobbyMigration::GetOnlineStats();
	if (!stats)
	{
		LobbyMigration::PublishResult("Lobby.LeaderboardCompleted", eCLE_ServiceNotSupported);
		return;
	}
	const uint32 count = clamp_tpl(nrOfEntries, 1, 100);
	const ECryLobbyError error = mode == 0
	    ? stats->StatsReadLeaderBoardByRankForUser(leaderboardIdx, 1, count, nullptr, ReadLeaderBoardCB, nullptr)
	    : stats->StatsReadLeaderBoardByRankForRange(leaderboardIdx, 1, count, nullptr, ReadLeaderBoardCB, nullptr);
	if (error != eCLE_Success)
		LobbyMigration::PublishResult("Lobby.LeaderboardCompleted", error);
}

////////////////////////////////////////////////////////////////////////////
void CUILobbyMP::ReadLeaderBoardCB(CryLobbyTaskID TaskID, ECryLobbyError Error, SCryStatsLeaderBoardReadResult *Result, void *Arg)
{
	if (Error != eCLE_Success || !Result)
	{
		LobbyMigration::PublishResult("Lobby.LeaderboardCompleted", Error);
		return;
	}

	for (int i = 0; i < Result->numRows; i++)
	{
		int32 score	= 0;

		switch(Result->pRows[i].data.score.score.m_type)
		{
			case eCLUDT_Int64:
				{
					score = (int32)Result->pRows[i].data.score.score.m_int64;
				}
				break;
			case eCLUDT_Int32:
				{
					score = Result->pRows[i].data.score.score.m_int32;
				}
				break;
			default:
				{
					CryWarning( VALIDATOR_MODULE_GAME, VALIDATOR_ERROR, "CUILobbyMP: Leaderboard read fail, column type not supported (only int32/int64)");
				}
		}

		string customColumns;
		
		for (int j = 0; j < Result->pRows[i].data.numColumns; j++)
		{
			int columnVal = 0;

			switch(Result->pRows[i].data.pColumns[j].data.m_type)
			{
				case eCLUDT_Int64:
					{
						columnVal = (int32)Result->pRows[i].data.pColumns[j].data.m_int64;
					}
					break;
				case eCLUDT_Int32:
					{
						columnVal = Result->pRows[i].data.pColumns[j].data.m_int32;
					}
					break;
				default:
					{
						CryWarning( VALIDATOR_MODULE_GAME, VALIDATOR_ERROR, "CUILobbyMP: Leaderboard read fail, column type not supported (only int32/int64)");
					}
			}
			
			if (!customColumns.empty())
				customColumns += '|';
			customColumns += string().Format("%d", columnVal);
		}

		if (pUILObbyMP)
			pUILObbyMP->LeaderboardEntryReturn(Result->pRows[i].name, score, customColumns);
	}
	LobbyMigration::PublishResult("Lobby.LeaderboardCompleted", eCLE_Success);
}

////////////////////////////////////////////////////////////////////////////
void CUILobbyMP::LeaderboardEntryReturn(const char* playerName, int32 score, const string& customColumns)
{
	const LobbyMigration::TField fields[] = {
		LobbyMigration::Text(GameUI::Field::Name, "Lobby.LeaderboardEntry"),
		LobbyMigration::Text(GameUI::Field::PlayerName, playerName),
		LobbyMigration::Integer(GameUI::Field::Amount, score),
		LobbyMigration::Text(GameUI::Field::Columns, customColumns.c_str())
	};
	LobbyMigration::Publish(fields, CRY_ARRAY_COUNT(fields));
}

////////////////////////////////////////////////////////////////////////////
void CUILobbyMP::SetMultiplayer( bool bIsMultiplayer )
{
	CGameLobbyManager *pGameLobbyMgr = g_pGame->GetGameLobbyManager();
	CSquadManager *pSquadMgr = g_pGame->GetSquadManager();

	if(pGameLobbyMgr)
	{
		pGameLobbyMgr->SetMultiplayer(bIsMultiplayer);
	}

	if(pSquadMgr)
	{
		pSquadMgr->SetMultiplayer(bIsMultiplayer);
	}

	gEnv->bMultiplayer = bIsMultiplayer;
	g_pGameCVars->g_multiplayerDefault = bIsMultiplayer;
	if (!g_pGame->IsGameTypeInitialized(bIsMultiplayer))
		g_pGame->InitGameType(bIsMultiplayer);
}

void CUILobbyMP::GetUserStats()
{
	ICryStats* stats = LobbyMigration::GetOnlineStats();
	const uint32 user = g_pGame->GetExclusiveControllerDeviceIndex();
	const ECryLobbyError error = stats ? stats->StatsReadUserData(user, nullptr, ReadUserDataCallback, nullptr) : eCLE_ServiceNotSupported;
	if (error != eCLE_Success)
		LobbyMigration::PublishResult("Lobby.UserStatsCompleted", error);
}

void CUILobbyMP::SendUserStat(const char* name, const GameUI::SBusinessValue& value)
{
	const LobbyMigration::TField fields[] = {
		LobbyMigration::Text(GameUI::Field::Name, "Lobby.UserStatRead"),
		LobbyMigration::Text(GameUI::Field::StatName, name),
		{ GameUI::Field::StatValue, value }
	};
	LobbyMigration::Publish(fields, CRY_ARRAY_COUNT(fields));
}

void CUILobbyMP::ReadUserDataCallback(CryLobbyTaskID taskID, ECryLobbyError error, SCryLobbyUserData* pData, uint32 numData, void* pArg)
{
	if (error != eCLE_Success || !pData || !pUILObbyMP)
	{
		LobbyMigration::PublishResult("Lobby.UserStatsCompleted", error);
		return;
	}
	// 3 - ignore the checksum and version number of the stats (these are added for the profile manager)
	for (uint32 i = 3; i < numData; ++i)
	{
		GameUI::SBusinessValue value;
		switch(pData[i].m_type)
		{
		case eCLUDT_Float32:
			value = GameUI::SBusinessValue::Number(pData[i].m_f32);
			break;
		case eCLUDT_Int32:
			value = GameUI::SBusinessValue::SignedInteger(pData[i].m_int32);
			break;
		default:
			continue;
		}

		pUILObbyMP->SendUserStat(pData[i].m_id.c_str(), value);
	}
	LobbyMigration::PublishResult("Lobby.UserStatsCompleted", eCLE_Success);
}

////////////////////////////////////////////////////////////////////////////
void CUILobbyMP::LockController( bool bLock )
{
	if(bLock)
		g_pGame->SetExclusiveControllerFromPreviousInput();
	else
		g_pGame->RemoveExclusiveController();
}

////////////////////////////////////////////////////////////////////////////
REGISTER_UI_EVENTSYSTEM( CUILobbyMP );
