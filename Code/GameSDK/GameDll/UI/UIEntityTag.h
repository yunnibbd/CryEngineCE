// Copyright 2012-2021 Crytek GmbH / Crytek Group. All rights reserved.
#pragma once

#include "IUIGameEventSystem.h"
#include "GameUI/GameUIContracts.h"

#include <CryEntitySystem/IEntitySystem.h>
#include <CryFairyGUI/Interface/FairyGuiHandles.h>

class CUIEntityTag final
	: public IUIGameEventSystem
	, public IEntityEventListener
{
public:
	UIEVENTSYSTEM("CUIEntityTag");
	void InitEventSystem() override;
	void UnloadEventSystem() override;
	void OnUpdate(float frameTime) override;

	void Reset();
	void Reload();
	void OnEntityEvent(IEntity* pEntity, const SEntityEvent& event) override;

	struct STagInfo
	{
		STagInfo(EntityId ownerId, const string& index, const string& resourceName,
			const Vec3& offset, Cry::FairyGUI::SFairyGuiObjectHandle object,
			bool scale, const Vec3& currentPosition, bool attachedToCamera)
			: OwnerId(ownerId), Index(index), ResourceName(resourceName), Offset(offset),
			  CurrentPosition(currentPosition), Object(object), ScaleWithDistance(scale),
			  AttachedToCamera(attachedToCamera)
		{}

		EntityId OwnerId = INVALID_ENTITYID;
		string Index;
		string ResourceName;
		Vec3 Offset = ZERO;
		Vec3 CurrentPosition = ZERO;
		Cry::FairyGUI::SFairyGuiObjectHandle Object;
		bool ScaleWithDistance = false;
		bool AttachedToCamera = false;
		float LerpSpeed = 0.0f;
		float Lerp = 1.0f;
	};

	const STagInfo* GetTagInfo(EntityId entityId, const string& tagIndex) const;

private:
	static void OnBusinessEvent(const Cry::FairyGUI::SFairyGuiBusinessEvent& event,
		void* pUserData);
	bool AddTaggedEntity(EntityId entityId, const char* resourceName,
		const Vec3& offset, const char* index, bool scale, bool attachedToCamera);
	void UpdateTaggedEntity(EntityId entityId, const string& index,
		const Vec3& offset, bool attachedToCamera, float speed);
	void RemoveTaggedEntity(EntityId entityId, const string& index);
	void RemoveAllEntityTags(EntityId entityId, bool unregisterListener = true);
	void ClearAllTags();
	bool HasEntityTag(EntityId entityId) const;
	Vec3 AddOffset(const Matrix34& cameraMatrix, const Vec3& position,
		const Vec3& offset, bool relativeToCamera) const;

	Cry::FairyGUI::SFairyGuiEventSubscriptionHandle m_commandSubscription;
	std::vector<STagInfo> m_tags;
};
