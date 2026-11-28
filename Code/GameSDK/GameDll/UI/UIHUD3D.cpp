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
#include <Cry3DEngine/I3DEngine.h>
#include <Cry3DEngine/IRenderNode.h>
#include <CryAISystem/IAISystem.h>
#include <CrySystem/ICryPluginManager.h>
#include <CrySystem/ILocalizationManager.h>
#include <CrySystem/File/ICryPak.h>
#include <CryString/CryPath.h>

#include "UIManager.h"
#include "GameUI/GameUIContracts.h"
#include "GameUI/IGameUIService.h"
#include "UI/HUD/HUDMissionObjectiveSystem.h"

#include "Game.h"
#include "GameCVars.h"
#include "Actor.h"

#include <CryGame/IGameFramework.h>
#include "Player.h"
#include "PlayerPlugin_Interaction.h"
#include "Item.h"
#include <ILevelSystem.h>
#include <IWeapon.h>

#include <algorithm>
#include <cmath>

namespace
{
constexpr int HudAtlasWidth = 800;
constexpr int HudAtlasHeight = 512;
constexpr size_t HudRadarMarkers = 24;
constexpr char HudCompassWest[] = "%ENGINE%/GameUI/GameSDKArt/HudCompassWest.dds";
constexpr char HudCompassNorth[] = "%ENGINE%/GameUI/GameSDKArt/HudCompassNorth.dds";
constexpr char HudCompassEast[] = "%ENGINE%/GameUI/GameSDKArt/HudCompassEast.dds";
constexpr char HudCompassSouth[] = "%ENGINE%/GameUI/GameSDKArt/HudCompassSouth.dds";
constexpr char HudCompassTick[] = "%ENGINE%/GameUI/GameSDKArt/HudCompassTick.dds";
constexpr const char* HudCompassMarks[] = {
	HudCompassWest, HudCompassTick, nullptr, HudCompassTick, nullptr, HudCompassTick,
	HudCompassNorth, HudCompassTick, nullptr, HudCompassTick, nullptr, HudCompassTick,
	HudCompassEast, HudCompassTick, nullptr, HudCompassTick, nullptr, HudCompassTick,
	HudCompassSouth, HudCompassTick, nullptr, HudCompassTick, nullptr, HudCompassTick
};

Cry::GameUI::ICryGameUI* NativeHudRuntime()
{
	Cry::IPluginManager* plugins = gEnv && gEnv->pSystem ? gEnv->pSystem->GetIPluginManager() : nullptr;
	return plugins ? plugins->QueryPlugin<Cry::GameUI::ICryGameUI>() : nullptr;
}

string NativeHudAsset(const char* name)
{
	const string asset = string("GameUI/GameSDK/") + name;
	if (ICryPak* pak = gEnv->pCryPak)
	{
		const string project = PathUtil::Make(pak->GetGameFolder(), asset);
		const string path = PathUtil::IsRelativePath(project.c_str()) ? string("./") + project : project;
		if (pak->IsFileExist(path.c_str()))
			return path;
	}
	return string("%ENGINE%/") + asset;
}

void SetAmmoDigits(Cry::GameUI::ICryGameUI& ui, Cry::GameUI::CanvasId canvas, const char* counter, int value)
{
	value = clamp_tpl(value, 0, 999);
	for (int place = 2; place >= 0; --place)
	{
		const string id = string().Format("%s%d", counter, place);
		const string image = value > 0 || place == 2
			? string().Format("%%ENGINE%%/GameUI/GameSDKArt/HudAmmoDigit%d.dds", value % 10)
			: string("%ENGINE%/GameUI/GameSDKArt/HudAmmoDigitLeading.dds");
		ui.SetImageSource(canvas, id, image.c_str());
		value /= 10;
	}
}

string LocalizeHudText(const char* text)
{
	if (!text || !*text)
		return {};
	if (*text == '@')
	{
		string translated;
		ILocalizationManager* localization = gEnv->pSystem->GetLocalizationManager();
		if (localization && localization->LocalizeString(text, translated))
			return translated;
	}
	return text;
}
}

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
	for (EHUDEventType event : { eHUDEvent_AddEntity, eHUDEvent_RemoveEntity, eHUDEvent_ClearRadarData,
	                            eHUDEvent_OnObjectiveChanged, eHUDEvent_OnBigMessage, eHUDEvent_OnBigWarningMessage,
	                            eHUDEvent_OnBigWarningMessageUnlocalized })
		CHUDEventDispatcher::AddHUDEventListener(this, event);

	m_Offsets.push_back(SHudOffset(1.2f, 1.4f, -0.2f));
	m_Offsets.push_back(SHudOffset(1.33f, 1.3f, -0.1f));
	m_Offsets.push_back(SHudOffset(1.6f, 1.1f, -0.1f));
	// Match the shipped GameSDK camera in the 16:9 reference level.
	m_Offsets.push_back(SHudOffset(1.77f, 1.1f, -0.1049f));

	ICVar* pShowHudVar = gEnv->pConsole->GetCVar("hud_hide");
	if (pShowHudVar)
	{
		pShowHudVar->AddOnChange(OnVisCVarChange);
	}
}

////////////////////////////////////////////////////////////////////////////
void CUIHUD3D::UnloadEventSystem()
{
	CHUDEventDispatcher::RemoveHUDEventListener(this);
	if (gEnv->pSystem)
	{
		gEnv->pSystem->GetISystemEventDispatcher()->RemoveListener(this);
		RemoveHudEntities();
	}

}

////////////////////////////////////////////////////////////////////////////
void CUIHUD3D::OnSystemEvent(ESystemEvent event, UINT_PTR wparam, UINT_PTR lparam)
{
	switch (event)
	{
	case ESYSTEM_EVENT_LEVEL_GAMEPLAY_START:
		SpawnHudEntities();
		OnVisCVarChange(nullptr);
		break;
	case ESYSTEM_EVENT_LEVEL_LOAD_RESUME_GAME:
		RemoveHudEntities();
		break;
	case ESYSTEM_EVENT_LEVEL_UNLOAD:
		RemoveHudEntities();
		m_notice.clear();
		m_noticeEnd = 0.0f;
		m_trackedEntities.clear();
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
	}
}

////////////////////////////////////////////////////////////////////////////
void CUIHUD3D::UpdateView(const SViewParams& viewParams)
{
	CActor* pLocalPlayer = (CActor*)g_pGame->GetIGameFramework()->GetClientActor();

	if (pLocalPlayer && !m_pHUDRootEntity && g_pGame->IsGameActive()
	    && (!gEnv->IsEditor() || !gEnv->IsEditing()))
	{
		SCOPED_ALLOW_FILE_ACCESS_FROM_THIS_THREAD();
		SpawnHudEntities();
	}

	const CUICVars* pCVars = g_pGame->GetUI()->GetCVars();
	if (m_pHUDRootEntity && pLocalPlayer)
	{
		if (pCVars->hud_detach)
			return;

		const QuatT& cameraTran = pLocalPlayer->GetCameraTran();
		const QuatT& hudTran = pLocalPlayer->GetHUDTran();

		const Quat& cameraRotation = cameraTran.q;
		const Quat& hudRotation = hudTran.q;
		Quat deltaHudRotation = cameraRotation.GetInverted() * hudRotation;

		//If third person is active don't use the deltaHudRotation to avoid strange HUD behavior
		if (pLocalPlayer->IsThirdPerson())
			deltaHudRotation.SetIdentity();

		if (pCVars->hud_bobHud > 0.0f && !pLocalPlayer->IsDead())
		{
			deltaHudRotation.w *= (float)__fres(pCVars->hud_bobHud);

			// Avoid divide by 0
			if (!(fabs(deltaHudRotation.w) < FLT_EPSILON)) // IsValid() doesn't catch it
			{
				deltaHudRotation.Normalize();
			}
		}
		else
		{
			deltaHudRotation.SetIdentity();
		}

		// In general use the player position + viewparams override
		Vec3 viewPosition = pLocalPlayer->GetEntity()->GetPos() + viewParams.position;
		Quat clientRotation = viewParams.rotation * deltaHudRotation;

		// Override special cases: Third person should use camera-oriented HUD instead of HUD-bone oriented
		// Sliding should use the Bone instead of the viewParams solution
		if (pLocalPlayer->IsThirdPerson() || pLocalPlayer->GetLinkedVehicle() != NULL)
		{
			viewPosition = viewParams.position;
		}
		else
		{
			CPlayer* player = (CPlayer*)pLocalPlayer;
			if (player && player->IsSliding())
			{
				viewPosition = pLocalPlayer->GetEntity()->GetWorldTM().TransformPoint(hudTran.t);
			}
		}
		//

		const Vec3 forward(clientRotation.GetColumn1());
		const Vec3 up(clientRotation.GetColumn2());
		const Vec3 right(-(up % forward));

		const float distance = pCVars->hud_cameraOverride ? pCVars->hud_cameraDistance : m_fHudDist;
		const float offset = pCVars->hud_cameraOverride ? pCVars->hud_cameraOffsetZ : m_fHudZOffset;

		float offsetScale = 1.0f;
		if (viewParams.fov > 0.0f)
		{
			offsetScale = (pCVars->hud_cgf_positionScaleFOV * __fres(viewParams.fov)) + distance;
		}

		// Allow overscanBorders to control safe zones
		Vec2 overscanBorders = ZERO;
		if (gEnv->pRenderer)
		{
			gEnv->pRenderer->EF_Query(EFQ_OverscanBorders, overscanBorders);
		}
		const float viewDepth = 1.0f + (pCVars->hud_overscanBorder_depthScale * overscanBorders.y);
		viewPosition += forward * viewDepth * offsetScale;

		viewPosition += (up * offset);
		viewPosition += (right * pCVars->hud_cgf_positionRightScale);
		const Vec3 posVec(viewPosition + (forward * 0.001f));

		static const Quat rot90Deg = Quat::CreateRotationXYZ(Ang3(gf_PI * 0.5f, 0, 0));
		const Quat rotation = clientRotation * rot90Deg; // rotate 90 degrees around X-Axis

		m_pHUDRootEntity->SetPosRotScale(posVec, rotation, m_pHUDRootEntity->GetScale());
	}

	if (gEnv->pRenderer && m_pHUDRootEntity && pCVars->hud_debug3dpos > 0)
	{
		gEnv->pRenderer->GetIRenderAuxGeom()->DrawSphere(m_pHUDRootEntity->GetWorldPos(), 0.2f, ColorB(255, 0, 0));
		const int children = m_pHUDRootEntity->GetChildCount();
		for (int i = 0; i < children && pCVars->hud_debug3dpos > 1; ++i)
		{
			IEntity* pChild = m_pHUDRootEntity->GetChild(i);
			gEnv->pRenderer->GetIRenderAuxGeom()->DrawSphere(pChild->GetWorldPos(), 0.1f, ColorB(255, 255, 0));
		}
	}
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
void CUIHUD3D::OnUpdate(float frameTime)
{
	(void)frameTime;
	if (!m_pHUDRootEntity || !gEnv->pRenderer)
		return;

	const int width = gEnv->pRenderer->GetWidth();
	const int height = gEnv->pRenderer->GetHeight();
	if (width > 0 && height > 0 && !m_Offsets.empty())
	{
		const float aspect = static_cast<float>(width) / height;
		const auto nearest = std::min_element(m_Offsets.begin(), m_Offsets.end(),
			[aspect](const SHudOffset& first, const SHudOffset& second)
			{
				return std::abs(first.Aspect - aspect) < std::abs(second.Aspect - aspect);
			});
		m_fHudDist = nearest->HudDist;
		m_fHudZOffset = nearest->HudZOffset;
	}

	RenderNativeCanvas();
	RefreshVisibility();
}

void CUIHUD3D::RenderNativeCanvas()
{
	IRenderer* renderer = gEnv->pRenderer;
	IUIRenderer* output = renderer->GetUIRenderer();
	Cry::GameUI::ICryGameUI* ui = NativeHudRuntime();
	SUIDisplayContext display;
	if (!output || !ui || !output->GetActiveDisplayContext(display))
		return;
	if (IActor* actor = gEnv->pGameFramework->GetClientActor())
		UpdateCanvas(*ui, *static_cast<CActor*>(actor));

	const uint32 generation = output->GetDeviceGeneration();
	if (m_nativeTarget && m_deviceGeneration != generation)
	{
		output->DestroyRenderTarget(m_nativeTarget);
		m_nativeTarget = 0;
		m_materialBound = false;
		SetVisible(false);
	}
	if (!m_nativeTarget)
	{
		SUIRenderTargetDesc description;
		description.width = HudAtlasWidth;
		description.height = HudAtlasHeight;
		description.transient = false;
		TUITextureHandle texture = 0;
		m_nativeTarget = output->CreateRenderTarget(description, texture);
		m_deviceGeneration = generation;
		if (!m_nativeTarget)
			return;
	}

	display.width = HudAtlasWidth;
	display.height = HudAtlasHeight;
	ui->RenderCanvas(m_nativeCanvas, Vec2(HudAtlasWidth, HudAtlasHeight), display, m_nativeTarget);
	if (m_materialBound)
		return;

	char textureName[64];
	cry_sprintf(textureName, "$UI2DTarget_%016llx", static_cast<unsigned long long>(m_nativeTarget));
	ITexture* texture = renderer->EF_GetTextureByName(textureName, FT_USAGE_ALLOWREADSRGB);
	if (!texture)
		return;
	IMaterialManager* materials = gEnv->p3DEngine->GetMaterialManager();
	IMaterial* prototype = materials->LoadMaterial("%ENGINE%/GameUI/GameSDK/HudProjection", false);
	_smart_ptr<IMaterial> material = prototype ? materials->CloneMaterial(prototype) : nullptr;
	if (!material)
		return;
	material->SetTexture(texture->GetTextureID(), EFTT_DIFFUSE);
	for (EntityId id : m_HUDEnties)
		if (IEntity* mesh = gEnv->pEntitySystem->GetEntity(id))
			mesh->SetMaterial(material);
	m_materialBound = true;
	CryLogAlways("[GameUI] Bound native HUD projection to %zu meshes at %dx%d", m_HUDEnties.size(), HudAtlasWidth, HudAtlasHeight);
}

void CUIHUD3D::ReleaseNativeCanvas()
{
	if (m_nativeCanvas)
	{
		if (Cry::GameUI::ICryGameUI* ui = NativeHudRuntime())
			ui->DestroyCanvas(m_nativeCanvas);
		m_nativeCanvas = 0;
	}
	if (m_nativeTarget && gEnv && gEnv->pRenderer)
		if (IUIRenderer* output = gEnv->pRenderer->GetUIRenderer())
			output->DestroyRenderTarget(m_nativeTarget);
	m_nativeTarget = 0;
	m_materialBound = false;
	m_minimapLevel = nullptr;
	m_minimapAvailable = false;
	m_visibleMarkers = 0;
	m_weaponId = 0;
	m_clip = m_reserve = m_chamber = m_threat = -1;
	m_ammoWarning = false;
	m_health = m_stamina = -1.0f;
}

void CUIHUD3D::UpdateCanvas(Cry::GameUI::ICryGameUI& ui, CActor& actor)
{
	using Cry::GameUI::SElementPresentation;
	const auto canvas = m_nativeCanvas;
	const auto gauge = [&](const char* id, float fraction, float width, float height)
	{
		SElementPresentation value;
		value.size = Vec2(std::max(0.01f, width * fraction), height);
		value.opacity = fraction > 0.0f ? 1.0f : 0.0f;
		ui.SetElementPresentation(canvas, id, value);
	};

	const float maximum = actor.GetMaxHealth();
	const float health = maximum > 0.0f ? clamp_tpl(actor.GetHealth() / maximum, 0.0f, 1.0f) : 0.0f;
	if (health != m_health)
	{
		m_health = health;
		gauge("healthFill", health, 154.0f, 33.0f);
		ui.SetText(canvas, "health", string().Format("%d", static_cast<int>(health * 100.0f)));
	}
	const CPlayer* player = actor.GetActorClass() == CPlayer::GetActorClassType() ? static_cast<const CPlayer*>(&actor) : nullptr;
	const float stamina = player ? clamp_tpl(player->GetSprintStaminaLevel(), 0.0f, 1.0f) : 1.0f;
	if (stamina != m_stamina)
	{
		m_stamina = stamina;
		gauge("staminaFill", stamina, 154.0f, 5.0f);
	}
	const int threat = gEnv->pAISystem ? clamp_tpl(gEnv->pAISystem->GetAlertness(), 0, 2) : 0;
	if (threat != m_threat)
	{
		m_threat = threat;
		ui.SetGroupVisible(canvas, "threatNormal", threat == 0);
		ui.SetGroupVisible(canvas, "threatWarning", threat == 1);
		ui.SetGroupVisible(canvas, "threatDanger", threat == 2);
	}

	const IItem* item = actor.GetCurrentItem();
	const IWeapon* weapon = item ? item->GetIWeapon() : nullptr;
	const EntityId weaponId = weapon ? item->GetEntityId() : 0;
	if (weaponId != m_weaponId)
	{
		m_weaponId = weaponId;
		const char* name = weapon ? static_cast<const CItem*>(item)->GetDisplayName() : "NoWeapon";
		ui.SetText(canvas, "weapon", LocalizeHudText(name));
	}
	const IFireMode* mode = weapon ? weapon->GetFireMode(weapon->GetCurrentFireMode()) : nullptr;
	IEntityClass* ammo = mode ? mode->GetAmmoType() : nullptr;
	ui.SetGroupVisible(canvas, "ammo", ammo != nullptr);
	ui.SetGroupVisible(canvas, "unarmed", ammo == nullptr);
	if (ammo)
	{
		const int total = std::max(0, mode->GetAmmoCount());
		const int capacity = mode->GetClipSize();
		const int clip = capacity > 0 ? std::min(capacity, total) : total;
		const int chamber = total - clip;
		const int reserve = std::max(0, weapon->GetInventoryAmmoCount(ammo));
		const bool warning = clip == 0 || (capacity > 0 && clip * 5 <= capacity);
		if (clip != m_clip || chamber != m_chamber || reserve != m_reserve || warning != m_ammoWarning)
		{
			m_clip = clip;
			m_chamber = chamber;
			m_reserve = reserve;
			m_ammoWarning = warning;
			ui.SetGroupVisible(canvas, "clipNormal", !warning);
			ui.SetGroupVisible(canvas, "clipWarning", warning);
			SetAmmoDigits(ui, canvas, warning ? "clipAlert" : "clip", clip);
			SetAmmoDigits(ui, canvas, "reserve", reserve);
			ui.SetText(canvas, warning ? "chamberWarning" : "chamber", string().Format("%d", chamber));
			SElementPresentation chamberPlus;
			chamberPlus.opacity = chamber == 0 ? 0.24f : 1.0f;
			ui.SetElementPresentation(canvas, "chamberPlus", chamberPlus);
			ui.SetGroupVisible(canvas, "outOfAmmo", clip == 0 && reserve == 0);
		}
	}

	const Vec3 forward = actor.GetViewRotation().GetColumn1();
	const float yaw = RAD2DEG(std::atan2(forward.x, forward.y));
	const float mark = (yaw - 138.0f) / 15.0f;
	const int centre = static_cast<int>(std::floor(mark));
	const float movement = 27.8f * (mark - centre);
	const int count = CRY_ARRAY_COUNT(HudCompassMarks);
	for (int i = 0; i < 7; ++i)
	{
		const string id = string().Format("compass%d", i);
		const char* image = HudCompassMarks[((centre + i - 3) % count + count) % count];
		if (image)
			ui.SetImageSource(canvas, id, image);
		SElementPresentation position;
		position.offset.x = -movement;
		position.opacity = image ? 1.0f : 0.0f;
		ui.SetElementPresentation(canvas, id, position);
	}
	UpdateRadar(ui, actor, yaw);
	UpdateNotice(ui, player);
}

void CUIHUD3D::UpdateRadar(Cry::GameUI::ICryGameUI& ui, const CActor& actor, float yaw)
{
	using Cry::GameUI::SElementPresentation;
	const auto canvas = m_nativeCanvas;
	ILevelSystem* levels = gEnv->pGameFramework->GetILevelSystem();
	const ILevelInfo* level = levels ? levels->GetCurrentLevel() : nullptr;
	if (level != m_minimapLevel)
	{
		m_minimapLevel = level;
		string path = level && *level->GetMinimapImagePath()
			? PathUtil::Make(level->GetPath(), level->GetMinimapImagePath()) : string();
		if (!path.empty() && !gEnv->pCryPak->IsFileExist(path.c_str()))
			path = PathUtil::MakeProjectPath(path);
		// The stock HUD keeps the terrain layer hidden. Honor the canvas's
		// visibility when a project supplies a radar with a terrain background.
		m_minimapAvailable = !path.empty() && ui.SetImageSource(canvas, "minimap", path.c_str());
	}
	const Vec3 origin = actor.GetEntity()->GetWorldPos();
	const ILevelInfo::SMinimapInfo* map = level ? &level->GetMinimapInfo() : nullptr;
	if (m_minimapAvailable && map)
	{
		const float x = clamp_tpl((origin.x - map->fStartX) / map->fDimX, 0.0f, 1.0f);
		const float y = clamp_tpl((origin.y - map->fStartY) / map->fDimY, 0.0f, 1.0f);
		SElementPresentation image;
		image.offset = Vec2((0.5f - x) * 402.0f, (y - 0.5f) * 402.0f);
		image.rotationDegrees = -yaw;
		image.opacity = 0.22f;
		ui.SetElementPresentation(canvas, "minimap", image);
	}

	const float angle = DEG2RAD(yaw);
	const Vec2 right(std::cos(angle), -std::sin(angle));
	const Vec2 forward(std::sin(angle), std::cos(angle));
	const float pixelsPerMeter = map && !map->sMinimapName.empty() ? 402.0f / std::max(map->fDimX, map->fDimY) : 1.1f;
	m_trackedEntities.erase(std::remove_if(m_trackedEntities.begin(), m_trackedEntities.end(),
		[](EntityId entity) { return !gEnv->pEntitySystem->GetEntity(entity); }), m_trackedEntities.end());
	size_t slot = 0;
	for (EntityId id : m_trackedEntities)
	{
		const IEntity* entity = gEnv->pEntitySystem->GetEntity(id);
		if (!entity || entity == actor.GetEntity() || entity->IsHidden())
			continue;
		const Vec3 delta = entity->GetWorldPos() - origin;
		const Vec2 relative(delta.x, delta.y);
		const Vec2 pixels(right.Dot(relative) * pixelsPerMeter, -forward.Dot(relative) * pixelsPerMeter);
		if (pixels.x < -65.0f || pixels.x > 65.0f || pixels.y < -71.0f || pixels.y > 38.0f)
			continue;
		const char* type = entity->GetClass()->GetName();
		const bool vehicle = std::strcmp(type, "Abrams") == 0 || std::strcmp(type, "HMMWV") == 0
			|| std::strcmp(type, "MH60_Blackhawk") == 0 || std::strcmp(type, "SpeedBoat") == 0;
		const bool objective = std::strcmp(type, "MissionObjective") == 0;
		if (!vehicle && !objective && std::strcmp(type, "Human") != 0)
			continue;
		const string marker = string().Format("radarMarker%zu", slot);
		ui.SetImageSource(canvas, marker, vehicle ? "%ENGINE%/GameUI/GameSDKArt/HudRadarVehicle.dds"
			: objective ? "%ENGINE%/GameUI/GameSDKArt/HudRadarSelf.dds" : "%ENGINE%/GameUI/GameSDKArt/HudRadarInfantry.dds");
		SElementPresentation shape;
		shape.size = vehicle ? Vec2(21, 21) : Vec2(13, 13);
		shape.offset = Vec2(68.0f, 74.0f) + pixels - shape.size * 0.5f;
		shape.rotationDegrees = vehicle ? RAD2DEG(entity->GetWorldAngles().z) + yaw : 0.0f;
		ui.SetElementPresentation(canvas, marker, shape);
		ui.SetGroupVisible(canvas, marker, true);
		if (++slot == HudRadarMarkers)
			break;
	}
	for (size_t retired = slot; retired < m_visibleMarkers; ++retired)
		ui.SetGroupVisible(canvas, string().Format("radarMarker%zu", retired), false);
	m_visibleMarkers = slot;
}

void CUIHUD3D::ShowNotice(const char* text, float duration)
{
	m_notice = LocalizeHudText(text);
	m_noticeStart = gEnv->pTimer->GetAsyncCurTime();
	m_noticeEnd = m_noticeStart + duration;
}

void CUIHUD3D::UpdateNotice(Cry::GameUI::ICryGameUI& ui, const CPlayer* player)
{
	const float now = gEnv->pTimer->GetAsyncCurTime();
	const bool timed = !m_notice.empty() && now < m_noticeEnd;
	string message = timed ? m_notice : string();
	if (!timed && player)
		message = LocalizeHudText(player->GetCurrentInteractionInfo().interactionCustomMsg.c_str());
	ui.SetGroupVisible(m_nativeCanvas, "message", !message.empty());
	if (!message.empty())
	{
		ui.SetText(m_nativeCanvas, "messageText", message);
		Cry::GameUI::SElementPresentation presentation;
		if (timed)
			presentation.opacity = clamp_tpl(std::min((now - m_noticeStart) * 8.0f, (m_noticeEnd - now) * 3.0f), 0.0f, 1.0f);
		ui.SetElementPresentation(m_nativeCanvas, "messagePanel", presentation);
	}
}

void CUIHUD3D::OnHUDEvent(const SHUDEvent& event)
{
	if (event.eventType == eHUDEvent_ClearRadarData)
	{
		m_trackedEntities.clear();
		return;
	}
	if (!event.GetDataSize())
		return;
	if (event.eventType == eHUDEvent_AddEntity || event.eventType == eHUDEvent_RemoveEntity)
	{
		EntityId id = 0;
		for (uint8 index = 0; index < event.GetDataSize(); ++index)
			if (event.GetData(index).m_type == SHUDEventData::eSEDT_int)
				id = static_cast<EntityId>(event.GetData(index).GetInt());
		const auto existing = std::find(m_trackedEntities.begin(), m_trackedEntities.end(), id);
		if (event.eventType == eHUDEvent_AddEntity && id && existing == m_trackedEntities.end())
			m_trackedEntities.push_back(id);
		else if (event.eventType == eHUDEvent_RemoveEntity && existing != m_trackedEntities.end())
			m_trackedEntities.erase(existing);
		return;
	}
	const SHUDEventData& info = event.GetData(0);
	if (info.m_type != SHUDEventData::eSEDT_voidptr)
		return;
	if (event.eventType == eHUDEvent_OnObjectiveChanged)
	{
		const auto* objective = static_cast<const CHUDMissionObjective*>(info.GetPtr());
		const bool silent = event.GetDataSize() > 1 && event.GetData(1).m_type == SHUDEventData::eSEDT_bool
			&& event.GetData(1).GetBool();
		if (objective && !silent && objective->GetStatus() != CHUDMissionObjective::DEACTIVATED)
			ShowNotice(objective->GetShortDescription(), 4.0f);
	}
	else if (event.eventType == eHUDEvent_OnBigMessage || event.eventType == eHUDEvent_OnBigWarningMessage
	         || event.eventType == eHUDEvent_OnBigWarningMessageUnlocalized)
	{
		const char* text = static_cast<const char*>(info.GetPtr());
		if ((!text || !*text) && event.GetDataSize() > 1 && event.GetData(1).m_type == SHUDEventData::eSEDT_voidptr)
			text = static_cast<const char*>(event.GetData(1).GetPtr());
		const float duration = event.GetDataSize() > 2 && event.GetData(2).m_type == SHUDEventData::eSEDT_float
			? event.GetData(2).GetFloat() : 4.0f;
		ShowNotice(text, duration > 0.0f ? duration : 4.0f);
	}
}

void CUIHUD3D::RefreshVisibility()
{
	if (!m_pHUDRootEntity)
		return;
	const IActor* actor = gEnv->pGameFramework->GetClientActor();
	const bool visible = m_materialBound && actor && !actor->IsDead()
		&& g_pGame->GetUI()->GetCVars()->hud_hide == 0;
	if (IsVisible() != visible)
		SetVisible(visible);
}

void CUIHUD3D::SpawnHudEntities()
{
	RemoveHudEntities();
	if (gEnv->IsDedicated() || (gEnv->IsEditor() && gEnv->IsEditing()))
		return;
	Cry::GameUI::ICryGameUI* ui = NativeHudRuntime();
	if (!ui)
		return;

	const string projectionPath = NativeHudAsset("HudProjection.xml");
	const XmlNodeRef projection = gEnv->pSystem->LoadXmlFromFile(projectionPath.c_str());
	if (!projection || !projection->isTag("HudProjection"))
	{
		CryWarning(VALIDATOR_MODULE_GAME, VALIDATOR_WARNING, "[GameUI] Could not load HUD projection %s", projectionPath.c_str());
		return;
	}
	m_nativeCanvas = ui->CreateCanvas(NativeHudAsset("Hud3D.uicanvas").c_str());
	if (!m_nativeCanvas)
		return;

	IEntitySystem& entities = *gEnv->pEntitySystem;
	SEntitySpawnParams root;
	root.pClass = entities.GetClassRegistry()->GetDefaultClass();
	root.nFlags = ENTITY_FLAG_CLIENT_ONLY | ENTITY_FLAG_NO_SAVE;
	root.sName = "GameSDK HUD";
	m_pHUDRootEntity = entities.SpawnEntity(root);
	if (!m_pHUDRootEntity)
	{
		ReleaseNativeCanvas();
		return;
	}
	m_HUDRootEntityId = m_pHUDRootEntity->GetId();
	entities.AddEntityEventListener(m_HUDRootEntityId, ENTITY_EVENT_DONE, this);

	for (int i = 0; i < projection->getChildCount(); ++i)
	{
		const XmlNodeRef object = projection->getChild(i);
		const char* geometry = nullptr;
		if (!object->isTag("Mesh") || !object->getAttr("geometry", &geometry) || !geometry || !*geometry)
			continue;
		SEntitySpawnParams mesh;
		mesh.pClass = root.pClass;
		mesh.nFlags = root.nFlags | ENTITY_FLAG_NO_PROXIMITY | ENTITY_FLAG_MODIFIED_BY_PHYSICS;
		object->getAttr("name", &mesh.sName);
		object->getAttr("position", mesh.vPosition);
		object->getAttr("rotation", mesh.qRotation);
		object->getAttr("scale", mesh.vScale);
		if (IEntity* entity = entities.SpawnEntity(mesh))
		{
			entity->Invisible(true);
			entity->LoadGeometry(0, geometry);
			entity->SetSlotFlags(0, entity->GetSlotFlags(0)
				| ENTITY_SLOT_RENDER_AFTER_POSTPROCESSING | ENTITY_SLOT_RENDER_NEAREST);
			if (IEntityRender* render = entity->GetRenderInterface())
				if (IRenderNode* node = render->GetRenderNode())
					node->SetRndFlags(ERF_HUD | ERF_RENDER_ALWAYS | ERF_NO_DECALNODE_DECALS, true);
			m_pHUDRootEntity->AttachChild(entity);
			m_HUDEnties.push_back(entity->GetId());
		}
	}
	SetVisible(false);
	if (IViewSystem* views = gEnv->pGameFramework->GetIViewSystem())
		views->AddListener(this);
	CHUDEventDispatcher::CallEvent(SHUDEvent(eHUDEvent_OnHUDLoadDone));
}

void CUIHUD3D::RemoveHudEntities()
{
	if (gEnv && gEnv->pGameFramework)
		if (IViewSystem* views = gEnv->pGameFramework->GetIViewSystem())
			views->RemoveListener(this);

	if (gEnv && gEnv->pEntitySystem)
	{
		IEntitySystem& entities = *gEnv->pEntitySystem;
		if (m_HUDRootEntityId)
			entities.RemoveEntityEventListener(m_HUDRootEntityId, ENTITY_EVENT_DONE, this);
		for (EntityId id : m_HUDEnties)
			entities.RemoveEntity(id, true);
		if (m_HUDRootEntityId)
			entities.RemoveEntity(m_HUDRootEntityId, true);
	}
	m_pHUDRootEntity = nullptr;
	m_HUDRootEntityId = 0;
	m_HUDEnties.clear();
	ReleaseNativeCanvas();
}

////////////////////////////////////////////////////////////////////////////
void CUIHUD3D::SetVisible(bool visible)
{
	visible = visible && m_materialBound;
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
		pHud3D->RefreshVisibility();
	}


	if (GameUI::IGameUIService* const pService = g_pGame->GetUI()->GetGameUIService())
	{
		using TField = GameUI::SBusinessEventField;
		using TValue = GameUI::SBusinessValue;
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
	RefreshVisibility();
	return true;
}

////////////////////////////////////////////////////////////////////////////
REGISTER_UI_EVENTSYSTEM(CUIHUD3D);
