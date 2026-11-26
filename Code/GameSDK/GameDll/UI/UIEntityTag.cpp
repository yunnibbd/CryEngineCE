// Copyright 2012-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "UIEntityTag.h"
#include "Game.h"
#include "UIManager.h"
#include "GameUI/IGameUIService.h"

#include <CryFairyGUI/Interface/IFairyGuiObject.h>
#include <CryFairyGUI/Interface/IFairyGuiSystem.h>
#include <CryFlowGraph/IFlowBaseNode.h>
#include <CryMath/Cry_Camera.h>
#include <CryRenderer/IRenderer.h>

namespace EntityTagMigration
{
GameUI::IGameUIService* GetService()
{
	return g_pGame != nullptr && g_pGame->GetUI() != nullptr
		? g_pGame->GetUI()->GetGameUIService() : nullptr;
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
	const auto* const pValue = FindField(event, id);
	if (pValue == nullptr || pValue->type != Cry::FairyGUI::EFairyGuiBusinessValueType::Utf8 ||
		pValue->pUtf8Value == nullptr)
		return {};
	return string(pValue->pUtf8Value, pValue->utf8Length);
}

uint64_t ReadUnsigned(const Cry::FairyGUI::SFairyGuiBusinessEvent& event, uint64_t id)
{
	const auto* const pValue = FindField(event, id);
	if (pValue == nullptr)
		return 0;
	if (pValue->type == Cry::FairyGUI::EFairyGuiBusinessValueType::UnsignedInteger)
		return pValue->unsignedIntegerValue;
	if (pValue->type == Cry::FairyGUI::EFairyGuiBusinessValueType::SignedInteger)
		return pValue->signedIntegerValue > 0 ? static_cast<uint64_t>(pValue->signedIntegerValue) : 0;
	return 0;
}

double ReadNumber(const Cry::FairyGUI::SFairyGuiBusinessEvent& event, uint64_t id)
{
	const auto* const pValue = FindField(event, id);
	return pValue != nullptr && pValue->type == Cry::FairyGUI::EFairyGuiBusinessValueType::Number
		? pValue->numberValue : 0.0;
}

bool ReadBool(const Cry::FairyGUI::SFairyGuiBusinessEvent& event, uint64_t id)
{
	const auto* const pValue = FindField(event, id);
	return pValue != nullptr && pValue->type == Cry::FairyGUI::EFairyGuiBusinessValueType::Boolean
		&& pValue->booleanValue;
}

Vec3 ReadVector3(const Cry::FairyGUI::SFairyGuiBusinessEvent& event, uint64_t id)
{
	const auto* const pValue = FindField(event, id);
	if (pValue == nullptr || pValue->type != Cry::FairyGUI::EFairyGuiBusinessValueType::Vector3)
		return ZERO;
	return Vec3(pValue->components[0], pValue->components[1], pValue->components[2]);
}

const char* ResourcePart(const char* value)
{
	if (value == nullptr)
		return "";
	const char* const separator = strchr(value, ':');
	return separator != nullptr ? separator + 1 : value;
}
}

void CUIEntityTag::InitEventSystem()
{
	if (GameUI::IGameUIService* const pService = EntityTagMigration::GetService())
	{
		m_commandSubscription = pService->Subscribe(GameUI::Event::ExecuteCommand,
			GameUI::Schema::Command, &CUIEntityTag::OnBusinessEvent, this);
	}
}

void CUIEntityTag::UnloadEventSystem()
{
	ClearAllTags();
	if (GameUI::IGameUIService* const pService = EntityTagMigration::GetService())
		pService->Unsubscribe(m_commandSubscription);
	m_commandSubscription.Reset();
}

void CUIEntityTag::OnBusinessEvent(
	const Cry::FairyGUI::SFairyGuiBusinessEvent& event, void* pUserData)
{
	CUIEntityTag* const pThis = static_cast<CUIEntityTag*>(pUserData);
	if (pThis == nullptr)
		return;

	const string command = EntityTagMigration::ReadText(event, GameUI::Field::Name);
	const EntityId entityId = static_cast<EntityId>(
		EntityTagMigration::ReadUnsigned(event, GameUI::Field::EntityId));
	const string index = EntityTagMigration::ReadText(event, GameUI::Field::Index);
	if (command == "EntityTag.Add")
	{
		const string resource = EntityTagMigration::ReadText(event, GameUI::Field::ResourceName);
		pThis->AddTaggedEntity(entityId, resource.c_str(),
			EntityTagMigration::ReadVector3(event, GameUI::Field::Offset), index.c_str(),
			EntityTagMigration::ReadBool(event, GameUI::Field::Scale),
			EntityTagMigration::ReadBool(event, GameUI::Field::AttachedToCamera));
	}
	else if (command == "EntityTag.Update")
	{
		pThis->UpdateTaggedEntity(entityId, index,
			EntityTagMigration::ReadVector3(event, GameUI::Field::Offset),
			EntityTagMigration::ReadBool(event, GameUI::Field::AttachedToCamera),
			static_cast<float>(EntityTagMigration::ReadNumber(event, GameUI::Field::Speed)));
	}
	else if (command == "EntityTag.Remove")
		pThis->RemoveTaggedEntity(entityId, index);
	else if (command == "EntityTag.RemoveAll")
		pThis->RemoveAllEntityTags(entityId);
}

void CUIEntityTag::OnUpdate(float frameTime)
{
	GameUI::IGameUIService* const pService = EntityTagMigration::GetService();
	Cry::FairyGUI::IFairyGuiSystem* const pRuntime = pService != nullptr ? pService->GetRuntime() : nullptr;
	if (pRuntime == nullptr || gEnv->pRenderer == nullptr)
		return;

	const Matrix34& cameraMatrix = GetISystem()->GetViewCamera().GetMatrix();
	const float viewportWidth = static_cast<float>(gEnv->pRenderer->GetWidth());
	const float viewportHeight = static_cast<float>(gEnv->pRenderer->GetHeight());
	for (STagInfo& tag : m_tags)
	{
		IEntity* const pOwner = gEnv->pEntitySystem->GetEntity(tag.OwnerId);
		Cry::FairyGUI::IFairyGuiObject* const pObject = pRuntime->ResolveObject(tag.Object);
		if (pOwner == nullptr || pObject == nullptr)
			continue;

		const Vec3 target = AddOffset(cameraMatrix,
			tag.AttachedToCamera ? cameraMatrix.GetTranslation() : pOwner->GetWorldPos(),
			tag.Offset, tag.AttachedToCamera);
		if (tag.Lerp < 1.0f)
		{
			tag.CurrentPosition = Vec3::CreateLerp(tag.CurrentPosition, target, tag.Lerp);
			tag.Lerp = min(1.0f, tag.Lerp + frameTime * tag.LerpSpeed);
		}
		else
			tag.CurrentPosition = target;

		Vec3 projected;
		const bool visible = gEnv->pRenderer->ProjectToScreen(tag.CurrentPosition.x,
			tag.CurrentPosition.y, tag.CurrentPosition.z, &projected.x, &projected.y,
			&projected.z) && projected.z >= 0.0f && projected.z <= 1.0f;
		pObject->SetVisible(visible);
		if (!visible)
			continue;

		float width = 0.0f;
		float height = 0.0f;
		pObject->GetSize(width, height);
		pObject->SetPosition(projected.x * 0.01f * viewportWidth - width * 0.5f,
			projected.y * 0.01f * viewportHeight - height * 0.5f);
		if (tag.ScaleWithDistance)
		{
			const float distance = max(0.01f,
				(tag.CurrentPosition - cameraMatrix.GetTranslation()).GetLength());
			const float scale = clamp_tpl(10.0f / distance, 0.35f, 2.0f);
			pObject->SetScale(scale, scale);
		}
		pObject->BringToFront();
	}
}

void CUIEntityTag::Reset() { ClearAllTags(); }

void CUIEntityTag::Reload()
{
	if (gEnv->IsEditor())
		ClearAllTags();
}

void CUIEntityTag::OnEntityEvent(IEntity* pEntity, const SEntityEvent& event)
{
	CRY_ASSERT(event.event == ENTITY_EVENT_DONE);
	if (pEntity != nullptr)
		RemoveAllEntityTags(pEntity->GetId(), false);
}

bool CUIEntityTag::AddTaggedEntity(EntityId entityId, const char* resourceName,
	const Vec3& offset, const char* index, bool scale, bool attachedToCamera)
{
	RemoveTaggedEntity(entityId, index != nullptr ? index : "");
	IEntity* const pOwner = gEnv->pEntitySystem->GetEntity(entityId);
	GameUI::IGameUIService* const pService = EntityTagMigration::GetService();
	Cry::FairyGUI::IFairyGuiSystem* const pRuntime = pService != nullptr ? pService->GetRuntime() : nullptr;
	if (pOwner == nullptr || pRuntime == nullptr)
		return false;

	const char* const resolvedResource = EntityTagMigration::ResourcePart(resourceName);
	Cry::FairyGUI::SFairyGuiObjectHandle object;
	if (!pService->CreateObject(GameUI::EPackage::Hud, resolvedResource, object))
		return false;

	if (!pRuntime->ReparentObject(object, pRuntime->GetRoot()))
	{
		if (Cry::FairyGUI::IFairyGuiObject* const pObject = pRuntime->ResolveObject(object))
			pObject->Dispose();
		return false;
	}

	const Matrix34& cameraMatrix = GetISystem()->GetViewCamera().GetMatrix();
	const Vec3 current = AddOffset(cameraMatrix,
		attachedToCamera ? cameraMatrix.GetTranslation() : pOwner->GetWorldPos(),
		offset, attachedToCamera);
	m_tags.emplace_back(entityId, index != nullptr ? index : "", resolvedResource,
		offset, object, scale, current, attachedToCamera);
	gEnv->pEntitySystem->AddEntityEventListener(entityId, ENTITY_EVENT_DONE, this);
	return true;
}

void CUIEntityTag::UpdateTaggedEntity(EntityId entityId, const string& index,
	const Vec3& offset, bool attachedToCamera, float speed)
{
	for (STagInfo& tag : m_tags)
	{
		if (tag.OwnerId == entityId && tag.Index == index)
		{
			tag.Offset = offset;
			tag.AttachedToCamera = attachedToCamera;
			tag.LerpSpeed = max(0.0f, speed);
			tag.Lerp = speed > 0.0f ? 0.0f : 1.0f;
			break;
		}
	}
}

void CUIEntityTag::RemoveTaggedEntity(EntityId entityId, const string& index)
{
	for (auto it = m_tags.begin(); it != m_tags.end(); ++it)
	{
		if (it->OwnerId == entityId && it->Index == index)
		{
			if (GameUI::IGameUIService* const pService = EntityTagMigration::GetService())
			{
				if (Cry::FairyGUI::IFairyGuiSystem* const pRuntime = pService->GetRuntime())
				{
					if (Cry::FairyGUI::IFairyGuiObject* const pObject = pRuntime->ResolveObject(it->Object))
						pObject->Dispose();
				}
			}
			m_tags.erase(it);
			break;
		}
	}
	if (!HasEntityTag(entityId))
		gEnv->pEntitySystem->RemoveEntityEventListener(entityId, ENTITY_EVENT_DONE, this);
}

void CUIEntityTag::RemoveAllEntityTags(EntityId entityId, bool unregisterListener)
{
	for (auto it = m_tags.begin(); it != m_tags.end();)
	{
		if (it->OwnerId != entityId)
		{
			++it;
			continue;
		}
		if (GameUI::IGameUIService* const pService = EntityTagMigration::GetService())
		{
			if (Cry::FairyGUI::IFairyGuiSystem* const pRuntime = pService->GetRuntime())
			{
				if (Cry::FairyGUI::IFairyGuiObject* const pObject = pRuntime->ResolveObject(it->Object))
					pObject->Dispose();
			}
		}
		it = m_tags.erase(it);
	}
	if (unregisterListener)
		gEnv->pEntitySystem->RemoveEntityEventListener(entityId, ENTITY_EVENT_DONE, this);
}

void CUIEntityTag::ClearAllTags()
{
	while (!m_tags.empty())
		RemoveAllEntityTags(m_tags.back().OwnerId);
}

bool CUIEntityTag::HasEntityTag(EntityId entityId) const
{
	for (const STagInfo& tag : m_tags)
	{
		if (tag.OwnerId == entityId)
			return true;
	}
	return false;
}

const CUIEntityTag::STagInfo* CUIEntityTag::GetTagInfo(
	EntityId entityId, const string& tagIndex) const
{
	for (const STagInfo& tag : m_tags)
	{
		if (tag.OwnerId == entityId && tag.Index == tagIndex)
			return &tag;
	}
	return nullptr;
}

Vec3 CUIEntityTag::AddOffset(const Matrix34& cameraMatrix, const Vec3& position,
	const Vec3& offset, bool relativeToCamera) const
{
	const Vec3 viewDirection = cameraMatrix.GetColumn1();
	const Vec3 facingPosition = cameraMatrix.GetColumn3() - viewDirection * 1000.0f;
	const Vec3 direction = (position - facingPosition).GetNormalizedSafe(viewDirection);
	const Vec3 offsetX = direction.Cross(Vec3Constants<float>::fVec3_OneZ).GetNormalizedSafe() * offset.x;
	const Vec3 offsetY = direction * offset.y;
	const Vec3 offsetZ = relativeToCamera
		? cameraMatrix.GetColumn2().GetNormalizedSafe() * offset.z : Vec3(0, 0, offset.z);
	return position + offsetX + offsetY + offsetZ;
}

REGISTER_UI_EVENTSYSTEM(CUIEntityTag);

class CGetEntityTagNode final : public CFlowBaseNode<eNCT_Singleton>
{
public:
	explicit CGetEntityTagNode(SActivationInfo*) {}

	void GetConfiguration(SFlowNodeConfig& config) override
	{
		static const SInputPortConfig inputs[] = {
			InputPortConfig_AnyType("Get", _HELP("Trigger the node to get the FairyGUI resource name")),
			InputPortConfig<string>("TagIdx", _HELP("The tag index")),
			{ 0 }
		};
		static const SOutputPortConfig outputs[] = {
			OutputPortConfig<string>("MCInstanceName", _HELP("Compatibility output containing the FairyGUI resource name")),
			{ 0 }
		};
		config.nFlags |= EFLN_TARGET_ENTITY;
		config.sDescription = _HELP("Returns the FairyGUI resource backing an entity tag");
		config.pInputPorts = inputs;
		config.pOutputPorts = outputs;
		config.SetCategory(EFLN_APPROVED);
	}

	void ProcessEvent(EFlowEvent event, SActivationInfo* pActInfo) override
	{
		if (event != eFE_Activate || !IsPortActive(pActInfo, 0))
			return;
		const EntityId entityId = pActInfo->pEntity != nullptr ? pActInfo->pEntity->GetId() : 0;
		CUIEntityTag* const pTags = UIEvents::Get<CUIEntityTag>();
		const CUIEntityTag::STagInfo* const pInfo = pTags != nullptr
			? pTags->GetTagInfo(entityId, GetPortString(pActInfo, 1)) : nullptr;
		ActivateOutput(pActInfo, 0, pInfo != nullptr ? pInfo->ResourceName : string());
	}

	void GetMemoryUsage(ICrySizer* pSizer) const override { pSizer->Add(*this); }
};

REGISTER_FLOW_NODE("UI:Functions:UIEntityTag:GetEntityTag", CGetEntityTagNode);
