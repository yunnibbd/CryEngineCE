// Copyright 2011-2021 Crytek GmbH / Crytek Group. All rights reserved.

// -------------------------------------------------------------------------
//  File name:   UIManager.h
//  Version:     v1.00
//  Created:     08/8/2011 by Paul Reindell.
//  Description: 
// -------------------------------------------------------------------------
//  History:
//
////////////////////////////////////////////////////////////////////////////
#ifndef __UIManager_H__
#define __UIManager_H__

#include <CrySystem/ISystem.h>
#include <CryGame/IGameFramework.h>
#include "IUIGameEventSystem.h"
#include "UICVars.h"
#include "UITypes.h"
#include "Game.h"

#include <memory>

class CWarningsManager;
class CProfileOptions;
class C2DRenderUtils;
class ScreenLayoutManager;
class CHUDSilhouettes;
class CHUDMissionObjectiveSystem;
namespace GameUI { class IGameUIService; }


class CUIManager
	: public ISystemEventListener
	, public IGameFrameworkListener
{
public:
	CUIManager();
	~CUIManager();

	// lifetime
	void Init();
	void Shutdown();
	void PostSerialize();

	// subsystems
	IUIGameEventSystem* GetUIEventSystem(const char* typeName) const;
	CWarningsManager* GetWarningManager() const { return m_pWarningManager; }
	CProfileOptions* GetOptions() const { return m_pOptions; }
	C2DRenderUtils* Get2DRenderUtils() const { return m_p2DRendUtils; }
	ScreenLayoutManager* GetLayoutManager() const { return m_pScreenLayoutMan; }
	CHUDSilhouettes* GetSilhouettes() const { return m_pHudSilhouettes; }
	CUICVars* GetCVars() const { return m_pCVars; }
	CHUDMissionObjectiveSystem* GetMOSystem() const { return m_pMOSystem; }
	GameUI::IGameUIService* GetGameUIService() const { return m_pGameUIService.get(); }

	// updated by PlayerView
	void ProcessViewParams(const SViewParams &viewParams);

	// states
	void ActivateState(const char* state);
	void ActivateStateImmediate(const char* state);
	void ActivateDefaultState();
	void ActivateDefaultStateImmediate();
	bool QueueLevelLoad(const string& command);

	// menu state
	bool IsLoading();
	bool IsInMenu();
	bool IsPreGameDone();
	void ForceCompletePreGame();

	// mp game type
	void InitGameType(bool multiplayer, bool fromInit);

	// Control scheme related
	bool RegisterControlSchemeListener(IUIControlSchemeListener* pListener);
	bool UnregisterControlSchemeListener(IUIControlSchemeListener* pListener);
	void ClearControlSchemeListeners();
	void SetDefaultControlScheme();
	void SetCurControlScheme( const EControlScheme controlScheme );
	EControlScheme GetCurControlScheme() const { return m_curControlScheme; }

	// ISystemEventListener
	virtual void OnSystemEvent( ESystemEvent event, UINT_PTR wparam, UINT_PTR lparam );
	// ~ISystemEventListener

	// IGameFrameworkListener
	virtual void OnPostUpdate(float fDeltaTime);
	virtual void OnSaveGame(ISaveGame* pSaveGame) {}
	virtual void OnLoadGame(ILoadGame* pLoadGame) {}
	virtual void OnLevelEnd(const char* nextLevel) {}
	virtual void OnActionEvent(const SActionEvent& event) override;
	virtual void OnPreRender() {};
	// ~IGameFrameworkListener

	void GetMemoryUsage( ICrySizer *pSizer ) const;

private:
	enum class EGameUiHostMode
	{
		Standalone,
		EditorEditing,
		EditorPlaying
	};

	void InitSound();
	void ShutdownSound();
	EGameUiHostMode GetGameUiHostMode() const;
	void SetRuntimePresentationEnabled(bool enabled);
	void SetScreenVisible(const char* name, bool visible);
	void ApplyState(const char* state, bool immediate);
	void FinishLevelLoad();
#if CRY_PLATFORM_WINDOWS
	void UpdateLevelShaderWarmup();
	void EndLevelShaderWarmup();
#endif
private:
	EntityId m_soundListener;
	bool m_bRegistered;

	CWarningsManager* m_pWarningManager;
	CProfileOptions* m_pOptions;
	C2DRenderUtils* m_p2DRendUtils;
	ScreenLayoutManager* m_pScreenLayoutMan;
	CHUDSilhouettes* m_pHudSilhouettes;
	CUICVars* m_pCVars;
	CHUDMissionObjectiveSystem *m_pMOSystem;
	std::unique_ptr<GameUI::IGameUIService> m_pGameUIService;
	string m_uiState;
	string m_menuLevelCommand;
	bool m_bLoading;
	bool m_menuLevelLoad = false;
#if CRY_PLATFORM_WINDOWS
	bool m_waitForLevelShaders = false;
	bool m_pausedForLevelShaders = false;
	int m_firstReadyShaderFrame = -1;
#endif

	EControlScheme m_curControlScheme;
	TUIControlSchemeListeners m_controlSchemeListeners;

	typedef std::map<string, TUIEventSystemPtr> TUIEventSystems;
	TUIEventSystems m_EventSystems;
};

namespace UIEvents
{
	template <class T>
	T* Get()
	{
		if(g_pGame->GetUI())
			return static_cast<T*>(g_pGame->GetUI()->GetUIEventSystem(T::GetTypeNameS()));
		return NULL;
	}
}

#if FRONTEND_ENABLE_EXTRA_DEBUG
#define FE_LOG( ... )                                    \
{                                                        \
	string temp;                                            \
	temp.Format(__VA_ARGS__);                               \
	CryLogAlways( "[UI] %s", temp.c_str() );                \
}
#else
#define FE_LOG(...)
#endif


#endif
