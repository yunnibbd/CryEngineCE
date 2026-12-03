// Copyright 2011-2021 Crytek GmbH / Crytek Group. All rights reserved.

// -------------------------------------------------------------------------
//  File name:   UIManager.cpp
//  Version:     v1.00
//  Created:     08/8/2011 by Paul Reindell.
//  Description: 
// -------------------------------------------------------------------------
//  History:
//
////////////////////////////////////////////////////////////////////////////
#include "StdAfx.h"
#include "UIManager.h"
#include "UIMenuEvents.h"

#include <CryGame/IGame.h>
#include <CryGame/IGameFramework.h>
#include <CryRenderer/IRenderer.h>

#include "Game.h"
#include "WarningsManager.h"
#include "ProfileOptions.h"
#include "UICVars.h"
#include "Utils/ScreenLayoutManager.h"
#include "HUD/HUDEventDispatcher.h"
#include "HUD/HUDSilhouettes.h"
#include "HUD/HUDMissionObjectiveSystem.h"
#include "Graphics/2DRenderUtils.h"
#include "GameRulesTypes.h"
#include "UIInput.h"
#include "GameUI/GameUIService.h"

IGameUIEventSystemFactory* IGameUIEventSystemFactory::s_pFirst = NULL;
IGameUIEventSystemFactory* IGameUIEventSystemFactory::s_pLast;

/////////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////// CTor/DTor ///////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////
CUIManager::CUIManager()
	: m_bRegistered(false)
	, m_controlSchemeListeners(1)
	, m_pWarningManager(NULL)
	, m_pOptions(NULL)
	, m_p2DRendUtils(NULL)
	, m_pScreenLayoutMan(NULL)
	, m_pHudSilhouettes(NULL)
	, m_pCVars(NULL)
	, m_pMOSystem(NULL)
	, m_soundListener(INVALID_ENTITYID)
	, m_bLoading(false)
	, m_curControlScheme(eControlScheme_NotSpecified)
{
}

/////////////////////////////////////////////////////////////////////////////////////
CUIManager::~CUIManager()
{
	Shutdown();
}

/////////////////////////////////////////////////////////////////////////////////////
void CUIManager::Init()
{
	m_pGameUIService = GameUI::CreateGameUIService(gEnv->pSystem, gEnv->IsDedicated());
	if (m_pGameUIService && !m_pGameUIService->Initialize())
	{
		CryWarning(VALIDATOR_MODULE_GAME, VALIDATOR_WARNING,
			"[GameUI] CryGameUI is unavailable. Add it to the project's native plugins.");
	}

	CHUDEventDispatcher::SetUpEventListener();
	SHUDEvent::InitDataStack();

	m_pWarningManager = new CWarningsManager();
	m_pOptions = new CProfileOptions();

	if (gEnv->pRenderer)
	{
		m_pScreenLayoutMan = new ScreenLayoutManager();
		m_p2DRendUtils = new C2DRenderUtils(m_pScreenLayoutMan);
	}
	m_pHudSilhouettes = new CHUDSilhouettes();
	m_pCVars = new CUICVars();
	m_pMOSystem = new CHUDMissionObjectiveSystem();

	m_pCVars->RegisterConsoleCommandsAndVars();
	
	IGameUIEventSystemFactory* pFactory = IGameUIEventSystemFactory::GetFirst();
	while (pFactory)
	{
		TUIEventSystemPtr pGameEvent = pFactory->Create();
		CRY_ASSERT(pGameEvent != NULL, "Invalid IGameUIEventSystemFactory!");
		const char* name = pGameEvent->GetTypeName();
		TUIEventSystems::const_iterator it = m_EventSystems.find(name);
		if(it == m_EventSystems.end())
		{
			m_EventSystems[name] = pGameEvent;
		}
		else
		{
			string str;
			str.Format("IUIGameEventSystem \"%s\" already exists!", name);
			CRY_ASSERT(false, str.c_str());
		}
		pFactory = pFactory->GetNext();
	}

	TUIEventSystems::const_iterator it = m_EventSystems.begin();
	TUIEventSystems::const_iterator end = m_EventSystems.end();
	for (;it != end; ++it)
	{
		it->second->InitEventSystem();
	}

	InitSound();

	gEnv->pSystem->GetISystemEventDispatcher()->RegisterListener( this, "CUIManager");
	g_pGame->GetIGameFramework()->RegisterListener(this, "CUIManager", FRAMEWORKLISTENERPRIORITY_HUD);
	m_bRegistered = true;
	const bool presentationEnabled = GetGameUiHostMode() != EGameUiHostMode::EditorEditing;
	SetRuntimePresentationEnabled(presentationEnabled);
	if (presentationEnabled)
		ActivateDefaultStateImmediate();
	else
		m_bLoading = false;
}

/////////////////////////////////////////////////////////////////////////////////////
void CUIManager::Shutdown()
{
	TUIEventSystems::const_iterator it = m_EventSystems.begin();
	TUIEventSystems::const_iterator end = m_EventSystems.end();
	for (;it != end; ++it)
		it->second->UnloadEventSystem();
	m_EventSystems.clear();

	if (m_bRegistered)
	{
		if (gEnv->pSystem && gEnv->pSystem->GetISystemEventDispatcher())
			gEnv->pSystem->GetISystemEventDispatcher()->RemoveListener( this );
		if (g_pGame && g_pGame->GetIGameFramework())
			g_pGame->GetIGameFramework()->UnregisterListener(this);
	}

	SAFE_DELETE(m_pWarningManager);
	SAFE_DELETE(m_pOptions);
	SAFE_DELETE(m_p2DRendUtils);
	SAFE_DELETE(m_pScreenLayoutMan);
	SAFE_DELETE(m_pHudSilhouettes);
	SAFE_DELETE(m_pMOSystem);
	
	m_pCVars->UnregisterConsoleCommandsAndVars();
	SAFE_DELETE(m_pCVars);

	m_bRegistered = false;	

	CUIInput::Shutdown();

	if (m_pGameUIService)
	{
		m_pGameUIService->Shutdown();
		m_pGameUIService.reset();
	}
}

/////////////////////////////////////////////////////////////////////////////////////
void CUIManager::GetMemoryUsage( ICrySizer *pSizer ) const
{
	SIZER_SUBCOMPONENT_NAME(pSizer, "CUIManager");
	pSizer->AddObject(this, sizeof(*this));

	pSizer->Add( *m_pWarningManager );
	pSizer->Add( *m_pOptions );
	pSizer->Add( *m_p2DRendUtils );
	pSizer->AddObject( m_pScreenLayoutMan );
	pSizer->AddObject( m_pHudSilhouettes );
	pSizer->AddObject( m_pCVars );
	pSizer->AddObject( m_pMOSystem );
	
	// TODO
// 	TUIEventSystems::const_iterator it = m_EventSystems.begin();
// 	TUIEventSystems::const_iterator end = m_EventSystems.end();
// 	for (;it != end; ++it)
// 		it->second->GetMemoryUsage(pSizer);

}

/////////////////////////////////////////////////////////////////////////////////////
void CUIManager::InitGameType(bool multiplayer, bool fromInit)
{
	// TODO?
}

/////////////////////////////////////////////////////////////////////////////////////
void CUIManager::PostSerialize()
{
	// TODO?
}

/////////////////////////////////////////////////////////////////////////////////////
IUIGameEventSystem* CUIManager::GetUIEventSystem(const char* type) const
{
	TUIEventSystems::const_iterator it = m_EventSystems.find(type);
	assert(it != m_EventSystems.end());
	return it != m_EventSystems.end() ? it->second.get() : NULL;
}

/////////////////////////////////////////////////////////////////////////////////////
void CUIManager::OnPostUpdate(float fDeltaTime)
{
#if CRY_PLATFORM_WINDOWS
	if (m_waitForLevelShaders)
		UpdateLevelShaderWarmup();
#endif

	// The menu runs after rendering. Let the loading page render before queuing the map.
	if (!m_menuLevelCommand.empty() && !gEnv->pGameFramework->GetNextFrameCommand()[0])
	{
		gEnv->pGameFramework->ExecuteCommandNextFrame(m_menuLevelCommand.c_str());
		m_menuLevelCommand.clear();
	}

	if (m_pGameUIService)
		m_pGameUIService->Update();

	TUIEventSystems::const_iterator it = m_EventSystems.begin();
	TUIEventSystems::const_iterator end = m_EventSystems.end();
	for (;it != end; ++it)
	{
		it->second->OnUpdate(fDeltaTime);
	}
}

/////////////////////////////////////////////////////////////////////////////////////
void CUIManager::ProcessViewParams(const SViewParams &viewParams)
{
	TUIEventSystems::const_iterator it = m_EventSystems.begin();
	TUIEventSystems::const_iterator end = m_EventSystems.end();
	for (;it != end; ++it)
	{
		it->second->UpdateView(viewParams);
	}
}

/////////////////////////////////////////////////////////////////////////////////////
bool CUIManager::RegisterControlSchemeListener(IUIControlSchemeListener* pListener)
{
	return m_controlSchemeListeners.Add(pListener);
}

/////////////////////////////////////////////////////////////////////////////////////
bool CUIManager::UnregisterControlSchemeListener(IUIControlSchemeListener* pListener)
{
	if (m_controlSchemeListeners.Contains(pListener))
	{
		m_controlSchemeListeners.Remove(pListener);
		return true;
	}

	return false;
}

/////////////////////////////////////////////////////////////////////////////////////
void CUIManager::ClearControlSchemeListeners()
{
	m_controlSchemeListeners.Clear();
}

/////////////////////////////////////////////////////////////////////////////////////
void CUIManager::SetDefaultControlScheme()
{
	EControlScheme defaultControlScheme;

#if CRY_PLATFORM_ORBIS
	defaultControlScheme = eControlScheme_PS4Controller;
#elif CRY_PLATFORM_DURANGO
	defaultControlScheme = eControlScheme_XBoxOneController;
#else
	defaultControlScheme = eControlScheme_Keyboard;
#endif

	SetCurControlScheme(defaultControlScheme);
}

/////////////////////////////////////////////////////////////////////////////////////
void CUIManager::SetCurControlScheme( const EControlScheme controlScheme )
{
	if (GetCurControlScheme() == controlScheme)
		return;

	const EControlScheme prevControlScheme = m_curControlScheme;
	m_curControlScheme = controlScheme;

	SHUDEvent hudEvent(eHUDEvent_OnControlSchemeSwitch);
	hudEvent.AddData(SHUDEventData((int)controlScheme));
	hudEvent.AddData(SHUDEventData((int)prevControlScheme));
	CHUDEventDispatcher::CallEvent(hudEvent);

	// Notify listeners (Msg3D entities use this currently)
	for (TUIControlSchemeListeners::Notifier notifier(m_controlSchemeListeners); notifier.IsValid(); notifier.Next())
	{
		bool bHandled = notifier->OnControlSchemeChanged(controlScheme);
		if (bHandled) // Allow blocking
		{
			break;
		}
	}
}
/////////////////////////////////////////////////////////////////////////////////////
void CUIManager::OnActionEvent(const SActionEvent& event)
{
	if (event.m_event == eAE_disconnectCommandFinished && m_menuLevelLoad)
		OnSystemEvent(ESYSTEM_EVENT_LEVEL_LOAD_ERROR, 0, 0);
}

void CUIManager::FinishLevelLoad()
{
	m_menuLevelLoad = false;
	m_bLoading = false;
	if (GetGameUiHostMode() == EGameUiHostMode::EditorEditing)
	{
		SetRuntimePresentationEnabled(false);
		return;
	}

	SetRuntimePresentationEnabled(true);
	if (g_pGame && g_pGame->IsGameActive())
		ActivateDefaultStateImmediate();
	else
		SetScreenVisible("Bootstrap", false);
}

#if CRY_PLATFORM_WINDOWS
void CUIManager::UpdateLevelShaderWarmup()
{
	IGameFramework& framework = *gEnv->pGameFramework;
	if (!framework.IsGameStarted() || gEnv->pSystem->GetSystemGlobalState() < ESYSTEM_GLOBAL_STATE_LEVEL_LOAD_COMPLETE)
		return;

	IRenderer& renderer = *gEnv->pRenderer;
	SShaderCacheStatistics stats;
	renderer.EF_Query(EFQ_GetShaderCacheInfo, stats);
	if (stats.m_nNumShaderAsyncCompiles != 0)
	{
		m_firstReadyShaderFrame = -1;
		if (!framework.IsGamePaused())
		{
			framework.PauseGame(true, true);
			m_pausedForLevelShaders = true;
		}
		return;
	}

	// Let the render thread present a scene frame using the compiled shaders.
	const int frame = renderer.GetFrameID(false);
	if (m_firstReadyShaderFrame < 0)
		m_firstReadyShaderFrame = frame;
	if (frame - m_firstReadyShaderFrame < 2)
		return;

	EndLevelShaderWarmup();
	FinishLevelLoad();
}

void CUIManager::EndLevelShaderWarmup()
{
	m_waitForLevelShaders = false;
	m_firstReadyShaderFrame = -1;
	if (m_pausedForLevelShaders)
	{
		m_pausedForLevelShaders = false;
		gEnv->pGameFramework->PauseGame(false, true);
	}
}
#endif

/////////////////////////////////////////////////////////////////////////////////////
void CUIManager::OnSystemEvent( ESystemEvent event, UINT_PTR wparam, UINT_PTR lparam )
{

	switch (event)
	{
	case ESYSTEM_EVENT_LEVEL_POST_UNLOAD:
		InitSound();
		if (m_menuLevelLoad)
			break;
		m_bLoading = false;
		if (GetGameUiHostMode() == EGameUiHostMode::EditorEditing)
			SetRuntimePresentationEnabled(false);
		else
		{
			SetRuntimePresentationEnabled(true);
			ActivateDefaultStateImmediate();
		}
		break;
	case ESYSTEM_EVENT_LEVEL_LOAD_START_LOADINGSCREEN:
	case ESYSTEM_EVENT_LEVEL_LOAD_START:
	case ESYSTEM_EVENT_LEVEL_LOAD_PREPARE:
#if CRY_PLATFORM_WINDOWS
		if (m_waitForLevelShaders)
			EndLevelShaderWarmup();
#endif
		if (GetGameUiHostMode() == EGameUiHostMode::EditorEditing)
		{
			m_bLoading = false;
			SetRuntimePresentationEnabled(false);
			break;
		}
		ShutdownSound();
		SetRuntimePresentationEnabled(true);
		ApplyState("loading", true);
		break;
	case ESYSTEM_EVENT_LEVEL_LOAD_END:
#if CRY_PLATFORM_WINDOWS
		if (m_menuLevelLoad && !gEnv->IsEditor() && !gEnv->bMultiplayer && gEnv->pRenderer
			&& gEnv->pRenderer->GetRenderType() == ERenderType::Direct3D11
			&& gEnv->pGameFramework->GetILevelSystem()->IsLevelLoaded())
		{
			SShaderCacheStatistics stats;
			gEnv->pRenderer->EF_Query(EFQ_GetShaderCacheInfo, stats);
			if (stats.m_bShaderCompileActive)
			{
				m_waitForLevelShaders = true;
				break;
			}
		}
#endif
		FinishLevelLoad();
		break;
	case ESYSTEM_EVENT_LEVEL_LOAD_ERROR:
#if CRY_PLATFORM_WINDOWS
		EndLevelShaderWarmup();
#endif
		m_menuLevelCommand.clear();
		m_menuLevelLoad = false;
		m_bLoading = false;
		if (GetGameUiHostMode() == EGameUiHostMode::EditorEditing)
			SetRuntimePresentationEnabled(false);
		else
		{
			SetRuntimePresentationEnabled(true);
			ActivateDefaultStateImmediate();
		}
		break;
	case ESYSTEM_EVENT_LEVEL_GAMEPLAY_START:
		{
			if (GetGameUiHostMode() == EGameUiHostMode::EditorEditing)
			{
				m_bLoading = false;
				SetRuntimePresentationEnabled(false);
				break;
			}

#if CRY_PLATFORM_WINDOWS
			if (!m_waitForLevelShaders)
#endif
			{
				SetRuntimePresentationEnabled(true);
				m_bLoading = false;
				ActivateDefaultStateImmediate();
			}
			ILevelInfo* pLevel = gEnv->pGameFramework->GetILevelSystem()->GetCurrentLevel();
			if (pLevel)
			{
				m_pMOSystem->LoadLevelObjectives(pLevel->GetPath(), true);
			}
		}
		break;
	case ESYSTEM_EVENT_EDITOR_GAME_MODE_CHANGED:
		{
			if (wparam == 1)
			{
				SetRuntimePresentationEnabled(true);
				m_bLoading = false;
				ActivateDefaultStateImmediate();
				ILevelInfo* pLevel = gEnv->pGameFramework->GetILevelSystem()->GetCurrentLevel();
				if (pLevel)
					m_pMOSystem->LoadLevelObjectives(pLevel->GetPath(), true);
			}
			else
			{
				m_bLoading = false;
				SetRuntimePresentationEnabled(false);
			}

			// Make sure the menu is ready to be called.
			CUIMenuEvents* pMenuEvents = UIEvents::Get<CUIMenuEvents>();
			if (gEnv && gEnv->pGameFramework && gEnv->pGameFramework->IsGameStarted() && pMenuEvents && pMenuEvents->IsIngameMenuStarted())
				pMenuEvents->DisplayIngameMenu(false);
		}
		break;
	}
}


/////////////////////////////////////////////////////////////////////////////////////
void CUIManager::InitSound()
{
	REINST("UI listener");
	if (m_soundListener == INVALID_ENTITYID)
	{
		//m_soundListener = gEnv->pSoundSystem->CreateListener();
	}
	
	if (m_soundListener != INVALID_ENTITYID)
	{
		/*IAudioListener* const pListener = gEnv->pSoundSystem->GetListener(m_soundListener);

		if (pListener)
		{
			pListener->SetRecordLevel(1.0f);
			pListener->SetActive(true);
		}*/
	}
}

void CUIManager::ShutdownSound()
{
	/*if (m_soundListener != INVALID_ENTITYID)
	{
	gEnv->pSoundSystem->RemoveListener(m_soundListener);
	m_soundListener = INVALID_ENTITYID;
	}*/
}

/////////////////////////////////////////////////////////////////////////////////////
void CUIManager::ActivateState(const char* state)
{
	ApplyState(state, false);
}

/////////////////////////////////////////////////////////////////////////////////////
void CUIManager::ActivateStateImmediate(const char* state)
{
	ApplyState(state, true);
}

bool CUIManager::QueueLevelLoad(const string& command)
{
	if (m_bLoading || gEnv->pGameFramework->StartingGameContext())
		return false;

	m_menuLevelCommand = command;
	m_menuLevelLoad = true;
	ActivateStateImmediate("loading");
	return true;
}

/////////////////////////////////////////////////////////////////////////////////////
void CUIManager::ActivateDefaultState()
{
	if (m_bLoading)
		ApplyState("loading", false);
	else
		ApplyState((GetGameUiHostMode() == EGameUiHostMode::EditorPlaying ||
			(g_pGame && g_pGame->IsGameActive())) ? "gameplay" : "frontend", false);
}

/////////////////////////////////////////////////////////////////////////////////////
void CUIManager::ActivateDefaultStateImmediate()
{
	if (m_bLoading)
		ApplyState("loading", true);
	else
		ApplyState((GetGameUiHostMode() == EGameUiHostMode::EditorPlaying ||
			(g_pGame && g_pGame->IsGameActive())) ? "gameplay" : "frontend", true);
}

/////////////////////////////////////////////////////////////////////////////////////
bool CUIManager::IsLoading()
{
	return m_bLoading;
}

/////////////////////////////////////////////////////////////////////////////////////
bool CUIManager::IsInMenu()
{
	if (CUIMenuEvents* const pMenuEvents = UIEvents::Get<CUIMenuEvents>())
	{
		if (pMenuEvents->IsIngameMenuStarted())
			return true;
	}
	return !g_pGame || !g_pGame->IsGameActive();
}

CUIManager::EGameUiHostMode CUIManager::GetGameUiHostMode() const
{
	if (!gEnv || !gEnv->IsEditor())
		return EGameUiHostMode::Standalone;

	return gEnv->IsEditorGameMode()
		? EGameUiHostMode::EditorPlaying
		: EGameUiHostMode::EditorEditing;
}

void CUIManager::SetRuntimePresentationEnabled(bool enabled)
{
	if (m_pGameUIService)
		m_pGameUIService->SetRuntimePresentationEnabled(enabled);
}

void CUIManager::SetScreenVisible(const char* name, bool visible)
{
	GameUI::IGameUIService* const pService = m_pGameUIService.get();
	if (!pService || !pService->IsAvailable() || !name || !name[0])
		return;

	const GameUI::SBusinessEventField fields[] = {
		{ GameUI::Field::Name, GameUI::SBusinessValue::Utf8(
			name, static_cast<uint32_t>(strlen(name))) }
	};
	pService->Publish(visible ? GameUI::Event::OpenScreen : GameUI::Event::CloseScreen,
		GameUI::Schema::Screen, fields, CRY_ARRAY_COUNT(fields));
}

/////////////////////////////////////////////////////////////////////////////////////
void CUIManager::ApplyState(const char* state, bool immediate)
{
	const char* const safeState = state && state[0] ? state : "frontend";
	m_uiState = safeState;
	m_bLoading = cry_stricmp(safeState, "loading") == 0;

	GameUI::IGameUIService* const pService = m_pGameUIService.get();
	if (!pService || !pService->IsAvailable())
	{
		CryWarning(VALIDATOR_MODULE_GAME, VALIDATOR_WARNING,
			"[GameUI] Cannot activate state '%s': the Game UI runtime is unavailable", safeState);
		return;
	}

	const EGameUiHostMode hostMode = GetGameUiHostMode();
	const bool presentationEnabled = hostMode != EGameUiHostMode::EditorEditing;
	pService->SetRuntimePresentationEnabled(presentationEnabled);
	if (!presentationEnabled)
		return;

	CryLogAlways("[GameUI] Activating state '%s' (immediate=%u, gameActive=%u)",
		safeState, immediate ? 1u : 0u,
		(g_pGame && g_pGame->IsGameActive()) ? 1u : 0u);

	const GameUI::SBusinessEventField stateFields[] = {
		{ GameUI::Field::Name, GameUI::SBusinessValue::Utf8Literal("GameUI.State") },
		{ GameUI::Field::Value, GameUI::SBusinessValue::Utf8(
			m_uiState.c_str(), static_cast<uint32_t>(m_uiState.length())) },
		{ GameUI::Field::Enabled, GameUI::SBusinessValue::Boolean(immediate) }
	};
	pService->Publish(GameUI::Event::GameStateChanged, GameUI::Schema::State,
		stateFields, CRY_ARRAY_COUNT(stateFields));

	const bool gameActive = g_pGame && g_pGame->IsGameActive();
	const bool hideHud = cry_stricmp(safeState, "no_hud") == 0;
	const bool standalone = hostMode == EGameUiHostMode::Standalone;
	SetScreenVisible("Bootstrap", m_bLoading);
	SetScreenVisible("FrontEnd", standalone && !m_bLoading && !gameActive);
	SetScreenVisible("Hud", !m_bLoading && gameActive && !hideHud);
}

/////////////////////////////////////////////////////////////////////////////////////
bool CUIManager::IsPreGameDone()
{
	return true;
}

/////////////////////////////////////////////////////////////////////////////////////
void CUIManager::ForceCompletePreGame()
{
}

/////////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////
EGameRulesMissionObjectives SGameRulesMissionObjectiveInfo::GetIconId(const char* nameOrNumber)
{
	const int nameAsNumber = atoi(nameOrNumber);
	if( INT_MAX != nameAsNumber && INT_MIN != nameAsNumber && 0 != nameAsNumber )
	{// we have a number
		return static_cast<EGameRulesMissionObjectives>(nameAsNumber);
	}	

	return EGRMO_Unknown;
}
