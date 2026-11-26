#pragma once

#include "GameUIContracts.h"

#include <CryFairyGUI/Interface/FairyGuiEvents.h>

#include <memory>
#include <string>
#include <vector>

namespace GameUI
{
class CGameUIService;

// Convention-based controller used by authored GameSDK FairyGUI pages.
//
//   cmd_Game_Exit                         -> ExecuteCommand("Game.Exit")
//   argtext_LevelName                     -> UTF-8 command argument
//   argnumber_ResolutionIndex             -> numeric command argument
//   argbool_Fullscreen                    -> boolean command argument
//   bindtext_Settings_GraphicsChanged_Width
//   bindnumber_Settings_SoundChanged_MusicVolume
//   bindbool_Settings_GameChanged_InvertMouse
//
// The convention keeps package object names stable while the game-facing ABI
// remains the typed contract in GameUIContracts.h.
class CGameUIPageController final
{
public:
	CGameUIPageController(CGameUIService& service,
		Cry::FairyGUI::SFairyGuiObjectHandle screen,
		const char* screenName);
	~CGameUIPageController();

	bool Initialize();

private:
	struct SClickBinding
	{
		CGameUIPageController* pOwner = nullptr;
		Cry::FairyGUI::SFairyGuiObjectHandle object;
		Cry::FairyGUI::SFairyGuiListenerHandle listener;
		std::string command;
	};

	void Discover(Cry::FairyGUI::SFairyGuiObjectHandle object);
	void Execute(const SClickBinding& binding);
	void ApplyState(const Cry::FairyGUI::SFairyGuiBusinessEvent& event);
	void RequestInitialState();

	static void OnClick(Cry::FairyGUI::SFairyGuiEvent& event, void* pUserData);
	static void OnState(const Cry::FairyGUI::SFairyGuiBusinessEvent& event,
		void* pUserData);

	CGameUIService& m_service;
	Cry::FairyGUI::SFairyGuiObjectHandle m_screen;
	std::string m_screenName;
	std::vector<std::unique_ptr<SClickBinding>> m_clickBindings;
	std::vector<Cry::FairyGUI::SFairyGuiEventSubscriptionHandle> m_subscriptions;
};
}
