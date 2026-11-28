#pragma once

#include "IGameUIService.h"
#include "../HUD/HUDEventDispatcher.h"
#include <CryInput/IInput.h>

#include <deque>
#include <initializer_list>
#include <map>
#include <vector>

namespace GameUI
{
struct SCrosshairState;
struct SLevelEntry;

class CGameUIService final : public IGameUIService, private IHUDEventListener, private IInputEventListener
{
public:
	explicit CGameUIService(ISystem& system);
	~CGameUIService() override;

	bool Initialize() override;
	bool IsAvailable() const override;
	void Update() override;
	void SetRuntimePresentationEnabled(bool enabled) override;
	bool IsRuntimePresentationEnabled() const override { return m_presentationEnabled; }
	Cry::GameUI::ICryGameUI* GetRuntime() const override;
	bool HandleBack() override;
	bool Publish(EBusinessEventType type, EBusinessEventSchema schema,
		const SBusinessEventField* fields, uint32_t fieldCount) override;
	SBusinessEventSubscription Subscribe(EBusinessEventType type, EBusinessEventSchema schema,
		BusinessEventCallback callback, void* userData, int32_t priority, bool once) override;
	bool Unsubscribe(SBusinessEventSubscription subscription) override;
	void Shutdown() override;

private:
	struct SPage
	{
		Cry::GameUI::CanvasId canvas = 0;
		bool visible = false;
	};
	struct SDialog
	{
		uint32 id = 0;
		int type = 0;
		string title;
		string message;
		string primary;
		string secondary;
		const char* confirmedCommand = nullptr;
	};
	struct SSubscription
	{
		SBusinessEventSubscription handle;
		EBusinessEventType type;
		EBusinessEventSchema schema;
		BusinessEventCallback callback = nullptr;
		void* userData = nullptr;
		int32_t priority = 0;
		bool once = false;
	};
	struct SDisplayMode
	{
		int width = 0;
		int height = 0;
		int windowType = 0;
		int quality = 0;
	};
	struct SStatisticRow
	{
		string label;
		string value;
	};

	bool SetPageVisible(const string& page, bool visible, bool keepForTransition = false);
	void FinishPageChange(const string& outgoing, const string& incoming, bool reverse);
	bool OpenRoot(const string& page);
	bool Navigate(const string& page);
	bool Back();
	bool ResumeGame();
	void CloseMenu();
	void UpdateCursor();
	void SetPageData(const string& page, Cry::GameUI::CanvasId canvas);
	void RefreshList(const char* page, const std::map<uint64, string>& rows);
	void RefreshStatistics(const char* page, const std::vector<SStatisticRow>& rows);
	void RefreshHostGameTypes(Cry::GameUI::ICryGameUI& ui, Cry::GameUI::CanvasId canvas);
	void RefreshServers();
	void RefreshKeyboardBindings();
	void UpdateWeaponSelection(Cry::GameUI::ICryGameUI& ui, Cry::GameUI::CanvasId canvas, bool refresh, const char* operation = nullptr);
	void HandleAction(const string& page, Cry::GameUI::CanvasId canvas, const string& action);
	bool Send(const char* command, std::initializer_list<SBusinessEventField> fields = {});
	bool HandleScreenEvent(const SBusinessEvent& event);
	void HandleStateEvent(const SBusinessEvent& event);
	void RenderDialog();
	void FinishDialog(int response);
	void ConfigureDisplay(const SDisplayMode& mode);
	void LoadProfilePreferences();
	void FinishDisplayTrial(bool keep);
	void UpdateLobby(Cry::GameUI::ICryGameUI& ui);
	void UpdateCrosshair(Cry::GameUI::ICryGameUI& ui, Cry::GameUI::CanvasId canvas, float frameTime);
	bool IsPageVisible(const char* page) const;
	void SetHudChatVisible(bool visible);
	void SetHudScoreboardVisible(bool visible);
	void UpdateHudMultiplayer(Cry::GameUI::ICryGameUI& ui, Cry::GameUI::CanvasId canvas);
	void UpdateHudScoreboard(Cry::GameUI::ICryGameUI& ui, Cry::GameUI::CanvasId canvas);
	void RegisterHudEvents();
	void UnregisterHudEvents();
	void OnHUDEvent(const SHUDEvent& event) override;
	int GetPriority() const override { return 110; }
	bool OnInputEvent(const SInputEvent& event) override;

	ISystem& m_system;
	std::map<string, SPage> m_pages;
	std::vector<string> m_navigation;
	std::deque<SDialog> m_dialogs;
	std::vector<SSubscription> m_subscriptions;
	std::vector<SLevelEntry> m_levels;
	struct SServer
	{
		string name;
		string map;
		uint64 index = 0;
		int64 players = 0;
		int64 capacity = 0;
		int64 ping = 0;
	};
	std::map<uint64, SServer> m_servers;
	std::map<string, uint64> m_serverKeys;
	std::map<uint64, bool> m_favoriteServers;
	uint64 m_serverSelection = 0;
	std::map<uint64, string> m_lobbyPlayers;
	std::map<uint64, string> m_lobbyVariants;
	std::vector<SStatisticRow> m_statistics;
	std::vector<SStatisticRow> m_leaderboard;
	std::unique_ptr<SCrosshairState> m_crosshair;
	struct SChatLine
	{
		string text;
		float expires = 0.0f;
	};
	std::deque<SChatLine> m_chatLines;
	float m_nextScoreboardRefresh = 0.0f;
	bool m_scoreboardVisible = false;
	bool m_chatOpenRequested = false;
	bool m_ownsChatActionFilter = false;
	SDisplayMode m_previousDisplay;
	SDisplayMode m_pendingDisplay;
	float m_trialEnds = 0.0f;
	float m_nextLobbyUpdate = 0.0f;
	string m_profileUser;
	string m_profileName;
	uint64 m_nextSubscription = 1;
	bool m_presentationEnabled = true;
	bool m_mouseVisible = false;
	bool m_hudEventsRegistered = false;
	uint64 m_keyboardCapture = 0;
	EKeyId m_menuOpeningKey = eKI_Unknown;
	EKeyId m_scoreboardKey = eKI_Unknown;
	IInput* m_input = nullptr;
	bool m_stopping = false;
};
}
