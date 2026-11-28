// Copyright 2011-2021 Crytek GmbH / Crytek Group. All rights reserved.

// -------------------------------------------------------------------------
//  File name:   UIHUD3D.h
//  Version:     v1.00
//  Created:     22/11/2011 by Paul Reindell.
//  Description: 
// -------------------------------------------------------------------------
//  History:
//
////////////////////////////////////////////////////////////////////////////
#ifndef __UIHUD3D_H__
#define __UIHUD3D_H__

#include "IUIGameEventSystem.h"
#include "HUD/HUDEventDispatcher.h"
#include <CryRenderer/IUIRenderer.h>
#include <CryGameUI/Interface/ICryGameUI.h>

class CActor;
class CPlayer;
struct ILevelInfo;

class CUIHUD3D
	: public IUIGameEventSystem
	, public ISystemEventListener
	, public IEntityEventListener
	, public IViewSystemListener
	, private IHUDEventListener
{
public:
	CUIHUD3D();
	~CUIHUD3D();
	// IUIGameEventSystem
	UIEVENTSYSTEM( "UIHUD3D" );
	virtual void InitEventSystem() override;
	virtual void UnloadEventSystem() override;
	virtual void UpdateView( const SViewParams &viewParams ) override;
	virtual void OnUpdate(float frameTime) override;

	// ISystemEventListener
	virtual void OnSystemEvent( ESystemEvent event, UINT_PTR wparam, UINT_PTR lparam ) override;
	// ~ISystemEventListener

	// IEntityEventListener
	virtual void OnEntityEvent( IEntity *pEntity, const SEntityEvent& event ) override;
	// ~IEntityEventListener

	// IViewSystemListener
	virtual bool OnBeginCutScene(IAnimSequence* pSeq, bool bResetFX) override { return true; }
	virtual bool OnEndCutScene(IAnimSequence* pSeq) override { return true; }
	virtual bool OnCameraChange(const SCameraParams& cameraParams) override;
	// ~IViewSystemListener

	void Reload();
	void SetVisible(bool visible);
	bool IsVisible() const;

private:
	void SpawnHudEntities();
	void RemoveHudEntities();
	void RenderNativeCanvas();
	void ReleaseNativeCanvas();
	void UpdateCanvas(Cry::GameUI::ICryGameUI& ui, CActor& actor);
	void OnHUDEvent(const SHUDEvent& event) override;
	void UpdateRadar(Cry::GameUI::ICryGameUI& ui, const CActor& actor, float yaw);
	void UpdateNotice(Cry::GameUI::ICryGameUI& ui, const CPlayer* player);
	void ShowNotice(const char* text, float duration);
	void RefreshVisibility();

	static void OnVisCVarChange( ICVar * );

private:
	IEntity* m_pHUDRootEntity;
	EntityId m_HUDRootEntityId;
	typedef std::vector< EntityId > THUDEntityList;
	THUDEntityList m_HUDEnties;

	struct SHudOffset
	{
		SHudOffset(float aspect, float dist, float offset)
			: Aspect(aspect)
			, HudDist(dist)
			, HudZOffset(offset)
		{
		}

		float Aspect;
		float HudDist;
		float HudZOffset;
	};
	typedef std::vector< SHudOffset > THudOffset;
	THudOffset m_Offsets;

	float m_fHudDist;
	float m_fHudZOffset;
	Cry::GameUI::CanvasId m_nativeCanvas = 0;
	TUIRenderTargetHandle m_nativeTarget = 0;
	uint32 m_deviceGeneration = 0;
	bool m_materialBound = false;
	const ILevelInfo* m_minimapLevel = nullptr;
	bool m_minimapAvailable = false;
	EntityId m_weaponId = 0;
	int m_clip = -1;
	int m_reserve = -1;
	int m_chamber = -1;
	bool m_ammoWarning = false;
	int m_threat = -1;
	float m_health = -1.0f;
	float m_stamina = -1.0f;
	std::vector<EntityId> m_trackedEntities;
	size_t m_visibleMarkers = 0;
	string m_notice;
	float m_noticeStart = 0.0f;
	float m_noticeEnd = 0.0f;
};

#endif // __UIHUD3D_H__
