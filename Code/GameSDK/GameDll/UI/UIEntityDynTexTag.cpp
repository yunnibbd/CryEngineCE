// Copyright 2011-2021 Crytek GmbH / Crytek Group. All rights reserved.

// -------------------------------------------------------------------------
//  File name:   UIEntityDynTexTag.cpp
//  Version:     v1.00
//  Created:     22/11/2011 by Paul Reindell.
//  Description: 
// -------------------------------------------------------------------------
//  History:
//
////////////////////////////////////////////////////////////////////////////

#include "StdAfx.h"
#include "UIEntityDynTexTag.h"
#include "Game.h"
#include "UIManager.h"
#include "GameUI/IGameUIService.h"
#include <CryFairyGUI/Interface/IFairyGuiObject.h>
#include <CryFairyGUI/Interface/IFairyGuiSystem.h>
#include <CryMath/Cry_Camera.h>
#include <Cry3DEngine/I3DEngine.h>

namespace
{
GameUI::IGameUIService* GetDynTagGameUIService()
{
	return g_pGame != nullptr && g_pGame->GetUI() != nullptr
		? g_pGame->GetUI()->GetGameUIService() : nullptr;
}

const Cry::FairyGUI::SFairyGuiBusinessValue* FindDynTagField(
	const Cry::FairyGUI::SFairyGuiBusinessEvent& event, uint64_t id)
{
	for (uint32_t i = 0; i < event.fieldCount; ++i)
	{
		if (event.pFields[i].id == id)
			return &event.pFields[i].value;
	}
	return nullptr;
}

string ReadDynTagText(const Cry::FairyGUI::SFairyGuiBusinessEvent& event, uint64_t id)
{
	const auto* const pValue = FindDynTagField(event, id);
	if (pValue == nullptr || pValue->type != Cry::FairyGUI::EFairyGuiBusinessValueType::Utf8
		|| pValue->pUtf8Value == nullptr)
		return string();
	return string(pValue->pUtf8Value, pValue->utf8Length);
}

uint64_t ReadDynTagUnsigned(const Cry::FairyGUI::SFairyGuiBusinessEvent& event, uint64_t id)
{
	const auto* const pValue = FindDynTagField(event, id);
	if (pValue == nullptr)
		return 0;
	if (pValue->type == Cry::FairyGUI::EFairyGuiBusinessValueType::UnsignedInteger)
		return pValue->unsignedIntegerValue;
	if (pValue->type == Cry::FairyGUI::EFairyGuiBusinessValueType::SignedInteger)
		return pValue->signedIntegerValue > 0 ? static_cast<uint64_t>(pValue->signedIntegerValue) : 0;
	return 0;
}

double ReadDynTagNumber(const Cry::FairyGUI::SFairyGuiBusinessEvent& event, uint64_t id)
{
	const auto* const pValue = FindDynTagField(event, id);
	return pValue != nullptr && pValue->type == Cry::FairyGUI::EFairyGuiBusinessValueType::Number
		? pValue->numberValue : 0.0;
}

Vec3 ReadDynTagVector3(const Cry::FairyGUI::SFairyGuiBusinessEvent& event, uint64_t id)
{
	const auto* const pValue = FindDynTagField(event, id);
	if (pValue == nullptr || pValue->type != Cry::FairyGUI::EFairyGuiBusinessValueType::Vector3)
		return ZERO;
	return Vec3(pValue->components[0], pValue->components[1], pValue->components[2]);
}
}

////////////////////////////////////////////////////////////////////////////
void CUIEntityDynTexTag::InitEventSystem()
{
	if (GameUI::IGameUIService* const pService = GetDynTagGameUIService())
	{
		m_commandSubscription = pService->Subscribe(GameUI::Event::ExecuteCommand,
			GameUI::Schema::Command, &CUIEntityDynTexTag::OnBusinessEvent, this);
	}
}

////////////////////////////////////////////////////////////////////////////
void CUIEntityDynTexTag::UnloadEventSystem()
{
	ClearAllTags();
	if (GameUI::IGameUIService* const pService = GetDynTagGameUIService())
		pService->Unsubscribe(m_commandSubscription);
	m_commandSubscription.Reset();
}

////////////////////////////////////////////////////////////////////////////
void CUIEntityDynTexTag::OnUpdate(float fDeltaTime)
{
	const CCamera& cam = GetISystem()->GetViewCamera();
	const Matrix34& camMat = cam.GetMatrix();

	static const Quat rot90Deg = Quat::CreateRotationXYZ( Ang3(gf_PI * 0.5f, 0, 0) );
	const Vec3 vSafeVec = camMat.GetColumn1();

	for (TTags::iterator it = m_Tags.begin(); it != m_Tags.end(); ++it)
	{
		IEntity* pOwner = gEnv->pEntitySystem->GetEntity(it->OwnerId);
		IEntity* pTagEntity = gEnv->pEntitySystem->GetEntity(it->TagEntityId);
		if (pOwner && pTagEntity)
		{
			const Vec3 offset = it->fLerp < 1 ? Vec3::CreateLerp(it->vOffset, it->vNewOffset, it->fLerp) : it->vOffset;
			const Vec3& vPos = pOwner->GetWorldPos();
			const Vec3 vFaceingPos = camMat.GetTranslation() - vSafeVec * 1000.f;
			const Vec3 vDir = (vPos - vFaceingPos).GetNormalizedSafe(vSafeVec);
			const Vec3 vOffsetX = vDir.Cross(Vec3Constants<float>::fVec3_OneZ).GetNormalized() * offset.x;
			const Vec3 vOffsetY = vDir * offset.y;
			const Vec3 vOffsetZ = Vec3(0, 0, offset.z);
			const Vec3 vOffset = vOffsetX + vOffsetY + vOffsetZ;


			const Vec3 vNewPos = vPos + vOffset;
			const Vec3 vNewDir = (vNewPos - vFaceingPos).GetNormalizedSafe(vSafeVec);

			const Quat qTagRot = Quat::CreateRotationVDir(vNewDir) * rot90Deg; // rotate 90 degrees around X-Axis
			pTagEntity->SetPos(vNewPos);
			pTagEntity->SetRotation(qTagRot);

			if (it->fLerp < 1)
			{
				assert(it->fSpeed > 0);
				it->fLerp += fDeltaTime * it->fSpeed;
				it->vOffset = offset;
			}
		}
	}
}

////////////////////////////////////////////////////////////////////////////
void CUIEntityDynTexTag::Reset()
{
	ClearAllTags();
}

////////////////////////////////////////////////////////////////////////////
void CUIEntityDynTexTag::Reload()
{
	if (gEnv->IsEditor())
	{
		ClearAllTags();
	}
}

////////////////////////////////////////////////////////////////////////////
void CUIEntityDynTexTag::OnBusinessEvent(
	const Cry::FairyGUI::SFairyGuiBusinessEvent& event, void* pUserData)
{
	CUIEntityDynTexTag* const pThis = static_cast<CUIEntityDynTexTag*>(pUserData);
	if (pThis == nullptr)
		return;

	const string command = ReadDynTagText(event, GameUI::Field::Name);
	const EntityId entityId = static_cast<EntityId>(ReadDynTagUnsigned(event, GameUI::Field::EntityId));
	const string index = ReadDynTagText(event, GameUI::Field::Index);
	if (command == "EntityTag.Add")
	{
		const string resource = ReadDynTagText(event, GameUI::Field::ResourceName);
		const string entityClass = ReadDynTagText(event, GameUI::Field::EntityClass);
		const string material = ReadDynTagText(event, GameUI::Field::Material);
		pThis->OnAddTaggedEntity(entityId, resource.c_str(), entityClass.c_str(),
			material.c_str(), ReadDynTagVector3(event, GameUI::Field::Offset), index.c_str());
	}
	else if (command == "EntityTag.Update")
	{
		pThis->OnUpdateTaggedEntity(entityId, index,
			ReadDynTagVector3(event, GameUI::Field::Offset),
			static_cast<float>(ReadDynTagNumber(event, GameUI::Field::Speed)));
	}
	else if (command == "EntityTag.Remove")
	{
		pThis->OnRemoveTaggedEntity(entityId, index);
	}
	else if (command == "EntityTag.RemoveAll")
	{
		pThis->OnRemoveAllTaggedEntity(entityId);
	}
}

////////////////////////////////////////////////////////////////////////////
void CUIEntityDynTexTag::OnEntityEvent( IEntity *pEntity, const SEntityEvent& event )
{
	assert(event.event == ENTITY_EVENT_DONE);
	RemoveAllEntityTags( pEntity->GetId(), false );
}


////////////////////////////////////////////////////////////////////////////
void CUIEntityDynTexTag::OnAddTaggedEntity( EntityId entityId, const char* uiElementName, const char* entityClass, const char* materialTemplate, const Vec3& offset, const char* idx)
{
	OnRemoveTaggedEntity(entityId, idx);

	IEntityClass* pEntClass = gEnv->pEntitySystem->GetClassRegistry()->FindClass( entityClass );
	GameUI::IGameUIService* const pService = GetDynTagGameUIService();
	Cry::FairyGUI::IFairyGuiSystem* const pRuntime = pService != nullptr ? pService->GetRuntime() : nullptr;
	if (pEntClass && pRuntime)
	{
		SEntitySpawnParams params;
		params.nFlags = ENTITY_FLAG_CLIENT_ONLY;
		params.pClass = pEntClass;

		IEntity* pTagEntity = gEnv->pEntitySystem->SpawnEntity(params);
		Cry::FairyGUI::SFairyGuiObjectHandle object;
		Cry::FairyGUI::SFairyGuiRenderSurfaceHandle surface;
		if (pTagEntity && pService->CreateObject(GameUI::EPackage::WorldSpace, uiElementName, object))
		{
			Cry::FairyGUI::SFairyGuiRenderSurfaceDesc surfaceDesc;
			surfaceDesc.width = 512;
			surfaceDesc.height = 512;
			surfaceDesc.transient = false;
			Cry::FairyGUI::SFairyGuiError error;
			if (pRuntime->CreateRenderSurface(surfaceDesc, surface, &error))
			{
				Cry::FairyGUI::IUIRenderSurface* const pSurface = pRuntime->ResolveRenderSurface(surface);
				Cry::FairyGUI::SFairyGuiRenderSurfaceTextureBinding binding;
				if (pSurface != nullptr && pSurface->BindObject(object, &error)
					&& pSurface->GetTextureBinding(binding, &error) && binding.stableMaterialTexture)
				{
					IMaterial* const pTemplate = gEnv->p3DEngine->GetMaterialManager()->LoadMaterial(materialTemplate, false);
					IMaterial* const pMaterial = pTemplate != nullptr
						? gEnv->p3DEngine->GetMaterialManager()->CloneMaterial(pTemplate) : nullptr;
					if (pMaterial != nullptr && pMaterial->GetShaderItem().m_pShaderResources != nullptr
						&& pMaterial->GetShaderItem().m_pShaderResources->GetTexture(EEfResTextures(0)) != nullptr)
					{
						pMaterial->GetShaderItem().m_pShaderResources->GetTexture(EEfResTextures(0))->m_Name = binding.textureName;
						pTagEntity->SetMaterial(pMaterial);
					}
				}
			}
			pTagEntity->SetViewDistRatio(256);
			gEnv->pEntitySystem->AddEntityEventListener(entityId, ENTITY_EVENT_DONE, this);
			m_Tags.push_back(STagInfo(entityId, pTagEntity->GetId(), idx, offset, object, surface));
		}
		else
		{
			if (pTagEntity != nullptr)
				gEnv->pEntitySystem->RemoveEntity(pTagEntity->GetId());
		}
	}
}

////////////////////////////////////////////////////////////////////////////
void CUIEntityDynTexTag::OnUpdateTaggedEntity( EntityId entityId, const string& idx, const Vec3& offset, float speed )
{
	for (TTags::iterator it = m_Tags.begin(); it != m_Tags.end(); ++it)
	{
		if (it->OwnerId == entityId && it->Idx == idx)
		{
			it->fSpeed = speed;
			if (speed > 0)
			{
				it->fLerp = 0;
				it->vNewOffset = offset;
			}
			else
			{
				it->fLerp = 1;
				it->vOffset = offset;
			}
		}
	}
}

////////////////////////////////////////////////////////////////////////////
void CUIEntityDynTexTag::OnRemoveTaggedEntity( EntityId entityId, const string& idx )
{
	for (TTags::iterator it = m_Tags.begin(); it != m_Tags.end(); ++it)
	{
		if (it->OwnerId == entityId && it->Idx == idx)
		{
			gEnv->pEntitySystem->RemoveEntity(it->TagEntityId);
			if (GameUI::IGameUIService* const pService = GetDynTagGameUIService())
			{
				if (Cry::FairyGUI::IFairyGuiSystem* const pRuntime = pService->GetRuntime())
				{
					if (Cry::FairyGUI::IFairyGuiObject* const pObject = pRuntime->ResolveObject(it->Object))
						pObject->Dispose();
					pRuntime->DestroyRenderSurface(it->Surface);
				}
			}
			m_Tags.erase(it);
			break;
		}
	}
	if (!HasEntityTag(entityId))
		gEnv->pEntitySystem->RemoveEntityEventListener(entityId, ENTITY_EVENT_DONE, this);
}

////////////////////////////////////////////////////////////////////////////
void CUIEntityDynTexTag::OnRemoveAllTaggedEntity( EntityId entityId )
{
	RemoveAllEntityTags(entityId);
}

////////////////////////////////////////////////////////////////////////////
void CUIEntityDynTexTag::RemoveAllEntityTags( EntityId entityId, bool bUnregisterListener )
{
	for (TTags::iterator it = m_Tags.begin(); it != m_Tags.end();)
	{
		if (it->OwnerId == entityId)
		{
			gEnv->pEntitySystem->RemoveEntity(it->TagEntityId);
			if (GameUI::IGameUIService* const pService = GetDynTagGameUIService())
			{
				if (Cry::FairyGUI::IFairyGuiSystem* const pRuntime = pService->GetRuntime())
				{
					if (Cry::FairyGUI::IFairyGuiObject* const pObject = pRuntime->ResolveObject(it->Object))
						pObject->Dispose();
					pRuntime->DestroyRenderSurface(it->Surface);
				}
			}
			it = m_Tags.erase(it);
		}
		else
		{
			++it;
		}
	}
	if (bUnregisterListener)
		gEnv->pEntitySystem->RemoveEntityEventListener(entityId, ENTITY_EVENT_DONE, this);
}

////////////////////////////////////////////////////////////////////////////
void CUIEntityDynTexTag::ClearAllTags()
{
	for (TTags::const_iterator it = m_Tags.begin(); it != m_Tags.end(); ++it)
	{
		gEnv->pEntitySystem->RemoveEntity(it->TagEntityId);
		if (GameUI::IGameUIService* const pService = GetDynTagGameUIService())
		{
			if (Cry::FairyGUI::IFairyGuiSystem* const pRuntime = pService->GetRuntime())
			{
				if (Cry::FairyGUI::IFairyGuiObject* const pObject = pRuntime->ResolveObject(it->Object))
					pObject->Dispose();
				pRuntime->DestroyRenderSurface(it->Surface);
			}
		}
		gEnv->pEntitySystem->RemoveEntityEventListener(it->OwnerId, ENTITY_EVENT_DONE, this);
	}
	m_Tags.clear();
}

////////////////////////////////////////////////////////////////////////////
bool CUIEntityDynTexTag::HasEntityTag( EntityId entityId ) const
{
	for (TTags::const_iterator it = m_Tags.begin(); it != m_Tags.end(); ++it)
	{
		if (it->OwnerId == entityId)
		{
			return true;
		}
	}
	return false;
}

////////////////////////////////////////////////////////////////////////////
REGISTER_UI_EVENTSYSTEM( CUIEntityDynTexTag );
