// Copyright 2011-2021 Crytek GmbH / Crytek Group. All rights reserved.

// -------------------------------------------------------------------------
//  File name:   UIHUD3D.cpp
//  Version:     v1.00
//  Created:     22/11/2011 by Paul Reindell.
//  Description:
// -------------------------------------------------------------------------
//  History:
//
////////////////////////////////////////////////////////////////////////////

#include "StdAfx.h"
#include "UIHUD3D.h"

#include <CryEntitySystem/IEntitySystem.h>
#include <CryRenderer/IRenderer.h>
#include <Cry3DEngine/IMaterial.h>

#include "UIManager.h"
#include "GameUI/GameUIContracts.h"
#include "GameUI/IGameUIService.h"
#include "UI/HUD/HUDEventDispatcher.h"

#include "Game.h"
#include "GameCVars.h"
#include "Actor.h"

#include <CryGame/IGameFramework.h>
#include <IGameRulesSystem.h>
#include "Player.h"

#define HUD3D_PREFAB_LIB  "Prefabs/HUD.xml"
#define HUD3D_PREFAB_NAME "HUD.HUD_3D"

////////////////////////////////////////////////////////////////////////////
CUIHUD3D::CUIHUD3D()
	: m_pHUDRootEntity(NULL)
	, m_fHudDist(1.1f)
	, m_fHudZOffset(-0.1f)
	, m_HUDRootEntityId(0)
{}

CUIHUD3D::~CUIHUD3D()
{
	RemoveHudEntities();
}

////////////////////////////////////////////////////////////////////////////
void CUIHUD3D::InitEventSystem()
{
	assert(gEnv->pSystem);
	if (gEnv->pSystem)
		gEnv->pSystem->GetISystemEventDispatcher()->RegisterListener(this, "CUIHUD3D");

	m_Offsets.push_back(SHudOffset(1.2f, 1.4f, -0.2f));
	m_Offsets.push_back(SHudOffset(1.33f, 1.3f, -0.1f));
	m_Offsets.push_back(SHudOffset(1.6f, 1.1f, -0.1f));
	m_Offsets.push_back(SHudOffset(1.77f, 1.0f, 0.0f));

	ICVar* pShowHudVar = gEnv->pConsole->GetCVar("hud_hide");
	if (pShowHudVar)
	{
		pShowHudVar->AddOnChange(OnVisCVarChange);
	}
}

////////////////////////////////////////////////////////////////////////////
void CUIHUD3D::UnloadEventSystem()
{
	if (gEnv->pSystem)
	{
		gEnv->pSystem->GetISystemEventDispatcher()->RemoveListener(this);
		gEnv->pEntitySystem->RemoveEntityEventListener(m_HUDRootEntityId, ENTITY_EVENT_DONE, this);
	}

}

////////////////////////////////////////////////////////////////////////////
void CUIHUD3D::OnSystemEvent(ESystemEvent event, UINT_PTR wparam, UINT_PTR lparam)
{
	switch (event)
	{
	case ESYSTEM_EVENT_LEVEL_GAMEPLAY_START:
		// FairyGUI draws the HUD. The original HUD prefab would place untextured
		// camera-facing meshes directly in the player's view.
		RemoveHudEntities();
		OnVisCVarChange(nullptr);
		CHUDEventDispatcher::CallEvent(SHUDEvent(eHUDEvent_OnHUDLoadDone));
		break;
	case ESYSTEM_EVENT_LEVEL_LOAD_RESUME_GAME:
	case ESYSTEM_EVENT_LEVEL_UNLOAD:
		RemoveHudEntities();
		break;
	}
}

////////////////////////////////////////////////////////////////////////////
void CUIHUD3D::OnEntityEvent(IEntity* pEntity, const SEntityEvent& event)
{
	if (event.event == ENTITY_EVENT_DONE)
	{
		/* NOTE: atm it's not safe to remove the listener here already */
		//gEnv->pEntitySystem->RemoveEntityEventListener(pEntity->GetId(), ENTITY_EVENT_DONE, this);

		m_pHUDRootEntity = NULL;
		m_HUDRootEntityId = 0;
		m_HUDEnties.clear();
	}
}

////////////////////////////////////////////////////////////////////////////
void CUIHUD3D::UpdateView(const SViewParams& viewParams)
{
	// The FairyGUI HUD is screen-space and does not need a camera-attached entity transform.
	(void)viewParams;
}

////////////////////////////////////////////////////////////////////////////
void CUIHUD3D::Reload()
{
	if (gEnv->IsEditor())
	{
		RemoveHudEntities();
	}
}

////////////////////////////////////////////////////////////////////////////
void CUIHUD3D::Update(float fDeltaTime)
{
	// The FairyGUI plugin updates the HUD.
	(void)fDeltaTime;
}

////////////////////////////////////////////////////////////////////////////
void CUIHUD3D::SpawnHudEntities()
{
	RemoveHudEntities();

	if (gEnv->IsEditor() && gEnv->IsEditing())
		return;

	const char* hudprefab = NULL;
	IGameRules* pGameRules = gEnv->pGameFramework->GetIGameRulesSystem()->GetCurrentGameRules();
	if (pGameRules)
	{
		IScriptTable* pTable = pGameRules->GetEntity()->GetScriptTable();
		if (pTable)
		{
			if (!pTable->GetValue("hud_prefab", hudprefab))
				hudprefab = NULL;
		}
	}
	hudprefab = hudprefab ? hudprefab : HUD3D_PREFAB_LIB;

	XmlNodeRef node = gEnv->pSystem->LoadXmlFromFile(hudprefab);
	if (node)
	{
		// get the prefab with the name defined in HUD3D_PREFAB_NAME
		XmlNodeRef prefab = NULL;
		for (int i = 0; i < node->getChildCount(); ++i)
		{
			const char* name = node->getChild(i)->getAttr("Name");
			if (name && strcmp(name, HUD3D_PREFAB_NAME) == 0)
			{
				prefab = node->getChild(i);
				prefab = prefab ? prefab->findChild("Objects") : XmlNodeRef();
				break;
			}
		}

		if (prefab)
		{
			// get the PIVOT entity and collect childs
			XmlNodeRef pivotNode = NULL;
			std::vector<XmlNodeRef> childs;
			const int count = prefab->getChildCount();
			childs.reserve(count - 1);

			for (int i = 0; i < count; ++i)
			{
				const char* name = prefab->getChild(i)->getAttr("Name");
				if (strcmp("PIVOT", name) == 0)
				{
					assert(pivotNode == NULL);
					pivotNode = prefab->getChild(i);
				}
				else
				{
					childs.push_back(prefab->getChild(i));
				}
			}

			if (pivotNode)
			{
				// spawn pivot entity
				IEntityClass* pEntClass = gEnv->pEntitySystem->GetClassRegistry()->FindClass(pivotNode->getAttr("EntityClass"));
				if (pEntClass)
				{
					SEntitySpawnParams params;
					params.nFlags = ENTITY_FLAG_CLIENT_ONLY;
					params.pClass = pEntClass;
					m_pHUDRootEntity = gEnv->pEntitySystem->SpawnEntity(params);
				}

				if (!m_pHUDRootEntity) return;

				m_HUDRootEntityId = m_pHUDRootEntity->GetId();
				gEnv->pEntitySystem->AddEntityEventListener(m_HUDRootEntityId, ENTITY_EVENT_DONE, this);

				// spawn the childs and link to the pivot enity
				for (std::vector<XmlNodeRef>::iterator it = childs.begin(); it != childs.end(); ++it)
				{
					XmlNodeRef child = *it;
					pEntClass = gEnv->pEntitySystem->GetClassRegistry()->FindClass(child->getAttr("EntityClass"));
					if (pEntClass)
					{
						const char* material = child->getAttr("Material");
						Vec3 pos;
						Vec3 scale;
						Quat rot;
						child->getAttr("Pos", pos);
						child->getAttr("Rotate", rot);
						child->getAttr("Scale", scale);

						SEntitySpawnParams params;
						params.nFlags = ENTITY_FLAG_CLIENT_ONLY;
						params.pClass = pEntClass;
						params.vPosition = pos;
						params.qRotation = rot;
						params.vScale = scale;
						IEntity* pEntity = gEnv->pEntitySystem->SpawnEntity(params);
						if (pEntity)
						{
							IScriptTable* pScriptTable = pEntity->GetScriptTable();
							if (pScriptTable)
							{
								SmartScriptTable probs;
								pScriptTable->GetValue("Properties", probs);

								XmlNodeRef properties = child->findChild("Properties");
								if (probs && properties)
								{
									for (int k = 0; k < properties->getNumAttributes(); ++k)
									{
										const char* sKey;
										const char* sVal;
										properties->getAttributeByIndex(k, &sKey, &sVal);
										probs->SetValue(sKey, sVal);
									}
								}
								if (pScriptTable->HaveValue("OnPropertyChange"))
									Script::CallMethod(pScriptTable, "OnPropertyChange");
							}

							if (material)
							{
								IMaterial* pMat = gEnv->p3DEngine->GetMaterialManager()->LoadMaterial(material);
								if (pMat)
									pEntity->SetMaterial(pMat);
							}
							m_pHUDRootEntity->AttachChild(pEntity);
							m_HUDEnties.push_back(pEntity->GetId());
						}
					}
				}
			}
		}
	}

	// Register as ViewSystem listener (for cut-scenes, ...)
	IViewSystem* pViewSystem = g_pGame->GetIGameFramework()->GetIViewSystem();
	if (pViewSystem)
	{
		pViewSystem->AddListener(this);
	}

	OnVisCVarChange(NULL);

	CHUDEventDispatcher::CallEvent(SHUDEvent(eHUDEvent_OnHUDLoadDone));
}

////////////////////////////////////////////////////////////////////////////
void CUIHUD3D::RemoveHudEntities()
{
	// Unregister as ViewSystem listener (for cut-scenes, ...)
	IViewSystem* pViewSystem = g_pGame->GetIGameFramework()->GetIViewSystem();
	if (pViewSystem)
	{
		pViewSystem->RemoveListener(this);
	}

	if (m_HUDRootEntityId)
		gEnv->pEntitySystem->RemoveEntity(m_HUDRootEntityId, true);
	for (THUDEntityList::const_iterator it = m_HUDEnties.begin(); it != m_HUDEnties.end(); ++it)
		gEnv->pEntitySystem->RemoveEntity(*it, true);

	m_pHUDRootEntity = NULL;
	m_HUDRootEntityId = 0;
	m_HUDEnties.clear();
}

////////////////////////////////////////////////////////////////////////////
void CUIHUD3D::SetVisible(bool visible)
{
	IEntity* pHUDRootEntity = gEnv->pEntitySystem->GetEntity(m_HUDRootEntityId);
	if (pHUDRootEntity)
		pHUDRootEntity->Invisible(!visible);
	for (THUDEntityList::const_iterator it = m_HUDEnties.begin(); it != m_HUDEnties.end(); ++it)
	{
		IEntity* pEntity = gEnv->pEntitySystem->GetEntity(*it);
		if (pEntity)
			pEntity->Invisible(!visible);
	}
}

////////////////////////////////////////////////////////////////////////////
bool CUIHUD3D::IsVisible() const
{
	return m_pHUDRootEntity ? !m_pHUDRootEntity->IsInvisible() : false;
}

////////////////////////////////////////////////////////////////////////////
void CUIHUD3D::OnVisCVarChange(ICVar*)
{
	if (!g_pGame || !g_pGame->GetUI() || !g_pGame->GetUI()->GetCVars())
		return;

	bool bVisible = (g_pGame->GetUI()->GetCVars()->hud_hide == 0);

	CUIHUD3D* pHud3D = UIEvents::Get<CUIHUD3D>();
	if (pHud3D)
	{
		pHud3D->SetVisible(bVisible);
	}


	if (GameUI::IGameUIService* const pService = g_pGame->GetUI()->GetGameUIService())
	{
		using TField = Cry::FairyGUI::SFairyGuiBusinessEventField;
		using TValue = Cry::FairyGUI::SFairyGuiBusinessValue;
		const TField fields[] =
		{
			{ GameUI::Field::Name, TValue::Utf8("Hud.Visibility", 14) },
			{ GameUI::Field::Enabled, TValue::Boolean(bVisible) }
		};
		pService->Publish(GameUI::Event::HudChanged, GameUI::Schema::Property,
			fields, CRY_ARRAY_COUNT(fields));
	}
}

////////////////////////////////////////////////////////////////////////////
bool CUIHUD3D::OnCameraChange(const SCameraParams& cameraParams)
{
	IViewSystem* pViewSystem = g_pGame->GetIGameFramework()->GetIViewSystem();
	if (pViewSystem)
	{
		SetVisible(pViewSystem->IsClientActorViewActive());
		OnVisCVarChange(nullptr);
	}

	return true;
}

////////////////////////////////////////////////////////////////////////////
REGISTER_UI_EVENTSYSTEM(CUIHUD3D);
