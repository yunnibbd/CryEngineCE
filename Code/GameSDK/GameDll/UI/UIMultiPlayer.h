// Copyright 2011-2021 Crytek GmbH / Crytek Group. All rights reserved.

// -------------------------------------------------------------------------
//  File name:   UIMultiPlayer.h
//  Version:     v1.00
//  Created:     26/8/2011 by Paul Reindell.
//  Description: 
// -------------------------------------------------------------------------
//  History:
//
////////////////////////////////////////////////////////////////////////////
#ifndef __UIMultiPlayer_H__
#define __UIMultiPlayer_H__

#include "IUIGameEventSystem.h"
#include "GameUI/GameUIContracts.h"
#include "GameRulesModules/IGameRulesKillListener.h"

class CUIMultiPlayer 
	: public IUIGameEventSystem
	, public IGameRulesKillListener
{
public:
	CUIMultiPlayer();

	// IUIGameEventSystem
	UIEVENTSYSTEM( "UIMultiPlayer" );
	virtual void InitEventSystem() override;
	virtual void UnloadEventSystem() override;
	virtual void LoadProfile( IPlayerProfile* pProfile );
	virtual void SaveProfile( IPlayerProfile* pProfile ) const;

	void Reset();

	// IGameRulesKillListener
	virtual void OnEntityKilledEarly(const HitInfo &hitInfo) override {}
	virtual void OnEntityKilled(const HitInfo &hitInfo) override;
	// ~IGameRulesKillListener

	// UI functions
	void EnteredGame();
	void PlayerJoined(EntityId playerid, const string& name);
	void UpdateScoreBoardItem(EntityId playerid, const string& name, int kills, int deaths, const string& team);
	void PlayerLeft(EntityId playerid, const string& name);
	void PlayerKilled(EntityId playerid, EntityId shooterid);
	void PlayerRenamed(EntityId playerid, const string& newName);
	void OnChatReceived(EntityId senderId, int teamFaction, const char* message);

private:
	// UI events
	void RequestPlayers();
	void GetPlayerName();
	void RequestUpdatedScores();
	void SetPlayerName( const string& newname );
	void ConnectToServer( const string& server );
	void GetServerName();
	void OnSendChatMessage( const string& message );


	void SubmitNewName();
	string GetPlayerNameById( EntityId playerid );
	string GetPlayerTeamById( EntityId playerid );
	static void OnBusinessEvent(const Cry::FairyGUI::SFairyGuiBusinessEvent& event, void* pUserData);

private:
	struct SPlayerInfo
	{
		SPlayerInfo() : name("<UNDEFINED>") {}

		string name;
	};
	typedef std::map<EntityId, SPlayerInfo> TPlayers;
	TPlayers m_Players;

	string m_LocalPlayerName;
	string m_ServerName;
	Cry::FairyGUI::SFairyGuiEventSubscriptionHandle m_commandSubscription;
};


#endif // __UIMultiPlayer_H__
