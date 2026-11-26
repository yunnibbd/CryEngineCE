// Copyright 2011-2021 Crytek GmbH / Crytek Group. All rights reserved.

// -------------------------------------------------------------------------
//  File name:   UIEntityDynTexTag.h
//  Version:     v1.00
//  Created:     07/12/2011 by Paul Reindell.
//  Description: 
// -------------------------------------------------------------------------
//  History:
//
////////////////////////////////////////////////////////////////////////////
#ifndef __UIEntityDynTexTag_H__
#define __UIEntityDynTexTag_H__

#include "IUIGameEventSystem.h"
#include "GameUI/GameUIContracts.h"
#include <CryEntitySystem/IEntitySystem.h>

class CUIEntityDynTexTag 
	: public IUIGameEventSystem
	, public IEntityEventListener
{
public:
	// IUIGameEventSystem
	UIEVENTSYSTEM( "UIEntityDynTexTag" );
	virtual void InitEventSystem() override;
	virtual void UnloadEventSystem() override;
	virtual void OnUpdate(float fDeltaTime) override;

	void Reset();
	void Reload();

	// IEntityEventListener
	virtual void OnEntityEvent( IEntity *pEntity, const SEntityEvent& event ) override;
	// ~IEntityEventListener

private:
	void OnAddTaggedEntity( EntityId entityId, const char* uiElementName, const char* entityClass, const char* materialTemplate, const Vec3& offset, const char* idx);
	void OnUpdateTaggedEntity( EntityId entityId, const string& idx, const Vec3& offset, float speed );
	void OnRemoveTaggedEntity( EntityId entityId, const string& idx );
	void OnRemoveAllTaggedEntity( EntityId entityId );

	void RemoveAllEntityTags( EntityId entityId, bool bUnregisterListener = true );
	void ClearAllTags();
	inline bool HasEntityTag( EntityId entityId ) const;
	static void OnBusinessEvent(const Cry::FairyGUI::SFairyGuiBusinessEvent& event, void* pUserData);

private:
	Cry::FairyGUI::SFairyGuiEventSubscriptionHandle m_commandSubscription;

	struct STagInfo
	{
		STagInfo(EntityId ownerId, EntityId tagEntityId, const string& idx, const Vec3& offset,
			Cry::FairyGUI::SFairyGuiObjectHandle object,
			Cry::FairyGUI::SFairyGuiRenderSurfaceHandle surface)
			: OwnerId(ownerId), TagEntityId(tagEntityId), Idx(idx), vOffset(offset),
			  vNewOffset(offset), Object(object), Surface(surface), fLerp(2), fSpeed(0) {}

		EntityId OwnerId;
		EntityId TagEntityId;
		string Idx;
		Vec3 vOffset;
		Vec3 vNewOffset;
		Cry::FairyGUI::SFairyGuiObjectHandle Object;
		Cry::FairyGUI::SFairyGuiRenderSurfaceHandle Surface;
		float fLerp;
		float fSpeed;
	};

	typedef std::vector< STagInfo > TTags;
	TTags m_Tags;
};

#endif // __UIEntityDynTexTag_H__
