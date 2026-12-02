#include "StdAfx.h"
#include "GameUIService.h"
#include "../../EquipmentLoadout.h"
#include "../../FireMode.h"
#include "../../FireModeParams.h"
#include "../../Game.h"
#include "../../GameActions.h"
#include "../../GameRules.h"
#include "../../GameRulesModules/IGameRulesPlayerStatsModule.h"
#include "../../Network/Lobby/GameLobby.h"
#include "../../PlaylistManager.h"
#include "../../ScreenResolution.h"
#include "../../Weapon.h"
#include "../ProfileOptions.h"
#include "../UIDialogs.h"
#include "../UIManager.h"
#include "../UIMenuEvents.h"
#include "../UITypes.h"

#include <CryAction/IActionMapManager.h>
#include <CryGame/IGameFramework.h>
#include <CryInput/IHardwareMouse.h>
#include <CryLobby/ICryLobby.h>
#include <CryLobby/ICryMatchMaking.h>
#include <CryPhysics/physinterface.h>
#include <CryRenderer/IStereoRenderer.h>
#include <CryString/CryPath.h>
#include <CrySystem/File/ICryPak.h>
#include <CrySystem/IConsole.h>
#include <CrySystem/ILocalizationManager.h>
#include <CrySystem/ISystem.h>
#include <CrySystem/ITimer.h>
#include <IActorSystem.h>
#include <IItem.h>
#include <IItemSystem.h>
#include <ILevelSystem.h>
#include <IPlayerProfiles.h>

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstring>
#include <string>

namespace GameUI
{
using Cry::GameUI::CanvasId;
using Cry::GameUI::ICryGameUI;
using Cry::GameUI::PrimaryViewport;
using Cry::GameUI::SBindingValue;
using Cry::GameUI::SListItem;
using Cry::GameUI::SListAction;
using Cry::GameUI::SListEntry;
using Cry::GameUI::SListField;

struct SLevelEntry
{
	std::string displayName;
	std::string commandName;
	std::string gameRules;
	std::vector<std::string> multiplayerRules;
	bool server = false;
};

struct SCrosshairState
{
	IWeapon* pWeapon = nullptr;
	const char* group = nullptr;
	int forcedCrosshairType = -1;
	bool forceOff = false;
	bool visible = true;
	bool zoomed = false;
	bool hitPending = false;
	float alpha = 1.0f;
	float fadeStartAlpha = 1.0f;
	float fadeTargetAlpha = 1.0f;
	float fadeDelay = 0.0f;
	float fadeDuration = 0.0f;
	float fadeElapsed = 0.0f;
	int shots = 0;
	float rangeUpdateDelay = 0.0f;

	void SelectWeapon(IWeapon* weapon)
	{
		if (pWeapon == weapon)
			return;
		pWeapon = weapon;
		forcedCrosshairType = -1;
		forceOff = false;
		visible = true;
		alpha = fadeStartAlpha = fadeTargetAlpha = 1.0f;
		fadeDelay = fadeDuration = fadeElapsed = 0.0f;
		shots = 0;
		zoomed = false;
		hitPending = false;
		rangeUpdateDelay = 0.0f;
	}

	void SetZoomed(bool value)
	{
		if (zoomed != value)
		{
			zoomed = value;
			shots = 0;
			rangeUpdateDelay = 0.0f;
		}
	}
};

namespace
{
constexpr const char* ReticleShots = "hud.reticleShots";
constexpr const char* ReticleAim = "hud.reticleAim";
constexpr const char* ReticleSpread = "hud.reticleSpread";
constexpr const char* BinocularReticle = "reticleBinoculars";
constexpr const char* ReticleHit = "reticleHit";
constexpr int ShotsForFullSpread = 60;
constexpr int HudScoreboardRows = 19;

struct SKeyboardBinding
{
	const char* action;
	const char* label;
};

constexpr SKeyboardBinding KeyboardBindings[] = {
	{ "moveforward", "Move forward" }, { "moveback", "Move backward" },
	{ "moveleft", "Move left" }, { "moveright", "Move right" },
	{ "jump", "Jump" }, { "crouch", "Crouch" }, { "sprint", "Sprint" }, { "use", "Interact" }
};

constexpr const char* PageNames[] = {
	"Bootstrap", "FrontEnd", "FrontEndBackdrop", "LevelSelect", "SinglePlayer", "Multiplayer", "Lobby", "Options",
	"MultiplayerJoin", "MultiplayerHost", "GraphicsOptions", "SoundOptions", "ControlOptions", "GameSettings",
	"GamepadLayout", "StereoOptions", "Profile", "UserStats", "WeaponCustomization",
	"Leaderboard", "Credits", "InGameMenu", "Hud", "HudChat", "Dialog", "DisplayConfirm", "Accessibility"
};

bool IsPage(const string& name)
{
	return std::any_of(std::begin(PageNames), std::end(PageNames),
		[&name](const char* page) { return name == page; });
}

SBusinessEventField TextField(uint64 id, const char* text)
{
	return { id, SBusinessValue::Utf8(text, static_cast<uint32>(std::strlen(text))) };
}

string ReadText(const SBusinessEvent& event, uint64 id)
{
	const SBusinessValue* field = event.Find(id);
	return field && field->type == EBusinessValueType::Utf8 && field->pUtf8Value
		? string(field->pUtf8Value, field->utf8Length) : string();
}

int64 ReadInteger(const SBusinessEvent& event, uint64 id, int64 fallback = 0)
{
	const SBusinessValue* field = event.Find(id);
	if (!field)
		return fallback;
	if (field->type == EBusinessValueType::SignedInteger)
		return field->signedIntegerValue;
	if (field->type == EBusinessValueType::UnsignedInteger && field->unsignedIntegerValue <= static_cast<uint64>(INT64_MAX))
		return static_cast<int64>(field->unsignedIntegerValue);
	return fallback;
}

float ReadNumber(const SBusinessEvent& event, uint64 id, float fallback)
{
	const SBusinessValue* field = event.Find(id);
	return field && field->type == EBusinessValueType::Number ? static_cast<float>(field->numberValue)
		: static_cast<float>(ReadInteger(event, id, static_cast<int64>(fallback)));
}

ICVar* CVar(const char* name)
{
	return gEnv->pConsole ? gEnv->pConsole->GetCVar(name) : nullptr;
}

int ReadCVarInt(const char* name, int fallback)
{
	const ICVar* value = CVar(name);
	return value ? value->GetIVal() : fallback;
}

float ReadCVarFloat(const char* name, float fallback)
{
	const ICVar* value = CVar(name);
	return value ? value->GetFVal() : fallback;
}

string MenuLabel(const char* label, const char* fallback)
{
	if (!label || !*label)
		return fallback;
	if (*label != '@')
		return label;
	string translated;
	ILocalizationManager* localization = gEnv->pSystem->GetLocalizationManager();
	return localization && localization->LocalizeLabel(label, translated) ? translated : string(fallback);
}

void SetCVar(const char* name, int value)
{
	if (ICVar* cvar = CVar(name))
		cvar->Set(value);
}

void SetCVar(const char* name, float value)
{
	if (ICVar* cvar = CVar(name))
		cvar->Set(value);
}

constexpr float MinStereoStrength = 0.5f;

IPlayerProfileManager* ProfileManager()
{
	return gEnv->pGameFramework ? gEnv->pGameFramework->GetIPlayerProfileManager() : nullptr;
}

template<class T>
T ProfileValue(IPlayerProfile* profile, const char* key, T fallback)
{
	if (profile)
		profile->GetAttribute(key, fallback, false);
	return fallback;
}

struct SProfileField
{
	const char* key;
	TFlowInputData value;
};

bool StoreProfileFields(std::initializer_list<SProfileField> fields)
{
	IPlayerProfileManager* profiles = ProfileManager();
	IPlayerProfile* profile = profiles ? profiles->GetCurrentProfile(profiles->GetCurrentUser()) : nullptr;
	if (!profile || profiles->IsLoadingProfile() || profiles->IsSavingProfile())
	{
		CryLogAlways("[GameUI] Preferences unavailable: no writable player profile is ready");
		return false;
	}
	struct SPrevious { const char* key; TFlowInputData value; bool present; };
	std::vector<SPrevious> previous;
	previous.reserve(fields.size());
	bool success = true;
	for (const auto& field : fields)
	{
		SPrevious entry{ field.key, {}, false };
		entry.present = profile->GetAttribute(field.key, entry.value, false);
		previous.push_back(std::move(entry));
		success &= profile->SetAttribute(field.key, field.value);
	}
	IPlayerProfileManager::EProfileOperationResult result = IPlayerProfileManager::ePOR_Unknown;
	if (success && profiles->SaveProfile(profiles->GetCurrentUser(), result, ePR_Options))
		return true;
	for (const auto& entry : previous)
		if (entry.present)
			profile->SetAttribute(entry.key, entry.value);
		else
			profile->DeleteAttribute(entry.key);
	CryLogAlways("[GameUI] Preferences save failed (operation %d)", static_cast<int>(result));
	return false;
}

float BoundNumber(ICryGameUI& ui, CanvasId canvas, const char* name, float fallback = 0.0f)
{
	SBindingValue value;
	return ui.GetBinding(canvas, name, value) && value.type == Cry::GameUI::EBindingType::Number
		? value.number : fallback;
}

bool BoundToggle(ICryGameUI& ui, CanvasId canvas, const char* name)
{
	SBindingValue value;
	return ui.GetBinding(canvas, name, value) && value.type == Cry::GameUI::EBindingType::Toggle && value.toggle;
}

string BoundText(ICryGameUI& ui, CanvasId canvas, const char* name)
{
	SBindingValue value;
	return ui.GetBinding(canvas, name, value) && value.type == Cry::GameUI::EBindingType::Text ? value.text : string();
}

bool ApplyLobbyNickname(ICryGameUI& ui, CanvasId canvas)
{
	SBindingValue value;
	if (!ui.GetBinding(canvas, "lobby.playerName", value) || value.type != Cry::GameUI::EBindingType::Text)
		return true;
	string name = value.text;
	name.Trim();
	ICVar* nickname = CVar("cl_nickname");
	if (!nickname || name.empty() || name.size() >= CRYLOBBY_USER_NAME_LENGTH)
	{
		ui.SetText(canvas, "status", "Enter a LAN player name of up to 31 UTF-8 bytes.");
		return false;
	}
	nickname->Set(name.c_str());
	return true;
}

CanvasId LoadPage(ICryGameUI& ui, const string& page)
{
	const string asset = string("GameUI/GameSDK/") + page + ".uicanvas";
	if (ICryPak* pak = gEnv->pCryPak)
	{
		const string projectPath = PathUtil::Make(pak->GetGameFolder(), asset);
		const string relativePath = PathUtil::IsRelativePath(projectPath.c_str()) ? string("./") + projectPath : projectPath;
		if (pak->IsFileExist(relativePath.c_str()))
			return ui.CreateCanvas(relativePath.c_str());
	}
	const string enginePath = string("%ENGINE%/") + asset;
	if (page == "Accessibility" && gEnv->pCryPak && !gEnv->pCryPak->IsFileExist(enginePath.c_str()))
		return ui.CreateCanvas("%ENGINE%/GameUI/GameSDK.uicanvas");
	return ui.CreateCanvas(enginePath.c_str());
}

std::string NormalizeLevelCommandName(const char* pathValue, const char* fallbackName)
{
	std::string path = pathValue != nullptr ? pathValue : "";
	std::replace(path.begin(), path.end(), '\\', '/');
	std::string lowerPath = path;
	std::transform(lowerPath.begin(), lowerPath.end(), lowerPath.begin(),
		[](unsigned char value) { return static_cast<char>(std::tolower(value)); });

	const std::string marker = "/levels/";
	const size_t markerPosition = lowerPath.rfind(marker);
	if (markerPosition != std::string::npos)
		return path.substr(markerPosition + marker.size());
	if (lowerPath.compare(0, 7, "levels/") == 0)
		return path.substr(7);
	if (!path.empty())
		return path;
	return fallbackName != nullptr ? fallbackName : "";
}

std::string MakeLevelIdentity(std::string commandName)
{
	std::replace(commandName.begin(), commandName.end(), '\\', '/');
	std::transform(commandName.begin(), commandName.end(), commandName.begin(),
		[](unsigned char value) { return static_cast<char>(std::tolower(value)); });
	while (commandName.compare(0, 2, "./") == 0)
		commandName.erase(0, 2);
	while (!commandName.empty() && commandName.front() == '/')
		commandName.erase(commandName.begin());
	while (!commandName.empty() && commandName.back() == '/')
		commandName.pop_back();
	return commandName;
}

std::vector<SLevelEntry> EnumerateRuntimeLevels()
{
	std::vector<SLevelEntry> levels;
	std::vector<std::string> levelIdentities;
	ILevelSystem* const pLevelSystem = gEnv && gEnv->pGameFramework != nullptr
		? gEnv->pGameFramework->GetILevelSystem() : nullptr;
	if (pLevelSystem == nullptr)
		return levels;

	// Refresh from the same project root used by CLevelSystem during startup.
	// Scanning "levels" here produces relative paths in addition to the existing
	// project-root paths and therefore duplicates every menu entry.
	pLevelSystem->Rescan("", ILevelSystem::TAG_MAIN);

	const int levelCount = pLevelSystem->GetLevelCount();
	levels.reserve(levelCount > 0 ? static_cast<size_t>(levelCount) : 0u);
	for (int index = 0; index < levelCount; ++index)
	{
		ILevelInfo* const pInfo = pLevelSystem->GetLevelInfo(index);
		if (pInfo == nullptr)
			continue;

		SLevelEntry entry;
		const char* const pName = pInfo->GetName();
		const char* const pDisplayName = pInfo->GetDisplayName();
		entry.displayName = MenuLabel(pDisplayName, pName && *pName ? pName : "Unnamed level").c_str();
		entry.commandName = NormalizeLevelCommandName(pInfo->GetPath(), pName);

		const char* const pDefaultRules = pInfo->GetDefaultGameRules();
		entry.gameRules = pDefaultRules != nullptr && pDefaultRules[0] != '\0'
			? pDefaultRules : "SinglePlayer";
		std::string lowerCommand = entry.commandName;
		std::transform(lowerCommand.begin(), lowerCommand.end(), lowerCommand.begin(),
			[](unsigned char value) { return static_cast<char>(std::tolower(value)); });
		entry.server = lowerCommand.find("multiplayer/") == 0
			|| entry.gameRules == "TeamInstantAction"
			|| entry.gameRules == "InstantAction";
		if (entry.server && entry.gameRules == "SinglePlayer")
			entry.gameRules = pInfo->SupportsGameType("TeamInstantAction") && !pInfo->SupportsGameType("InstantAction")
				? "TeamInstantAction" : "InstantAction";
		if (entry.server)
		{
			entry.multiplayerRules.push_back(entry.gameRules);
			if (IGameRulesSystem* rulesSystem = gEnv->pGameFramework->GetIGameRulesSystem())
			{
				std::vector<const char*> declaredRules(pInfo->GetGameRulesCount());
				const size_t count = pInfo->GetGameRules(declaredRules.data(), declaredRules.size());
				for (size_t ruleIndex = 0; ruleIndex < count; ++ruleIndex)
				{
					const char* name = rulesSystem->GetGameRulesName(declaredRules[ruleIndex]);
					if (name && cry_stricmp(name, "SinglePlayer") != 0
					    && std::none_of(entry.multiplayerRules.begin(), entry.multiplayerRules.end(),
					        [name](const std::string& rule) { return cry_stricmp(rule.c_str(), name) == 0; }))
						entry.multiplayerRules.emplace_back(name);
				}
			}
		}

		// Keep the UI stable even if another subsystem has previously rescanned the
		// catalogue from a different root. Level commands are case-insensitive.
		const std::string identity = MakeLevelIdentity(entry.commandName);
		if (identity.empty()
			|| std::find(levelIdentities.begin(), levelIdentities.end(), identity)
				!= levelIdentities.end())
		{
			continue;
		}
		levelIdentities.push_back(identity);
		levels.push_back(std::move(entry));
	}

	std::sort(levels.begin(), levels.end(), [](const SLevelEntry& lhs,
		const SLevelEntry& rhs)
	{
		return lhs.commandName < rhs.commandName;
	});
	return levels;
}

float ClampUnit(float value)
{
	return std::max(0.0f, std::min(value, 1.0f));
}

IWeapon* GetClientWeapon()
{
	if (!gEnv || gEnv->pGameFramework == nullptr)
		return nullptr;
	IActor* const pActor = gEnv->pGameFramework->GetClientActor();
	IItem* const pItem = pActor != nullptr ? pActor->GetCurrentItem() : nullptr;
	return pItem != nullptr ? pItem->GetIWeapon() : nullptr;
}

IInventory* GetClientInventory()
{
	IActor* actor = gEnv->pGameFramework ? gEnv->pGameFramework->GetClientActor() : nullptr;
	return actor ? actor->GetInventory() : nullptr;
}

CWeapon* GetInventoryWeapon(const IInventory& inventory, EntityId id)
{
	IItemSystem* items = gEnv->pGameFramework->GetIItemSystem();
	IItem* item = items && inventory.FindItem(id) >= 0 ? items->GetItem(id) : nullptr;
	return item ? static_cast<CWeapon*>(item->GetIWeapon()) : nullptr;
}

const char* GetClientWeaponClassName()
{
	if (!gEnv || gEnv->pGameFramework == nullptr)
		return "";
	IActor* const pActor = gEnv->pGameFramework->GetClientActor();
	IItem* const pItem = pActor != nullptr ? pActor->GetCurrentItem() : nullptr;
	IEntity* const pEntity = pItem != nullptr ? pItem->GetEntity() : nullptr;
	IEntityClass* const pClass = pEntity != nullptr ? pEntity->GetClass() : nullptr;
	return pClass != nullptr && pClass->GetName() != nullptr ? pClass->GetName() : "";
}

const char* GetStockReticleGroup(const char* weaponClass)
{
	if (std::strcmp(weaponClass, "Pistol") == 0)
		return "reticlePistol";
	if (std::strcmp(weaponClass, "Rifle") == 0)
		return "reticleRifle";
	if (std::strcmp(weaponClass, "Shotgun") == 0 || std::strcmp(weaponClass, "RocketLauncher") == 0)
		return "reticleShotgun";
	if (std::strcmp(weaponClass, "Binoculars") == 0)
		return BinocularReticle;
	return nullptr;
}

bool StockWeaponHasNoReticle(const char* weaponClass)
{
	// Hand grenades use their authored fire-mode reticle. These other sample items have no matching HUD 2D frame.
	constexpr const char* classes[] = { "HMG", "TurretGun",
		"NoWeapon", "PickAndThrowWeapon", "CoaxialGun", "TankCannon", "Fists" };
	return std::any_of(std::begin(classes), std::end(classes),
		[weaponClass](const char* name) { return std::strcmp(weaponClass, name) == 0; });
}

int GetConfiguredCrosshairType(IWeapon* pWeapon)
{
	if (pWeapon == nullptr)
		return eHCH_None;
	IFireMode* const pFireMode = pWeapon->GetFireMode(pWeapon->GetCurrentFireMode());
	if (pFireMode == nullptr)
		return eHCH_None;

	// GameSDK fire modes derive from CFireMode. The authored crosshair enum lives
	// in the shared fire-mode parameters and is deliberately independent of the
	// weapon class name, so accessories and newly added weapons keep working.
	const CFireMode* const pGameFireMode = static_cast<const CFireMode*>(pFireMode);
	const SFireModeParams* const pParams = pGameFireMode->GetShared();
	if (pParams == nullptr)
		return eHCH_Normal;
	const int configuredType = static_cast<int>(pParams->fireparams.crosshair);
	return configuredType >= eHCH_None && configuredType < eHCH_END_DONOTUSE
		? configuredType : eHCH_Normal;
}

float GetCrosshairSpread(IWeapon* pWeapon)
{
	if (pWeapon == nullptr)
		return 0.0f;
	IFireMode* const pFireMode = pWeapon->GetFireMode(pWeapon->GetCurrentFireMode());
	if (pFireMode == nullptr)
		return 0.0f;
	const float minimum = pFireMode->GetMinSpread();
	const float maximum = pFireMode->GetMaxSpread();
	if (maximum <= minimum + 0.0001f)
		return 0.0f;
	return ClampUnit((pFireMode->GetSpreadForHUD() - minimum) / (maximum - minimum));
}

const char* GetConfiguredReticleGroup(int type)
{
	switch (type)
	{
	case eHCH_None: return nullptr;
	case eHCH_Shotgun: return "reticleConfiguredShotgun";
	case eHCH_LTAG: return "reticleConfiguredLTAG";
	case eHCH_Gaus: return "reticleConfiguredGauss";
	default: return "reticleConfiguredNormal";
	}
}

void UpdateRangefinder(ICryGameUI& ui, CanvasId canvas)
{
	const CCamera& camera = gEnv->pSystem->GetViewCamera();
	IPhysicalEntity* skipped[16];
	IActor* actor = gEnv->pGameFramework->GetClientActor();
	const int skipCount = actor ? actor->GetPhysicalSkipEntities(skipped, CRY_ARRAY_COUNT(skipped)) : 0;
	ray_hit hit;
	const bool found = gEnv->pPhysicalWorld && gEnv->pPhysicalWorld->RayWorldIntersection(camera.GetPosition(),
		camera.GetViewdir() * 201.0f, ent_all, rwi_stop_at_pierceable | rwi_colltype_any, &hit, 1, skipped, skipCount) > 0;
	const int meters = found ? static_cast<int>(hit.dist) : 201;
	const string text = meters <= 200 ? string().Format("%dm", meters) : string("\xE2\x88\x9E");
	ui.SetText(canvas, "binocularDistance", text.c_str());
	ui.SetText(canvas, "binocularDistanceGlow", text.c_str());
}

std::map<uint64, string> DisplayModes()
{
	std::map<uint64, string> modes;
	const auto add = [&modes](int width, int height)
	{
		if (width >= 640 && height >= 480 && width <= 16384 && height <= 16384)
			modes.emplace((static_cast<uint64>(width) << 32) | static_cast<uint32>(height),
				string().Format("%d × %d", width, height));
	};
	add(ReadCVarInt("r_Width", 1280), ReadCVarInt("r_Height", 720));
	for (unsigned index = 0; index < ScreenResolution::GetNumScreenResolutions(); ++index)
	{
		ScreenResolution::SScreenResolution mode;
		ScreenResolution::GetScreenResolutionAtIndex(index, mode);
		add(mode.iWidth, mode.iHeight);
	}
	if (modes.size() < 2)
	{
		add(1280, 720);
		add(1600, 900);
		add(1920, 1080);
	}
	return modes;
}
}

CGameUIService::CGameUIService(ISystem& system)
	: m_system(system)
	, m_crosshair(std::make_unique<SCrosshairState>())
{
}

CGameUIService::~CGameUIService()
{
	Shutdown();
}

bool CGameUIService::Initialize()
{
	m_input = gEnv->pInput;
	if (m_input)
		m_input->AddEventListener(this);
	if (ICryGameUI* ui = GetRuntime())
	{
		ui->RegisterBinding({ ReticleShots, Cry::GameUI::EBindingType::Number, "Normalized shots in the current trigger hold" });
		ui->RegisterBinding({ ReticleAim, Cry::GameUI::EBindingType::Number, "Reticle aiming state" });
		ui->RegisterBinding({ ReticleSpread, Cry::GameUI::EBindingType::Number, "Normalized weapon spread" });
		return true;
	}
	return false;
}

ICryGameUI* CGameUIService::GetRuntime() const
{
	Cry::IPluginManager* manager = m_system.GetIPluginManager();
	return manager ? manager->QueryPlugin<ICryGameUI>() : nullptr;
}

bool CGameUIService::IsAvailable() const
{
	return !m_stopping && GetRuntime() != nullptr;
}

bool CGameUIService::SetPageVisible(const string& page, bool visible, bool keepForTransition)
{
	const auto existing = m_pages.find(page);
	ICryGameUI* ui = GetRuntime();
	if (!visible)
	{
		if (ui && existing != m_pages.end() && !keepForTransition)
			ui->RemoveViewportLayer(PrimaryViewport, existing->second.canvas);
		if (existing != m_pages.end() && existing->second.visible)
		{
			existing->second.visible = false;
			if (ui)
				while (!ui->PopAction(existing->second.canvas).empty()) {}
			if (page == "Hud")
			{
				SetHudChatVisible(false);
				SetHudScoreboardVisible(false);
				m_chatLines.clear();
				if (ui)
					ui->SetText(existing->second.canvas, "chatHistory", "");
				UnregisterHudEvents();
			}
			if (page == "ControlOptions")
				m_keyboardCapture = 0;
			UpdateCursor();
			CryLog("[GameUI] Closed native page %s", page.c_str());
		}
		return true;
	}
	if (!m_presentationEnabled || !ui || !IsPage(page))
		return false;
	if (existing != m_pages.end() && existing->second.visible)
		return true;
	const CanvasId canvas = existing == m_pages.end() ? LoadPage(*ui, page) : existing->second.canvas;
	if (!canvas)
	{
		CryWarning(VALIDATOR_MODULE_GAME, VALIDATOR_WARNING, "[GameUI] Could not load page '%s'", page.c_str());
		return false;
	}
	const bool backdrop = page == "FrontEndBackdrop";
	const bool interactive = page != "Hud" && page != "Bootstrap" && !backdrop;
	const int order = backdrop ? -10 : page == "Hud" ? 0 : page == "Bootstrap" ? 40
		: page == "Dialog" ? 30 : page == "DisplayConfirm" ? 25 : page == "HudChat" ? 20 : 10;
	if (!ui->SetViewportLayer(PrimaryViewport, canvas, order, interactive, page != "Hud" && !backdrop))
	{
		if (existing == m_pages.end())
			ui->DestroyCanvas(canvas);
		return false;
	}
	m_pages[page] = { canvas, true };
	SetPageData(page, canvas);
	if (page == "Hud")
	{
		RegisterHudEvents();
	}
	UpdateCursor();
	CryLogAlways("[GameUI] Opened native page %s", page.c_str());
	return true;
}

void CGameUIService::UpdateCursor()
{
	const bool wanted = m_presentationEnabled && std::any_of(m_pages.begin(), m_pages.end(), [](const auto& entry)
	{
		return entry.second.visible && entry.first != "Hud" && entry.first != "HudChat"
			&& entry.first != "Bootstrap" && entry.first != "FrontEndBackdrop";
	});
	if (wanted == m_mouseVisible || !gEnv->pHardwareMouse)
		return;
	m_mouseVisible = wanted;
	if (wanted)
		gEnv->pHardwareMouse->IncrementCounter();
	else
		gEnv->pHardwareMouse->DecrementCounter();
}

bool CGameUIService::OpenRoot(const string& page)
{
	if (!m_navigation.empty() && m_navigation.front() == page)
		return true;
	if (!SetPageVisible(page, true))
		return false;
	SetHudChatVisible(false);
	SetHudScoreboardVisible(false);
	for (const string& previous : m_navigation)
		if (previous != page)
			SetPageVisible(previous, false);
	m_navigation.clear();
	m_navigation.push_back(page);
	SetPageVisible("FrontEndBackdrop", page == "FrontEnd" || page == "Lobby");
	return true;
}

void CGameUIService::FinishPageChange(const string& outgoing, const string& incoming, bool reverse)
{
	ICryGameUI* ui = GetRuntime();
	const bool transitioning = ui && ui->TransitionViewportPages(PrimaryViewport,
		m_pages.at(outgoing).canvas, m_pages.at(incoming).canvas, reverse);
	SetPageVisible(outgoing, false, transitioning);
	if (transitioning)
		CryLog("[GameUI] Transition from %s to %s", outgoing.c_str(), incoming.c_str());
}

bool CGameUIService::Navigate(const string& page)
{
	if (page == "FrontEndBackdrop" || m_navigation.empty() || m_navigation.back() == page
	    || std::find(m_navigation.begin(), m_navigation.end(), page) != m_navigation.end())
		return false;
	if (page == "SinglePlayer" && m_navigation.front() == "FrontEnd" && g_pGame->IsGameTypeInitialized(true) && !gEnv->IsEditor())
		Send("Lobby.SetMultiplayer", { { Field::Enabled, SBusinessValue::Boolean(false) } });
	if (!SetPageVisible(page, true))
		return false;
	FinishPageChange(m_navigation.back(), page, false);
	m_navigation.push_back(page);
	return true;
}

bool CGameUIService::Back()
{
	if (m_navigation.empty())
		return false;
	if (m_navigation.size() > 1)
	{
		const string& previous = m_navigation[m_navigation.size() - 2];
		if (!SetPageVisible(previous, true))
			return false;
		FinishPageChange(m_navigation.back(), previous, true);
		m_navigation.pop_back();
		return true;
	}
	if (m_navigation.back() == "InGameMenu")
		return ResumeGame();
	if (m_navigation.back() == "Lobby")
		return Send("Lobby.LeaveGame");
	return false;
}

bool CGameUIService::ResumeGame()
{
	if (gEnv->bMultiplayer)
	{
		CEquipmentLoadout* loadout = g_pGame->GetEquipmentLoadout();
		CGameRules* rules = g_pGame->GetGameRules();
		const auto page = m_pages.find("InGameMenu");
		if (loadout && rules && page != m_pages.end() && page->second.visible)
		{
			const uint64 choice = GetRuntime()->GetSelectedListKey(page->second.canvas, "playerClass");
			if (choice > 0 && choice <= loadout->GetCurrentPackageGroup().m_packages.size()
			    && static_cast<int>(choice - 1) != loadout->GetSelectedPackage())
			{
				loadout->SetSelectedPackage(static_cast<int>(choice - 1));
				rules->SetPendingLoadoutChange();
			}
		}
	}
	return Send("Game.ClosePauseMenu");
}

void CGameUIService::CloseMenu()
{
	for (const string& page : m_navigation)
		SetPageVisible(page, false);
	m_navigation.clear();
	SetPageVisible("FrontEndBackdrop", false);
	const auto remaining = std::remove_if(m_dialogs.begin(), m_dialogs.end(),
		[](const SDialog& dialog) { return dialog.confirmedCommand != nullptr; });
	if (remaining != m_dialogs.end())
	{
		m_dialogs.erase(remaining, m_dialogs.end());
		RenderDialog();
	}
}

bool CGameUIService::HandleBack()
{
	if (!IsAvailable() || !m_presentationEnabled || !g_pGame || (gEnv->pConsole && gEnv->pConsole->IsOpened()))
		return false;
	if (IsPageVisible("HudChat"))
	{
		SetHudChatVisible(false);
		return true;
	}
	if (!m_dialogs.empty())
	{
		FinishDialog(eDR_Canceled);
		return true;
	}
	if (m_trialEnds > 0.0f)
	{
		FinishDisplayTrial(false);
		return true;
	}
	if (!m_navigation.empty())
		return Back();
	const auto hud = m_pages.find("Hud");
	if (hud != m_pages.end() && hud->second.visible)
	{
		if (CUIMenuEvents* menu = UIEvents::Get<CUIMenuEvents>())
		{
			menu->DisplayIngameMenu(true);
			return true;
		}
	}
	return false;
}

bool CGameUIService::OnInputEvent(const SInputEvent& event)
{
	if (m_menuOpeningKey != eKI_Unknown && event.keyId == m_menuOpeningKey)
	{
		if (event.state == eIS_Released)
			m_menuOpeningKey = eKI_Unknown;
		return true;
	}
	if (m_scoreboardKey != eKI_Unknown && event.keyId == m_scoreboardKey)
	{
		if (event.state == eIS_Released)
		{
			m_scoreboardKey = eKI_Unknown;
			SetHudScoreboardVisible(false);
		}
		return true;
	}
	if (event.state != eIS_Pressed || (gEnv->pConsole && gEnv->pConsole->IsOpened()))
		return false;
	if (event.deviceType == eIDT_Keyboard && gEnv->bMultiplayer && IsPageVisible("Hud")
	    && !IsPageVisible("HudChat") && m_navigation.empty() && m_dialogs.empty())
	{
		// The front-end action map is inactive during native gameplay. Retain its configured key binding.
		IActionMapManager* maps = gEnv->pGameFramework ? gEnv->pGameFramework->GetIActionMapManager() : nullptr;
		const SActionInput* input = maps ? maps->GetActionInput("menu", g_pGame->Actions().menu_scoreboard_open, eAID_KeyboardMouse, 0) : nullptr;
		if (input ? stricmp(input->input.c_str(), event.keyName.c_str()) == 0 : event.keyId == eKI_Tab)
		{
			SetHudScoreboardVisible(true);
			if (m_scoreboardVisible)
			{
				m_scoreboardKey = event.keyId;
				return true;
			}
		}
	}
	if (event.keyId == eKI_Escape && IsPageVisible("HudChat"))
	{
		ICryGameUI* ui = GetRuntime();
		if (!ui || !ui->HandleInputEvent(m_pages.at("HudChat").canvas, event))
			SetHudChatVisible(false);
		return true;
	}
	if (m_keyboardCapture && event.deviceType == eIDT_Keyboard)
	{
		const uint64 binding = m_keyboardCapture;
		m_keyboardCapture = 0;
		ICryGameUI* ui = GetRuntime();
		const auto page = m_pages.find("ControlOptions");
		if (!ui || page == m_pages.end() || !page->second.visible)
			return false;
		const CanvasId canvas = page->second.canvas;
		if (event.keyId == eKI_Escape)
		{
			ui->SetText(canvas, "status", "Key binding canceled.");
			return true;
		}
		IActionMapManager* maps = gEnv->pGameFramework ? gEnv->pGameFramework->GetIActionMapManager() : nullptr;
		const ActionId action(KeyboardBindings[binding - 1].action);
		const SActionInput* existing = maps ? maps->GetActionInput("player", action, eAID_KeyboardMouse, 0) : nullptr;
		const string previous = existing ? string(existing->input.c_str()) : string();
		const char* replacement = event.keyName.c_str();
		bool saved = previous == replacement && !previous.empty();
		if (!saved && !previous.empty() && *replacement && maps->ReBindActionInput("player", action, previous.c_str(), replacement))
		{
			IPlayerProfileManager* profiles = ProfileManager();
			IPlayerProfileManager::EProfileOperationResult result;
			saved = profiles && !profiles->IsSavingProfile() && !profiles->IsLoadingProfile()
			    && profiles->SaveProfile(profiles->GetCurrentUser(), result, ePR_Options);
			if (!saved)
				maps->ReBindActionInput("player", action, replacement, previous.c_str());
		}
		ui->SetText(canvas, "status", saved ? "Keyboard binding saved." : "The selected key could not be assigned.");
		RefreshKeyboardBindings();
		return true;
	}
	// CryGameUI owns navigation and composition whenever a modal page is visible.
	if (!m_navigation.empty() || !m_dialogs.empty() || (event.keyId != eKI_Escape && event.keyId != eKI_XI_Start) || !HandleBack())
		return false;
	m_menuOpeningKey = event.keyId;
	return true;
}

void CGameUIService::SetRuntimePresentationEnabled(bool enabled)
{
	if (m_presentationEnabled == enabled)
		return;
	m_presentationEnabled = enabled;
	if (!enabled)
	{
		m_menuOpeningKey = eKI_Unknown;
		m_scoreboardKey = eKI_Unknown;
		SetHudChatVisible(false);
		SetHudScoreboardVisible(false);
		FinishDisplayTrial(false);
		m_navigation.clear();
		for (const auto& page : m_pages)
			SetPageVisible(page.first, false);
	}
	else
		RenderDialog();
}

void CGameUIService::RefreshList(const char* page, const std::map<uint64, string>& rows)
{
	const auto found = m_pages.find(page);
	ICryGameUI* ui = GetRuntime();
	if (!ui || found == m_pages.end())
		return;
	std::vector<SListItem> items;
	items.reserve(rows.size());
	for (const auto& row : rows)
		items.push_back({ row.first, row.second.c_str() });
	ui->SetListItems(found->second.canvas, "entries", items.data(), items.size());
}

void CGameUIService::RefreshStatistics(const char* page, const std::vector<SStatisticRow>& rows)
{
	const auto found = m_pages.find(page);
	ICryGameUI* ui = GetRuntime();
	if (!ui || found == m_pages.end())
		return;

	const CanvasId canvas = found->second.canvas;
	std::vector<SListField> values(rows.size());
	std::vector<SListEntry> entries;
	entries.reserve(rows.size());
	for (size_t index = 0; index < rows.size(); ++index)
	{
		const SStatisticRow& row = rows[index];
		values[index] = { "value", SBindingValue::Text(row.value.c_str()) };
		entries.push_back({ static_cast<uint64>(index) + 1, row.label.c_str(), 0, &values[index], 1 });
	}
	ui->SetListEntries(canvas, "entries", entries.data(), entries.size());
	ui->SetGroupVisible(canvas, "statsData", !entries.empty());
}

void CGameUIService::RefreshHostGameTypes(ICryGameUI& ui, CanvasId canvas)
{
	const uint64 levelKey = ui.GetSelectedListKey(canvas, "entries");
	std::vector<SListItem> choices;
	if (levelKey > 0 && levelKey <= m_levels.size())
	{
		const auto& rules = m_levels[levelKey - 1].multiplayerRules;
		choices.reserve(rules.size());
		for (size_t i = 0; i < rules.size(); ++i)
			choices.push_back({ i + 1, rules[i].c_str() });
	}
	ui.SetListItems(canvas, "rules", choices.data(), choices.size());
	if (!choices.empty())
		ui.SetSelectedListKey(canvas, "rules", choices.front().key);
}

void CGameUIService::RefreshServers()
{
	const auto page = m_pages.find("MultiplayerJoin");
	ICryGameUI* ui = GetRuntime();
	if (!ui || page == m_pages.end())
		return;
	const CanvasId canvas = page->second.canvas;
	string filter = BoundText(*ui, canvas, "server.filter");
	ui->SetGroupVisible(canvas, "discoveryOptions", !m_servers.empty() || !filter.empty());
	filter.MakeLower();
	const string sort = BoundText(*ui, canvas, "server.sort");
	std::vector<const std::pair<const uint64, SServer>*> filtered;
	for (const auto& row : m_servers)
	{
		string searchable = row.second.name + " " + row.second.map;
		searchable.MakeLower();
		if (filter.empty() || searchable.find(filter.c_str()) != string::npos)
			filtered.push_back(&row);
	}
	std::sort(filtered.begin(), filtered.end(), [&sort](const auto* a, const auto* b)
	{
		if (sort == "ping" && a->second.ping != b->second.ping)
			return a->second.ping < b->second.ping;
		if (sort == "players" && a->second.players != b->second.players)
			return a->second.players > b->second.players;
		const int name = a->second.name.CompareNoCase(b->second.name.c_str());
		return name ? name < 0 : a->first < b->first;
	});
	std::vector<std::array<SListField, 4>> fields(filtered.size());
	std::vector<SListEntry> entries;
	entries.reserve(filtered.size());
	for (size_t i = 0; i < filtered.size(); ++i)
	{
		const auto& row = *filtered[i];
		const string players = string().Format("%lld/%lld", static_cast<long long>(row.second.players),
			static_cast<long long>(row.second.capacity));
		const string ping = string().Format("%lld ms", static_cast<long long>(row.second.ping));
		const auto favorite = m_favoriteServers.find(row.first);
		fields[i] = { SListField{ "row.map", SBindingValue::Text(PathUtil::GetFile(row.second.map.c_str())) },
		              SListField{ "row.players", SBindingValue::Text(players.c_str()) },
		              SListField{ "row.ping", SBindingValue::Text(ping.c_str()) },
		              SListField{ "row.favorite", SBindingValue::Toggle(favorite != m_favoriteServers.end() && favorite->second) } };
		entries.push_back({ row.first, row.second.name.c_str(), 0, fields[i].data(), fields[i].size() });
	}
	ui->SetListEntries(canvas, "entries", entries.data(), entries.size());
	if (m_serverSelection)
		ui->SetSelectedListKey(canvas, "entries", m_serverSelection);
}

void CGameUIService::RefreshKeyboardBindings()
{
	IActionMapManager* maps = gEnv->pGameFramework ? gEnv->pGameFramework->GetIActionMapManager() : nullptr;
	std::map<uint64, string> rows;
	if (maps)
		for (size_t i = 0; i < CRY_ARRAY_COUNT(KeyboardBindings); ++i)
		{
			const auto& binding = KeyboardBindings[i];
			if (const auto* key = maps->GetActionInput("player", ActionId(binding.action), eAID_KeyboardMouse, 0))
				rows.emplace(i + 1, string().Format("%s   ·   %s", binding.label, key->input.c_str()));
		}
	RefreshList("ControlOptions", rows);
}

void CGameUIService::UpdateWeaponSelection(ICryGameUI& ui, CanvasId canvas, bool refresh, const char* operation)
{
	IInventory* inventory = GetClientInventory();
	const EntityId id = static_cast<EntityId>(ui.GetSelectedListKey(canvas, "entries"));
	CWeapon* weapon = inventory && id ? GetInventoryWeapon(*inventory, id) : nullptr;
	const bool allowed = ReadCVarInt("g_allowWeaponCustomisation", 1) != 0;
	if (refresh)
	{
		std::vector<SListItem> entries;
		if (weapon && allowed)
		{
			const auto& accessories = weapon->GetCompatibleAccessories();
			for (size_t i = 0; i < accessories.size(); ++i)
			{
				const auto& name = accessories[i];
				auto* accessory = gEnv->pEntitySystem->GetClassRegistry()->FindClass(name.c_str());
				if (accessory)
					entries.push_back({ i + 1, name.c_str() });
			}
		}
		ui.SetListItems(canvas, "accessories", entries.data(), entries.size());
		ui.SetGroupVisible(canvas, "accessories", !entries.empty());
		ui.SetText(canvas, "status", !allowed ? "Weapon customization is disabled in this match."
			: weapon && entries.empty() ? "No compatible attachments for this weapon." : "");
	}

	const uint64 selection = ui.GetSelectedListKey(canvas, "accessories");
	const string* name = allowed && weapon && selection > 0 && selection <= weapon->GetCompatibleAccessories().size()
		? &weapon->GetCompatibleAccessories()[static_cast<int>(selection - 1)] : nullptr;
	auto* accessory = name ? gEnv->pEntitySystem->GetClassRegistry()->FindClass(name->c_str()) : nullptr;
	const bool attached = accessory && weapon->HasAccessory(accessory);
	const bool canAttach = accessory && !attached && inventory->HasAccessory(accessory);
	ui.SetGroupVisible(canvas, "attach", canAttach);
	ui.SetGroupVisible(canvas, "detach", attached);
	if (operation && canAttach && std::strcmp(operation, "attach") == 0)
		weapon->SwitchAccessory(ItemString(name->c_str()));
	else if (operation && attached && std::strcmp(operation, "detach") == 0)
		weapon->DetachAccessory(ItemString(name->c_str()));
}

void CGameUIService::SetPageData(const string& page, CanvasId canvas)
{
	ICryGameUI& ui = *GetRuntime();
	if (page == "InGameMenu")
	{
		ui.SetGroupVisible(canvas, "singlePlayer", !gEnv->bMultiplayer);
		CEquipmentLoadout* loadout = gEnv->bMultiplayer ? g_pGame->GetEquipmentLoadout() : nullptr;
		std::vector<string> classLabels;
		std::vector<SListItem> classes;
		if (loadout)
		{
			const auto& packages = loadout->GetCurrentPackageGroup().m_packages;
			classLabels.reserve(packages.size());
			classes.reserve(packages.size());
			for (const auto& package : packages)
			{
				classLabels.push_back(MenuLabel(package.m_displayName.c_str(), package.m_name.c_str()));
				classes.push_back({ classLabels.size(), classLabels.back().c_str() });
			}
		}
		ui.SetGroupVisible(canvas, "playerClass", !classes.empty());
		if (loadout && !classes.empty())
		{
			ui.SetListItems(canvas, "playerClass", classes.data(), classes.size());
			const uint64 selected = static_cast<uint64>(loadout->GetSelectedPackage() + 1);
			if (selected > 0 && selected <= classes.size() &&
			    (m_navigation.empty() || m_navigation.front() != "InGameMenu"))
				ui.SetSelectedListKey(canvas, "playerClass", selected);
		}
		if (gEnv->bMultiplayer)
			ui.HandleKey(canvas, Cry::GameUI::EKey::Next);
	}
	else if (page == "LevelSelect" || page == "MultiplayerHost" || page == "SinglePlayer")
	{
		m_levels = EnumerateRuntimeLevels();
		std::map<uint64, string> rows;
		for (size_t index = 0; index < m_levels.size(); ++index)
		{
			const SLevelEntry& level = m_levels[index];
			if (page == "SinglePlayer" || (page == "MultiplayerHost") == level.server)
				rows.emplace(index + 1, level.displayName.c_str());
		}
		RefreshList(page.c_str(), rows);
		ui.SetText(canvas, "status", rows.empty() ? "No installed levels for this mode." : "");
		if (page == "MultiplayerHost")
			RefreshHostGameTypes(ui, canvas);
		else
		{
			const int value = ReadCVarInt("g_difficultyLevel", eDifficulty_Normal);
			const int difficulty = value > eDifficulty_Default && value < eDifficulty_COUNT ? value : eDifficulty_Normal;
			ui.SetBinding(canvas, "single.difficulty", SBindingValue::Text(string().Format("%d", difficulty).c_str()));
		}
	}
	else if (page == "MultiplayerJoin")
	{
		if (m_levels.empty())
			m_levels = EnumerateRuntimeLevels();
		RefreshServers();
	}
	else if (page == "UserStats")
		RefreshStatistics(page.c_str(), m_statistics);
	else if (page == "Leaderboard")
		RefreshStatistics(page.c_str(), m_leaderboard);
	else if (page == "GraphicsOptions")
	{
		RefreshList(page.c_str(), DisplayModes());
		const int quality = clamp_tpl(ReadCVarInt("sys_spec", 3), 1, 4);
		if (!ui.SetBinding(canvas, "graphics.quality", SBindingValue::Text(string().Format("%d", quality).c_str())))
			ui.SetBinding(canvas, "graphics.quality", SBindingValue::Number((quality - 1) / 3.0f));
		ui.SetBinding(canvas, "graphics.fullscreen", SBindingValue::Toggle(ReadCVarInt("r_WindowType", 0) >= 2));
		const uint64 display = (uint64(ReadCVarInt("r_Width", 1280)) << 32) | uint32(ReadCVarInt("r_Height", 720));
		ui.SetSelectedListKey(canvas, "entries", display);
		ui.SetText(canvas, "status", "");
	}
	else if (page == "SoundOptions")
		Send("Settings.GetSound");
	else if (page == "StereoOptions")
	{
		const int mode = ReadCVarInt("r_StereoMode", 0);
		const auto output = static_cast<EStereoOutput>(ReadCVarInt("r_StereoOutput", 0));
		const bool sideBySide = output == EStereoOutput::STEREO_OUTPUT_SIDE_BY_SIDE
		    || output == EStereoOutput::STEREO_OUTPUT_SIDE_BY_SIDE_SQUEEZED;
		ui.SetBinding(canvas, "stereo.flip", SBindingValue::Text(ReadCVarInt("r_StereoFlipEyes", 0) ? "1" : "0"));
		const float strength = clamp_tpl(ReadCVarFloat("r_StereoStrength", 1.0f) - MinStereoStrength, 0.0f, 1.0f);
		ui.SetBinding(canvas, "stereo.strength", SBindingValue::Number(strength));
		ui.SetBinding(canvas, "stereo.mode", SBindingValue::Text(
			mode != 0 && sideBySide ? "sideBySide" :
			mode != 0 && output == EStereoOutput::STEREO_OUTPUT_LINE_BY_LINE ? "interlaced" : "off"));
		ui.SetText(canvas, "status", "");
	}
	else if (page == "GameSettings")
	{
		ui.SetBinding(canvas, "game.sensitivity", SBindingValue::Number(clamp_tpl(ReadCVarFloat("cl_sensitivity", 30.0f) / 100.0f, 0.0f, 1.0f)));
		ui.SetBinding(canvas, "game.invertMouse", SBindingValue::Toggle(ReadCVarInt("cl_invertMouse", 0) != 0));
		ui.SetBinding(canvas, "game.invertController", SBindingValue::Toggle(ReadCVarInt("cl_invertController", 0) != 0));
		ui.SetText(canvas, "status", "");
	}
	else if (page == "ControlOptions")
	{
		ui.SetBinding(canvas, "controls.sensitivity", SBindingValue::Number(clamp_tpl(ReadCVarFloat("cl_sensitivity", 30.0f) / 100.0f, 0.0f, 1.0f)));
		ui.SetBinding(canvas, "controls.invert", SBindingValue::Toggle(ReadCVarInt("cl_invertMouse", 0) != 0));
		RefreshKeyboardBindings();
	}
	else if (page == "Accessibility")
	{
		ui.SetGroupVisible(canvas, "hud", false);
		ui.SetGroupVisible(canvas, "settings", true);
		ui.SetInputGroup(canvas, "settings");
		const bool accessibility = BoundText(ui, canvas, "settings.tab") == "accessibility";
		ui.SetGroupVisible(canvas, "accessibility", accessibility);
		ui.SetGroupVisible(canvas, "controls", !accessibility);
		ui.SetBinding(canvas, "settings.sensitivity", SBindingValue::Number(clamp_tpl(ReadCVarFloat("cl_sensitivity", 30.0f) / 100.0f, 0.0f, 1.0f)));
		ui.SetBinding(canvas, "settings.invert", SBindingValue::Toggle(ReadCVarInt("cl_invertMouse", 0) != 0));
		const int subtitles = clamp_tpl(ReadCVarInt("hud_subtitles", 0), 0, 2);
		ui.SetBinding(canvas, "settings.subtitles", SBindingValue::Text(subtitles == 2 ? "cutscenes" : subtitles == 1 ? "all" : "off"));
		ui.SetBinding(canvas, "settings.textScale", SBindingValue::Number((ReadCVarFloat("ui_gameui_text_scale", 1.0f) - 1.0f) / 0.35f));
		ui.SetBinding(canvas, "settings.contrast", SBindingValue::Toggle(ReadCVarInt("ui_gameui_high_contrast", 0) != 0));
		ui.SetBinding(canvas, "settings.reduceMotion", SBindingValue::Toggle(ReadCVarInt("ui_gameui_reduce_motion", 0) != 0));
		IPlayerProfileManager* profiles = ProfileManager();
		IPlayerProfile* profile = profiles ? profiles->GetCurrentProfile(profiles->GetCurrentUser()) : nullptr;
		ui.SetBinding(canvas, "settings.note", SBindingValue::Text(ProfileValue(profile, "NativeUI.PlayerNote", string()).c_str()));
	}
	else if (page == "Profile")
	{
		IPlayerProfileManager* manager = ProfileManager();
		IPlayerProfile* profile = manager ? manager->GetCurrentProfile(manager->GetCurrentUser()) : nullptr;
		const ICVar* nickname = CVar("cl_nickname");
		const string initialName = nickname && *nickname->GetString() ? nickname->GetString() : m_system.GetUserName();
		const string name = ProfileValue(profile, "mp_username", initialName);
		const string avatar = ProfileValue(profile, "NativeUI.PlayerAvatar", string("cryengine"));
		ui.SetBinding(canvas, "profile.nickname", SBindingValue::Text(name.c_str()));
		ui.SetBinding(canvas, "profile.avatar", SBindingValue::Text(avatar == "crytek" ? "crytek" : "cryengine"));
	}
	else if (page == "WeaponCustomization")
	{
		std::map<uint64, string> weapons;
		IInventory* inventory = GetClientInventory();
		if (inventory)
		{
			for (int i = 0; i < inventory->GetCount(); ++i)
			{
				const EntityId id = inventory->GetItem(i);
				CWeapon* weapon = GetInventoryWeapon(*inventory, id);
				if (weapon && weapon->CanSelect())
					weapons.emplace(id, weapon->GetEntity()->GetClass()->GetName());
			}
		}
		RefreshList(page.c_str(), weapons);
		if (inventory && weapons.count(inventory->GetCurrentItem()))
			ui.SetSelectedListKey(canvas, "entries", inventory->GetCurrentItem());
		UpdateWeaponSelection(ui, canvas, true);
		if (weapons.empty())
			ui.SetText(canvas, "status", "No customizable weapons in your inventory.");
	}
	if (page == "MultiplayerHost" || page == "MultiplayerJoin")
	{
		const ICVar* nickname = CVar("cl_nickname");
		const char* configured = nickname ? nickname->GetString() : "";
		const char* playerName = *configured ? configured : m_system.GetUserName();
		ui.SetBinding(canvas, "lobby.playerName", SBindingValue::Text(playerName));
		if (page == "MultiplayerHost")
		{
			const ICVar* name = CVar("sv_servername");
			string serverName = name ? name->GetString() : "";
			if (serverName.empty())
			{
				serverName.Format("%s's Server", playerName);
				if (serverName.size() >= MAX_SESSION_NAME_LENGTH)
					serverName = "GameSDK Server";
			}
			ui.SetBinding(canvas, "lobby.serverName", SBindingValue::Text(serverName.c_str()));
		}
	}
}

void CGameUIService::ConfigureDisplay(const SDisplayMode& mode)
{
	SetCVar("r_Width", mode.width);
	SetCVar("r_Height", mode.height);
	SetCVar("r_WindowType", mode.windowType);
	if (mode.quality > 0)
		SetCVar("sys_spec", mode.quality);
}

void CGameUIService::FinishDisplayTrial(bool keep)
{
	if (m_trialEnds <= 0.0f)
		return;
	m_trialEnds = 0.0f;
	const bool saved = keep && StoreProfileFields({
		{ "NativeUI.DisplayWidth", TFlowInputData(m_pendingDisplay.width) },
		{ "NativeUI.DisplayHeight", TFlowInputData(m_pendingDisplay.height) },
		{ "NativeUI.WindowType", TFlowInputData(m_pendingDisplay.windowType) },
		{ "NativeUI.GraphicsQuality", TFlowInputData(m_pendingDisplay.quality) },
	});
	if (!saved)
		ConfigureDisplay(m_previousDisplay);
	SetPageVisible("DisplayConfirm", false);
	const auto graphics = m_pages.find("GraphicsOptions");
	if (graphics != m_pages.end() && graphics->second.visible && GetRuntime())
	{
		SetPageData(graphics->first, graphics->second.canvas);
		GetRuntime()->SetText(graphics->second.canvas, "status", saved ? "Display settings saved."
			: keep ? "Profile could not be saved. Display settings were restored." : "Previous display settings restored.");
	}
}

void CGameUIService::HandleAction(const string& page, CanvasId canvas, const string& action)
{
	ICryGameUI& ui = *GetRuntime();
	if (action == "back")
	{
		HandleBack();
		return;
	}
	if (action.compare(0, 5, "open:") == 0)
	{
		Navigate(action.c_str() + 5);
		return;
	}
	if (page == "GameSettings" && action == "apply")
	{
		const float sensitivity = std::max(1.0f, BoundNumber(ui, canvas, "game.sensitivity") * 100.0f);
		const bool invertMouse = BoundToggle(ui, canvas, "game.invertMouse");
		const bool invertController = BoundToggle(ui, canvas, "game.invertController");
		if (!StoreProfileFields({
			{ "NativeUI.MouseSensitivity", TFlowInputData(sensitivity) },
			{ "NativeUI.InvertMouse", TFlowInputData(invertMouse) },
			{ "NativeUI.InvertController", TFlowInputData(invertController) },
		}))
		{
			ui.SetText(canvas, "status", "Local profile could not be saved.");
			return;
		}
		Send("Settings.SetGame", {
			{ Field::Sensitivity, SBusinessValue::Number(sensitivity) },
			{ Field::InvertMouse, SBusinessValue::Boolean(invertMouse) },
			{ Field::InvertController, SBusinessValue::Boolean(invertController) },
		});
		HandleBack();
		return;
	}
	if (page == "GamepadLayout" && action == "apply")
	{
		HandleBack();
		return;
	}
	if (page == "Profile" && action == "apply")
	{
		string name = BoundText(ui, canvas, "profile.nickname");
		name.Trim();
		if (name.empty() || name.size() >= CRYLOBBY_USER_NAME_LENGTH)
		{
			ui.SetText(canvas, "status", "Enter a player name of up to 31 UTF-8 bytes.");
			return;
		}
		const string avatar = BoundText(ui, canvas, "profile.avatar") == "crytek" ? "crytek" : "cryengine";
		if (!StoreProfileFields({ { "mp_username", TFlowInputData(name) },
		                        { "NativeUI.PlayerAvatar", TFlowInputData(avatar) } }))
		{
			ui.SetText(canvas, "status", "The local profile could not be saved.");
			return;
		}
		if (ICVar* nickname = CVar("cl_nickname"))
			nickname->Set(name.c_str());
		Send("Multiplayer.SetPlayerName", { TextField(Field::Value, name.c_str()) });
		HandleBack();
		return;
	}
	if (page == "StereoOptions" && action == "apply")
	{
		const float strength = BoundNumber(ui, canvas, "stereo.strength", 0.5f) + MinStereoStrength;
		if (!CVar("r_StereoMode") || !CVar("r_StereoOutput") || !CVar("r_StereoDevice"))
		{
			ui.SetText(canvas, "status", "Stereo output is unavailable with this renderer.");
			return;
		}
		const string selection = BoundText(ui, canvas, "stereo.mode");
		const bool enabled = selection == "sideBySide" || selection == "interlaced";
		const auto output = !enabled ? EStereoOutput::STEREO_OUTPUT_STANDARD : selection == "sideBySide"
		    ? EStereoOutput::STEREO_OUTPUT_SIDE_BY_SIDE : EStereoOutput::STEREO_OUTPUT_LINE_BY_LINE;
		SetCVar("r_StereoFlipEyes", BoundText(ui, canvas, "stereo.flip") == "1" ? 1 : 0);
		SetCVar("r_StereoStrength", strength);
		SetCVar("r_StereoMode", static_cast<int>(EStereoMode::STEREO_MODE_NO_STEREO));
		SetCVar("r_StereoOutput", static_cast<int>(output));
		if (enabled)
		{
			SetCVar("r_StereoDevice", static_cast<int>(EStereoDevice::STEREO_DEVICE_FRAMECOMP));
			SetCVar("r_StereoMode", static_cast<int>(EStereoMode::STEREO_MODE_POST_STEREO));
		}
		HandleBack();
		return;
	}
	if (action == "reset" && (page == "GameSettings" || page == "GraphicsOptions" || page == "SoundOptions"))
	{
		SetPageData(page, canvas);
		return;
	}
	if (page == "Dialog")
	{
		if (action == "accept") FinishDialog(eDR_Yes);
		else if (action == "decline") FinishDialog(eDR_No);
		return;
	}
	if (page == "DisplayConfirm")
	{
		if (action == "keep" || action == "revert")
			FinishDisplayTrial(action == "keep");
		return;
	}
	if (page == "Lobby")
	{
		if (action == "chooseVariant")
		{
			CGameLobby* lobby = g_pGame->GetGameLobby();
			CPlaylistManager* playlists = g_pGame->GetPlaylistManager();
			const uint64 key = ui.GetSelectedListKey(canvas, "variants");
			if (lobby && lobby->IsServer() && lobby->GetState() == eLS_Lobby && playlists && m_lobbyVariants.count(key))
				playlists->ChooseVariant(static_cast<int>(key - 1));
		}
		if (action == "startMatch")
		{
			CGameLobby* lobby = g_pGame->GetGameLobby();
			const bool starting = lobby && lobby->GetState() == eLS_Lobby && lobby->RequestStartGame();
			ui.SetGroupVisible(canvas, "starting", starting);
			ui.SetGroupVisible(canvas, "startFailed", !starting);
		}
		return;
	}
	if (page == "Accessibility" && action == "settingsTab")
	{
		const bool accessibility = BoundText(ui, canvas, "settings.tab") == "accessibility";
		ui.SetGroupVisible(canvas, "accessibility", accessibility);
		ui.SetGroupVisible(canvas, "controls", !accessibility);
		return;
	}
	if (page == "ControlOptions" && action == "rebind")
	{
		const uint64 binding = ui.GetSelectedListKey(canvas, "entries");
		m_keyboardCapture = binding <= CRY_ARRAY_COUNT(KeyboardBindings) ? binding : 0;
		ui.SetText(canvas, "status", m_keyboardCapture ? "Press the new key. Esc cancels." : "Select a keyboard action first.");
		return;
	}
	if (page == "GraphicsOptions" && action == "apply")
	{
		m_previousDisplay = { ReadCVarInt("r_Width", 1280), ReadCVarInt("r_Height", 720), ReadCVarInt("r_WindowType", 0), ReadCVarInt("sys_spec", 3) };
		m_pendingDisplay = m_previousDisplay;
		const uint64 key = ui.GetSelectedListKey(canvas, "entries");
		if (key && DisplayModes().count(key))
		{
			m_pendingDisplay.width = static_cast<int>(key >> 32);
			m_pendingDisplay.height = static_cast<int>(key & 0xffffffffull);
		}
		const bool fullscreen = BoundToggle(ui, canvas, "graphics.fullscreen");
		if (fullscreen != (m_previousDisplay.windowType >= 2))
			m_pendingDisplay.windowType = fullscreen ? 2 : 0;
		const string quality = BoundText(ui, canvas, "graphics.quality");
		m_pendingDisplay.quality = quality.size() == 1 && quality[0] >= '1' && quality[0] <= '4'
			? quality[0] - '0' : 1 + static_cast<int>(std::lround(BoundNumber(ui, canvas, "graphics.quality") * 3));
		if (m_pendingDisplay.width != m_previousDisplay.width || m_pendingDisplay.height != m_previousDisplay.height
		    || m_pendingDisplay.windowType != m_previousDisplay.windowType || m_pendingDisplay.quality != m_previousDisplay.quality)
		{
			if (SetPageVisible("DisplayConfirm", true))
			{
				m_trialEnds = gEnv->pTimer->GetAsyncCurTime() + 15.0f;
				ConfigureDisplay(m_pendingDisplay);
			}
		}
		return;
	}
	if (page == "SoundOptions" && action == "apply")
	{
		Send("Settings.SetSound", {
			{ Field::MusicVolume, SBusinessValue::Number(BoundNumber(ui, canvas, "sound.music", 1.0f)) },
			{ Field::SfxVolume, SBusinessValue::Number(BoundNumber(ui, canvas, "sound.effects", 1.0f)) },
			{ Field::VideoVolume, SBusinessValue::Number(BoundNumber(ui, canvas, "sound.video", 1.0f)) },
		});
		ui.SetText(canvas, "status", "Audio settings applied.");
		return;
	}
	if ((page == "ControlOptions" || page == "Accessibility") && action == "apply")
	{
		const bool accessibility = page == "Accessibility";
		const float sensitivity = std::max(1.0f, BoundNumber(ui, canvas,
			accessibility ? "settings.sensitivity" : "controls.sensitivity") * 100.0f);
		const bool invert = BoundToggle(ui, canvas, accessibility ? "settings.invert" : "controls.invert");
		bool saved = false;
		if (accessibility)
		{
			const string mode = BoundText(ui, canvas, "settings.subtitles");
			const int subtitles = mode == "all" ? 1 : mode == "cutscenes" ? 2 : 0;
			const float textScale = 1.0f + BoundNumber(ui, canvas, "settings.textScale") * 0.35f;
			const bool contrast = BoundToggle(ui, canvas, "settings.contrast");
			const bool reduced = BoundToggle(ui, canvas, "settings.reduceMotion");
			saved = StoreProfileFields({
				{ "NativeUI.MouseSensitivity", TFlowInputData(sensitivity) },
				{ "NativeUI.InvertMouse", TFlowInputData(invert) },
				{ "NativeUI.Subtitles", TFlowInputData(subtitles) },
				{ "NativeUI.PlayerNote", TFlowInputData(BoundText(ui, canvas, "settings.note")) },
				{ "NativeUI.TextScale", TFlowInputData(textScale) },
				{ "NativeUI.HighContrast", TFlowInputData(contrast) },
				{ "NativeUI.ReduceMotion", TFlowInputData(reduced) },
			});
			if (saved)
			{
				SetCVar("hud_subtitles", subtitles);
				SetCVar("ui_gameui_text_scale", textScale);
				SetCVar("ui_gameui_high_contrast", contrast ? 1 : 0);
				SetCVar("ui_gameui_reduce_motion", reduced ? 1 : 0);
			}
			ui.SetBinding(canvas, "settings.status", SBindingValue::Text(saved ? "Settings saved." : "Local profile could not be saved."));
		}
		else
		{
			saved = StoreProfileFields({
				{ "NativeUI.MouseSensitivity", TFlowInputData(sensitivity) },
				{ "NativeUI.InvertMouse", TFlowInputData(invert) },
			});
			ui.SetText(canvas, "status", saved ? "Control settings saved." : "Local profile could not be saved.");
		}
		if (saved)
		{
			SetCVar("cl_sensitivity", sensitivity);
			SetCVar("cl_invertMouse", invert ? 1 : 0);
			CryLogAlways("[GameUI] Saved input and accessibility preferences");
		}
		return;
	}
	if (page == "Accessibility" && action == "defaults")
	{
		ui.SetBinding(canvas, "settings.sensitivity", SBindingValue::Number(0.3f));
		ui.SetBinding(canvas, "settings.invert", SBindingValue::Toggle(false));
		ui.SetBinding(canvas, "settings.subtitles", SBindingValue::Text("off"));
		ui.SetBinding(canvas, "settings.textScale", SBindingValue::Number(0.0f));
		ui.SetBinding(canvas, "settings.contrast", SBindingValue::Toggle(false));
		ui.SetBinding(canvas, "settings.reduceMotion", SBindingValue::Toggle(false));
		return;
	}
	if (page == "WeaponCustomization")
	{
		UpdateWeaponSelection(ui, canvas, action == "selectWeapon", action.c_str());
		return;
	}
	if (page == "MultiplayerHost" && action == "select")
	{
		RefreshHostGameTypes(ui, canvas);
		return;
	}
	if (action == "host" || action == "join")
	{
		CGameLobby* lobby = g_pGame->GetGameLobby();
		if (!lobby)
		{
			ui.SetText(canvas, "status", "LAN sessions are unavailable.");
			return;
		}
		if (lobby->GetState() != eLS_None || lobby->IsCurrentlyInSession())
			return;
	}
	if (action == "startCampaign" || action == "loadLevel" || action == "host")
	{
		uint64 key = ui.GetSelectedListKey(canvas, "entries");
		if (action == "startCampaign")
			for (size_t i = 0; i < m_levels.size(); ++i)
				if (cry_stricmp(m_levels[i].commandName.c_str(), "singleplayer/woodland") == 0)
				{
					key = i + 1;
					break;
				}
		if (!key || key > m_levels.size())
		{
			ui.SetText(canvas, "status", "Select an installed level first.");
			return;
		}
		const SLevelEntry& level = m_levels[key - 1];
		if (action == "host")
		{
			SBindingValue serverName;
			const bool hasServerName = ui.GetBinding(canvas, "lobby.serverName", serverName)
			    && serverName.type == Cry::GameUI::EBindingType::Text;
			if (hasServerName && serverName.text.Trim().size() >= MAX_SESSION_NAME_LENGTH)
			{
				ui.SetText(canvas, "status", "Enter a LAN server name of up to 31 UTF-8 bytes.");
				return;
			}
			if (!ApplyLobbyNickname(ui, canvas))
				return;
			if (hasServerName)
				if (ICVar* name = CVar("sv_servername"))
					name->Set(serverName.text.c_str());
			const uint64 ruleKey = ui.GetSelectedListKey(canvas, "rules");
			const auto& rules = level.multiplayerRules;
			const std::string& selectedRule = ruleKey > 0 && ruleKey <= rules.size() ? rules[ruleKey - 1] : level.gameRules;
			Send("Lobby.HostGame", { { Field::Lan, SBusinessValue::Boolean(true) },
				TextField(Field::MapPath, level.commandName.c_str()), TextField(Field::GameRules, selectedRule.c_str()) });
		}
		else
		{
			const char* gameRules = level.gameRules.c_str();
			if ((page == "SinglePlayer" || page == "LevelSelect") && !gEnv->bMultiplayer)
			{
#if CRY_PLATFORM_WEB
				// The browser can explore these maps in the local game context.
				if (level.server)
					gameRules = "SinglePlayer";
#endif
				const string difficulty = BoundText(ui, canvas, "single.difficulty");
				if (difficulty.size() == 1 && difficulty[0] >= '1' && difficulty[0] <= '5')
					g_pGame->SetDifficultyLevel(static_cast<EDifficulty>(difficulty[0] - '0'));
			}
			Send("Game.LoadLevel", { TextField(Field::LevelName, level.commandName.c_str()),
				{ Field::Server, SBusinessValue::Boolean(false) }, TextField(Field::GameRules, gameRules) });
		}
		return;
	}
	if (page == "MultiplayerJoin" && action == "search")
	{
		m_serverSelection = ui.GetSelectedListKey(canvas, "entries");
		m_servers.clear();
		RefreshServers();
		ui.SetText(canvas, "status", "Searching the local network…");
		Send("Lobby.SearchGames", { { Field::Lan, SBusinessValue::Boolean(true) } });
		return;
	}
	if (page == "MultiplayerJoin" && action == "filterServers")
	{
		m_serverSelection = ui.GetSelectedListKey(canvas, "entries");
		RefreshServers();
		return;
	}
	if (page == "MultiplayerJoin" && (action == "select" || action == "joinRow" || action == "favoriteServer"))
	{
		SListAction row;
		if (!ui.PopListAction(canvas, row))
			return;
		const auto server = m_servers.find(row.key);
		if (server == m_servers.end())
			return;
		m_serverSelection = row.key;
		if (row.action == "joinRow" && ApplyLobbyNickname(ui, canvas))
			Send("Lobby.JoinGame", { { Field::ServerId, SBusinessValue::UnsignedInteger(server->second.index) } });
		else if (row.action == "favoriteServer")
			m_favoriteServers[row.key] = row.value.toggle;
		return;
	}
	if (page == "MultiplayerJoin" && action == "join")
	{
		const auto server = m_servers.find(ui.GetSelectedListKey(canvas, "entries"));
		if (server != m_servers.end())
		{
			if (ApplyLobbyNickname(ui, canvas))
				Send("Lobby.JoinGame", { { Field::ServerId, SBusinessValue::UnsignedInteger(server->second.index) } });
		}
		else
			ui.SetText(canvas, "status", "Select a discovered server first.");
		return;
	}
	if (page == "Leaderboard" && action == "refresh")
	{
		m_leaderboard.clear();
		RefreshStatistics(page.c_str(), m_leaderboard);
		ui.SetText(canvas, "status", "Requesting scores…");
		Send("Lobby.ReadLeaderboard", { { Field::LeaderboardId, SBusinessValue::SignedInteger(0) },
			{ Field::Mode, SBusinessValue::SignedInteger(0) }, { Field::EntryCount, SBusinessValue::SignedInteger(20) } });
		return;
	}
	if (page == "UserStats" && action == "refresh")
	{
		m_statistics.clear();
		RefreshStatistics(page.c_str(), m_statistics);
		ui.SetText(canvas, "status", "Requesting statistics…");
		Send("Lobby.GetUserStats");
		return;
	}
	if (action == "resume") ResumeGame();
	else if (action == "restart")
	{
		Send("Game.ReloadLevel");
		Send("Game.ClosePauseMenu");
	}
	else if (page == "InGameMenu" && (action == "returnToMenu" || (action == "save" && !gEnv->bMultiplayer)))
	{
		const bool save = action == "save";
		m_dialogs.push_back({ 0, eDT_Confirm, "", MenuLabel(save ? "@ui_SaveGameQ" : "@ui_ExitToMainQ",
			save ? "Save the game?" : "Return to the main menu?"), MenuLabel("@ui_Yes", "Yes"),
			MenuLabel("@ui_No", "No"), save ? "Game.Save" : "Game.ReturnToMenu" });
		RenderDialog();
	}
	else if (action == "returnToMenu") Send("Game.ReturnToMenu");
	else if (action == "exit") Send("Game.Exit");
	else if (action == "load" && !gEnv->bMultiplayer)
		Send("Game.Load", { { Field::Resume, SBusinessValue::Boolean(true) } });
}

bool CGameUIService::Send(const char* command, std::initializer_list<SBusinessEventField> fields)
{
	std::vector<SBusinessEventField> arguments;
	arguments.reserve(fields.size() + 1);
	arguments.push_back(TextField(Field::Name, command));
	arguments.insert(arguments.end(), fields.begin(), fields.end());
	return Publish(Event::ExecuteCommand, Schema::Command, arguments.data(), static_cast<uint32>(arguments.size()));
}

bool CGameUIService::HandleScreenEvent(const SBusinessEvent& event)
{
	const string name = ReadText(event, Field::Name);
	const bool open = event.type == Event::OpenScreen;
	if (name == "Dialog")
	{
		const auto id = static_cast<uint32>(ReadInteger(event, Field::DialogId));
		if (open)
		{
			m_dialogs.push_back({ id, static_cast<int>(ReadInteger(event, Field::DialogType)), ReadText(event, Field::Title),
				ReadText(event, Field::Message), ReadText(event, Field::PrimaryAction), ReadText(event, Field::SecondaryAction) });
		}
		else
		{
			const auto dialog = std::find_if(m_dialogs.begin(), m_dialogs.end(),
				[id](const SDialog& value) { return !value.confirmedCommand && value.id == id; });
			if (dialog != m_dialogs.end())
				m_dialogs.erase(dialog);
		}
		RenderDialog();
		return true;
	}
	if (name == "FrontEnd" || name == "InGameMenu" || name == "Lobby")
	{
		if (open)
			return OpenRoot(name);
		if (!m_navigation.empty() && m_navigation.front() == name)
		{
			FinishDisplayTrial(false);
			CloseMenu();
		}
		return true;
	}
	if (name == "Bootstrap" && open)
	{
		FinishDisplayTrial(false);
		CloseMenu();
	}
	return SetPageVisible(name, open);
}

void CGameUIService::RenderDialog()
{
	if (m_dialogs.empty())
	{
		SetPageVisible("Dialog", false);
		return;
	}
	if (!SetPageVisible("Dialog", true))
		return;
	const SDialog& dialog = m_dialogs.front();
	const CanvasId canvas = m_pages.at("Dialog").canvas;
	ICryGameUI& ui = *GetRuntime();
	ui.SetText(canvas, "dialogTitle", dialog.title.c_str());
	ui.SetText(canvas, "dialogMessage", dialog.message.c_str());
	ui.SetText(canvas, "accept", dialog.type == eDT_Input || dialog.primary.empty() ? "OK" : dialog.primary.c_str());
	ui.SetText(canvas, "decline", dialog.secondary.empty() ? "Cancel" : dialog.secondary.c_str());
	ui.SetGroupVisible(canvas, "accept", dialog.type != eDT_DialogWait);
	ui.SetGroupVisible(canvas, "decline", dialog.type == eDT_AcceptDecline || dialog.type == eDT_Confirm
		|| dialog.type == eDT_Input);
	ui.SetGroupVisible(canvas, "answer", dialog.type == eDT_Input);
	ui.SetText(canvas, "answer", dialog.type == eDT_Input ? dialog.primary.c_str() : "");
}

void CGameUIService::FinishDialog(int response)
{
	if (m_dialogs.empty())
		return;
	const SDialog dialog = m_dialogs.front();
	if (dialog.confirmedCommand)
	{
		m_dialogs.pop_front();
		RenderDialog();
		if (response == eDR_Yes)
			Send(dialog.confirmedCommand, { { Field::Resume, SBusinessValue::Boolean(true) } });
		return;
	}
	string value;
	const auto page = m_pages.find("Dialog");
	if (dialog.type == eDT_Input && page != m_pages.end())
		if (ICryGameUI* ui = GetRuntime())
			value = BoundText(*ui, page->second.canvas, "dialog.answer");
	Send("Dialogs.Result", { { Field::DialogId, SBusinessValue::UnsignedInteger(dialog.id) },
		{ Field::Result, SBusinessValue::SignedInteger(response) }, TextField(Field::Message, value.c_str()) });
}

void CGameUIService::HandleStateEvent(const SBusinessEvent& event)
{
	ICryGameUI* ui = GetRuntime();
	if (!ui)
		return;
	const string name = ReadText(event, Field::Name);
	const auto setStatus = [&](const char* page, const char* status)
	{
		const auto found = m_pages.find(page);
		if (found != m_pages.end())
			ui->SetText(found->second.canvas, "status", status);
	};
	if (name == "Settings.SoundChanged")
	{
		const auto page = m_pages.find("SoundOptions");
		if (page != m_pages.end())
		{
			ui->SetBinding(page->second.canvas, "sound.music", SBindingValue::Number(ReadNumber(event, Field::MusicVolume, 1.0f)));
			ui->SetBinding(page->second.canvas, "sound.effects", SBindingValue::Number(ReadNumber(event, Field::SfxVolume, 1.0f)));
			ui->SetBinding(page->second.canvas, "sound.video", SBindingValue::Number(ReadNumber(event, Field::VideoVolume, 1.0f)));
		}
	}
	else if (name == "Lobby.ServerFound")
	{
		const int64 index = ReadInteger(event, Field::ServerId, -1);
		if (index >= 0)
		{
			string identity = ReadText(event, Field::SessionId);
			if (identity.empty())
				identity.Format("result %lld", static_cast<long long>(index));
			const uint64 key = m_serverKeys.emplace(identity, m_serverKeys.size() + 1).first->second;
			m_servers[key] = { ReadText(event, Field::Value), ReadText(event, Field::LevelName),
				static_cast<uint64>(index), ReadInteger(event, Field::PlayerCount), ReadInteger(event, Field::PlayerCapacity),
				ReadInteger(event, Field::Ping) };
			RefreshServers();
		}
	}
	else if (name == "Lobby.SearchCompleted")
		setStatus("MultiplayerJoin", ReadInteger(event, Field::Result) != eCLE_Success ? "LAN search is unavailable."
			: m_servers.empty() ? "No LAN servers found." : "Select a server and choose Join.");
	else if (name == "Lobby.LeaderboardEntry")
	{
		m_leaderboard.push_back({ ReadText(event, Field::PlayerName),
			string().Format("%lld", static_cast<long long>(ReadInteger(event, Field::Amount))) });
		RefreshStatistics("Leaderboard", m_leaderboard);
		setStatus("Leaderboard", "");
	}
	else if (name == "Lobby.UserStatRead")
	{
		const SBusinessValue* value = event.Find(Field::StatValue);
		if (!value)
			return;
		string text;
		switch (value->type)
		{
		case EBusinessValueType::Number:
			text.Format("%.6g", value->numberValue);
			break;
		case EBusinessValueType::SignedInteger:
			text.Format("%lld", static_cast<long long>(value->signedIntegerValue));
			break;
		case EBusinessValueType::UnsignedInteger:
			text.Format("%llu", static_cast<unsigned long long>(value->unsignedIntegerValue));
			break;
		default:
			return;
		}
		m_statistics.push_back({ ReadText(event, Field::StatName), text });
		RefreshStatistics("UserStats", m_statistics);
		setStatus("UserStats", "");
	}
	else if (name == "Lobby.LeaderboardCompleted")
		setStatus("Leaderboard", ReadInteger(event, Field::Result) != eCLE_Success ? "The online leaderboard is unavailable."
			: m_leaderboard.empty() ? "No leaderboard entries." : "");
	else if (name == "Lobby.UserStatsCompleted")
		setStatus("UserStats", ReadInteger(event, Field::Result) != eCLE_Success ? "Online statistics are unavailable."
			: m_statistics.empty() ? "No statistics available for this profile." : "");
	else if (name == "Multiplayer.ChatMessageReceived" && IsPageVisible("Hud"))
	{
		const string player = ReadText(event, Field::Context);
		const string message = ReadText(event, Field::Value);
		if (!message.empty())
		{
			if (m_chatLines.size() == 3)
				m_chatLines.pop_front();
			m_chatLines.push_back({ player.empty() ? message : player + ": " + message,
				gEnv->pTimer->GetAsyncCurTime() + 12.0f });
		}
	}
	else if (name == "Game.SaveCompleted")
		setStatus("InGameMenu", ReadInteger(event, Field::Result) ? "Game saved." : "The game could not be saved.");
	else if (name == "Game.LoadCompleted")
	{
		const char* message = ReadInteger(event, Field::Result) ? "" : "No saved game could be loaded.";
		setStatus("InGameMenu", message);
		setStatus("SinglePlayer", message);
	}
}

bool CGameUIService::Publish(EBusinessEventType type, EBusinessEventSchema schema,
	const SBusinessEventField* fields, uint32 fieldCount)
{
	if (m_stopping || type == EBusinessEventType::Invalid || schema == EBusinessEventSchema::Invalid || (!fields && fieldCount))
		return false;
	const SBusinessEvent event{ type, schema, fields, fieldCount };
	bool handled = false;
	if (schema == Schema::Screen && (type == Event::OpenScreen || type == Event::CloseScreen))
		handled = HandleScreenEvent(event);
	else if (schema == Schema::State)
		HandleStateEvent(event);
	else if (type == Event::InputChanged && schema == Schema::Command)
	{
		const string name = ReadText(event, Field::Name);
		if (name == "Hud.ShowScoreboard")
			SetHudScoreboardVisible(true);
		else if (name == "Hud.HideScoreboard")
			SetHudScoreboardVisible(false);
		else if (name == "Hud.OpenChat" && !IsPageVisible("HudChat"))
			m_chatOpenRequested = true;
	}

	std::vector<uint64> recipients;
	for (const SSubscription& subscription : m_subscriptions)
		if (subscription.type == type && subscription.schema == schema)
			recipients.push_back(subscription.handle.value);
	for (uint64 id : recipients)
	{
		const auto current = std::find_if(m_subscriptions.begin(), m_subscriptions.end(),
			[id](const SSubscription& subscription) { return subscription.handle.value == id; });
		if (current == m_subscriptions.end())
			continue;
		const SSubscription subscription = *current;
		if (subscription.once)
			m_subscriptions.erase(current);
		subscription.callback(event, subscription.userData);
		handled = true;
	}
	return handled;
}

SBusinessEventSubscription CGameUIService::Subscribe(EBusinessEventType type, EBusinessEventSchema schema,
	BusinessEventCallback callback, void* userData, int32 priority, bool once)
{
	if (m_stopping || !callback || type == EBusinessEventType::Invalid || schema == EBusinessEventSchema::Invalid)
		return {};
	const SBusinessEventSubscription handle{ m_nextSubscription++ };
	const auto insertion = std::find_if(m_subscriptions.begin(), m_subscriptions.end(),
		[priority](const SSubscription& entry) { return entry.priority < priority; });
	m_subscriptions.insert(insertion, { handle, type, schema, callback, userData, priority, once });
	return handle;
}

bool CGameUIService::Unsubscribe(SBusinessEventSubscription handle)
{
	const auto entry = std::find_if(m_subscriptions.begin(), m_subscriptions.end(),
		[handle](const SSubscription& subscription) { return subscription.handle.value == handle.value; });
	if (entry == m_subscriptions.end())
		return false;
	m_subscriptions.erase(entry);
	return true;
}

void CGameUIService::LoadProfilePreferences()
{
	IPlayerProfileManager* profiles = ProfileManager();
	if (!profiles || profiles->IsLoadingProfile())
		return;
	const string user = profiles->GetCurrentUser();
	IPlayerProfile* profile = profiles->GetCurrentProfile(user);
	if (!profile || (m_profileUser == user && m_profileName == profile->GetName()))
		return;
	m_profileUser = user;
	m_profileName = profile->GetName();
	const string nickname = ProfileValue(profile, "mp_username", string());
	if (!nickname.empty() && nickname.size() < CRYLOBBY_USER_NAME_LENGTH)
		if (ICVar* configured = CVar("cl_nickname"))
			configured->Set(nickname.c_str());
	SetCVar("cl_sensitivity", ProfileValue(profile, "NativeUI.MouseSensitivity", ReadCVarFloat("cl_sensitivity", 30.0f)));
	SetCVar("cl_invertMouse", ProfileValue(profile, "NativeUI.InvertMouse", ReadCVarInt("cl_invertMouse", 0) != 0) ? 1 : 0);
	SetCVar("cl_invertController", ProfileValue(profile, "NativeUI.InvertController", ReadCVarInt("cl_invertController", 0) != 0) ? 1 : 0);
	SetCVar("hud_subtitles", ProfileValue(profile, "NativeUI.Subtitles", ReadCVarInt("hud_subtitles", 0)));
	SetCVar("ui_gameui_text_scale", ProfileValue(profile, "NativeUI.TextScale", 1.0f));
	SetCVar("ui_gameui_high_contrast", ProfileValue(profile, "NativeUI.HighContrast", false) ? 1 : 0);
	SetCVar("ui_gameui_reduce_motion", ProfileValue(profile, "NativeUI.ReduceMotion", false) ? 1 : 0);
	const SDisplayMode mode{ ProfileValue(profile, "NativeUI.DisplayWidth", 0), ProfileValue(profile, "NativeUI.DisplayHeight", 0),
		ProfileValue(profile, "NativeUI.WindowType", 0), ProfileValue(profile, "NativeUI.GraphicsQuality", 3) };
	if (mode.width >= 640 && mode.width <= 16384 && mode.height >= 480 && mode.height <= 16384
	    && mode.windowType >= 0 && mode.windowType <= 3 && mode.quality >= 1 && mode.quality <= 4)
		ConfigureDisplay(mode);
}

void CGameUIService::Update()
{
	ICryGameUI* ui = GetRuntime();
	if (!ui || !m_presentationEnabled || m_stopping)
		return;
	LoadProfilePreferences();
	if (m_trialEnds > 0.0f)
	{
		const float seconds = m_trialEnds - gEnv->pTimer->GetAsyncCurTime();
		if (seconds <= 0.0f)
			FinishDisplayTrial(false);
		else
			ui->SetTextParameter(m_pages.at("DisplayConfirm").canvas, "countdown", "seconds",
				string().Format("%d", static_cast<int>(std::ceil(seconds))));
	}
	const auto hud = m_pages.find("Hud");
	if (hud != m_pages.end() && hud->second.visible)
	{
		UpdateCrosshair(*ui, hud->second.canvas, gEnv->pTimer->GetFrameTime());
		UpdateHudMultiplayer(*ui, hud->second.canvas);
	}
	UpdateLobby(*ui);

	const string page = !m_dialogs.empty() ? string("Dialog") : m_trialEnds > 0.0f ? string("DisplayConfirm")
		: m_navigation.empty() ? string() : m_navigation.back();
	const auto found = m_pages.find(page);
	if (found != m_pages.end() && found->second.visible)
	{
		const CanvasId canvas = found->second.canvas;
		for (string action = ui->PopAction(canvas); !action.empty() && found->second.visible; action = ui->PopAction(canvas))
			HandleAction(page, canvas, action);
		if (found->second.visible && page == "WeaponCustomization")
			UpdateWeaponSelection(*ui, canvas, false);
	}
}

void CGameUIService::UpdateLobby(ICryGameUI& ui)
{
	if (m_navigation.empty() || g_pGame->IsGameActive())
		return;
	const float now = gEnv->pTimer->GetAsyncCurTime();
	if (now < m_nextLobbyUpdate)
		return;
	m_nextLobbyUpdate = now + 0.25f;

	CGameLobby* lobby = g_pGame->GetGameLobby();
	const bool showingLobby = m_navigation.front() == "Lobby";
	if (!lobby || !lobby->IsCurrentlyInSession())
	{
		if (showingLobby && OpenRoot("FrontEnd"))
			Navigate("Multiplayer");
		return;
	}
	if (lobby->GetState() != eLS_Lobby || lobby->IsOnlineGame()
	    || (!showingLobby && m_navigation.front() != "FrontEnd"))
		return;

	if (!showingLobby)
	{
		if (!OpenRoot("Lobby"))
			return;
		m_lobbyPlayers.clear();
		m_lobbyVariants.clear();
		ui.SetGroupVisible(m_pages.at("Lobby").canvas, "starting", false);
		ui.SetGroupVisible(m_pages.at("Lobby").canvas, "startFailed", false);
	}

	const CanvasId canvas = m_pages.at("Lobby").canvas;
	ui.SetTextParameter(canvas, "map", "level", lobby->GetCurrentLevelName());
	ui.SetTextParameter(canvas, "map", "rules", lobby->GetCurrentGameModeName());
	const bool isHost = lobby->IsServer();
	ui.SetGroupVisible(canvas, "host", isHost);
	ui.SetGroupVisible(canvas, "guest", !isHost);
	bool canChooseVariant = false;
	if (CPlaylistManager* playlists = g_pGame->GetPlaylistManager())
	{
		CPlaylistManager::TVariantsPtrVec available;
		playlists->GetVariantsForGameMode(lobby->GetCurrentGameModeName(), available);
		std::map<uint64, string> variants;
		for (const SGameVariant* variant : available)
			if (variant->m_id != playlists->GetCustomVariant())
				variants.emplace(static_cast<uint64>(variant->m_id) + 1,
					MenuLabel(variant->m_localName.c_str(), variant->m_name.c_str()));
		if (!showingLobby || variants != m_lobbyVariants)
		{
			m_lobbyVariants = std::move(variants);
			std::vector<SListItem> items;
			items.reserve(m_lobbyVariants.size());
			for (const auto& entry : m_lobbyVariants)
				items.push_back({ entry.first, entry.second.c_str() });
			ui.SetListItems(canvas, "variants", items.data(), items.size());
		}
		const int active = playlists->GetActiveVariantIndex();
		const SGameVariant* variant = playlists->GetVariant(active);
		const string label = variant ? MenuLabel(variant->m_localName.c_str(), variant->m_name.c_str()) : string("Standard");
		ui.SetText(canvas, "variant", label.c_str());
		canChooseVariant = isHost && m_lobbyVariants.size() > 1;
		if (canChooseVariant && active >= 0 && m_lobbyVariants.count(static_cast<uint64>(active) + 1))
			ui.SetSelectedListKey(canvas, "variants", static_cast<uint64>(active) + 1);
	}
	ui.SetGroupVisible(canvas, "variantPicker", canChooseVariant);
	ui.SetGroupVisible(canvas, "variantLabel", isHost && !canChooseVariant);

	std::map<uint64, string> players;
	for (const auto& player : lobby->GetSessionNames().m_sessionNames)
		players.emplace(static_cast<uint64>(player.m_conId.m_uid) + 1, player.m_name);
	if (!showingLobby || players != m_lobbyPlayers)
	{
		m_lobbyPlayers = std::move(players);
		RefreshList("Lobby", m_lobbyPlayers);
	}
}

bool CGameUIService::IsPageVisible(const char* page) const
{
	const auto found = m_pages.find(page);
	return found != m_pages.end() && found->second.visible;
}

void CGameUIService::SetHudChatVisible(bool visible)
{
	m_chatOpenRequested = false;
	if (visible == IsPageVisible("HudChat"))
		return;
	if (visible && (!gEnv->bMultiplayer || !IsPageVisible("Hud") || !m_navigation.empty()
	                || !m_dialogs.empty() || ReadCVarInt("hud_hide", 0) != 0))
		return;
	if (!SetPageVisible("HudChat", visible))
		return;
	IActionMapManager* maps = gEnv->pGameFramework ? gEnv->pGameFramework->GetIActionMapManager() : nullptr;
	IActionFilter* filter = maps ? maps->GetActionFilter("only_ui") : nullptr;
	if (visible)
	{
		SetHudScoreboardVisible(false);
		if (ICryGameUI* ui = GetRuntime())
			ui->SetBinding(m_pages.at("HudChat").canvas, "chat.message", SBindingValue::Text(""));
		m_ownsChatActionFilter = filter && !filter->Enabled();
		if (m_ownsChatActionFilter)
			filter->Enable(true);
	}
	else
	{
		if (m_ownsChatActionFilter && filter)
			filter->Enable(false);
		m_ownsChatActionFilter = false;
	}
}

void CGameUIService::SetHudScoreboardVisible(bool visible)
{
	if (visible == m_scoreboardVisible)
		return;
	if (visible && (!gEnv->bMultiplayer || !IsPageVisible("Hud") || IsPageVisible("HudChat")
	                || !m_navigation.empty() || !m_dialogs.empty() || ReadCVarInt("hud_hide", 0) != 0))
		return;
	m_scoreboardVisible = visible;
	m_nextScoreboardRefresh = 0.0f;
	const auto hud = m_pages.find("Hud");
	if (ICryGameUI* ui = GetRuntime())
		if (hud != m_pages.end())
			ui->SetGroupVisible(hud->second.canvas, "scoreboard", visible);
}

void CGameUIService::UpdateHudMultiplayer(ICryGameUI& ui, CanvasId canvas)
{
	if (m_chatOpenRequested)
		SetHudChatVisible(true);
	if (IsPageVisible("HudChat"))
	{
		const CanvasId chat = m_pages.at("HudChat").canvas;
		if (ui.ConsumeAction(chat, "send"))
		{
			string message = BoundText(ui, chat, "chat.message");
			message.Trim();
			if (message.size() >= MAX_CHATMESSAGE_LENGTH)
			{
				size_t end = MAX_CHATMESSAGE_LENGTH - 1;
				while ((static_cast<uint8>(message[end]) & 0xc0u) == 0x80u)
					--end;
				message.resize(end);
			}
			if (!message.empty())
				Send("Multiplayer.SendChatMessage", { TextField(Field::Value, message.c_str()) });
			SetHudChatVisible(false);
		}
		else if (ui.ConsumeAction(chat, "back"))
		{
			SetHudChatVisible(false);
		}
	}

	const float now = gEnv->pTimer->GetAsyncCurTime();
	if (m_scoreboardVisible && now >= m_nextScoreboardRefresh)
	{
		m_nextScoreboardRefresh = now + 0.25f;
		UpdateHudScoreboard(ui, canvas);
	}

	if (m_chatLines.empty())
		return;
	while (!m_chatLines.empty() && m_chatLines.front().expires <= now)
		m_chatLines.pop_front();
	string text;
	for (const SChatLine& line : m_chatLines)
	{
		if (!text.empty())
			text += '\n';
		text += line.text;
	}
	ui.SetText(canvas, "chatHistory", text.c_str());
}

void CGameUIService::UpdateHudScoreboard(ICryGameUI& ui, CanvasId canvas)
{
	CGameRules* rules = g_pGame->GetGameRules();
	IGameRulesPlayerStatsModule* stats = rules ? rules->GetPlayerStatsModule() : nullptr;
	const int count = stats ? std::min(stats->GetNumPlayerStats(), HudScoreboardRows) : 0;
	for (int row = 0; row < HudScoreboardRows; ++row)
	{
		const string group = string().Format("scoreRow%d", row);
		const SGameRulesPlayerStat* player = row < count ? stats->GetNthPlayerStats(row) : nullptr;
		const IEntity* entity = player ? gEnv->pEntitySystem->GetEntity(player->playerId) : nullptr;
		ui.SetGroupVisible(canvas, group, entity != nullptr);
		if (!entity)
			continue;
		const char* team = rules->GetTeamName(rules->GetTeam(player->playerId));
		const string fields[] = { entity->GetName(), string().Format("%u", player->kills),
			string().Format("%u", player->deaths), string().Format("%.2f", static_cast<float>(player->kills) / std::max(1, static_cast<int>(player->deaths))),
			string().Format("%u", player->ping), team ? team : "" };
		for (int col = 0; col < CRY_ARRAY_COUNT(fields); ++col)
			ui.SetText(canvas, string().Format("score%d_%d", row, col), fields[col].c_str());
	}
}

void CGameUIService::UpdateCrosshair(ICryGameUI& ui, CanvasId canvas, float frameTime)
{
	SCrosshairState& state = *m_crosshair;
	IWeapon* const weapon = GetClientWeapon();
	state.SelectWeapon(weapon);
	const bool zoomed = weapon && weapon->IsZoomed();
	state.SetZoomed(zoomed);

	const float dt = std::max(0.0f, frameTime);
	if (state.fadeDelay > 0.0f || state.fadeDuration > 0.0f)
	{
		state.fadeElapsed += dt;
		if (state.fadeElapsed >= state.fadeDelay)
		{
			const float fadeTime = state.fadeElapsed - state.fadeDelay;
			const float amount = state.fadeDuration > 0.0001f
				? ClampUnit(fadeTime / state.fadeDuration) : 1.0f;
			state.alpha = state.fadeStartAlpha + (state.fadeTargetAlpha - state.fadeStartAlpha) * amount;
			if (amount >= 1.0f)
				state.fadeDelay = state.fadeDuration = state.fadeElapsed = 0.0f;
		}
	}

	const char* group = nullptr;
	bool configured = false;
	if (weapon)
	{
		const char* weaponClass = GetClientWeaponClassName();
		if (state.forcedCrosshairType < 0)
			group = GetStockReticleGroup(weaponClass);
		if (!group && (state.forcedCrosshairType >= 0 || !StockWeaponHasNoReticle(weaponClass)))
		{
			const int type = state.forcedCrosshairType >= 0 ? state.forcedCrosshairType : GetConfiguredCrosshairType(weapon);
			group = GetConfiguredReticleGroup(type);
			configured = group != nullptr;
		}
	}
	if (state.group != group)
	{
		ui.SetGroupVisible(canvas, state.group, false);
		ui.SetGroupVisible(canvas, ReticleHit, false);
		state.group = group;
	}
	if (group)
		ui.SetGroupVisible(canvas, group, true);

	const bool visible = group && state.visible && !state.forceOff && ReadCVarInt("hud_hide", 0) == 0;
	Cry::GameUI::SElementPresentation presentation;
	presentation.opacity = visible ? (configured ? ClampUnit(state.alpha) : 1.0f) : 0.0f;
	ui.SetElementPresentation(canvas, "reticles", presentation);
	ui.SetBinding(canvas, ReticleAim, SBindingValue::Number(zoomed ? 1.0f : 0.0f));
	ui.SetBinding(canvas, ReticleShots, SBindingValue::Number(static_cast<float>(state.shots) / ShotsForFullSpread));
	if (configured)
	{
		ui.SetBinding(canvas, ReticleSpread, SBindingValue::Number(GetCrosshairSpread(weapon)));
		if (visible && state.hitPending)
		{
			ui.SetGroupVisible(canvas, ReticleHit, true);
			ui.PlayNamedAnimation(canvas, ReticleHit);
		}
	}
	state.hitPending = false;

	if (visible && group == BinocularReticle && zoomed)
	{
		state.rangeUpdateDelay -= dt;
		if (state.rangeUpdateDelay <= 0.0f)
		{
			UpdateRangefinder(ui, canvas);
			state.rangeUpdateDelay = 0.2f;
		}
	}
}

void CGameUIService::RegisterHudEvents()
{
	if (m_hudEventsRegistered)
		return;
	CHUDEventDispatcher::AddHUDEventListener(this, eHUDEvent_OnClientWeaponFired);
	CHUDEventDispatcher::AddHUDEventListener(this, eHUDEvent_OnStopFire);
	CHUDEventDispatcher::AddHUDEventListener(this, eHUDEvent_OnItemSelected);
	CHUDEventDispatcher::AddHUDEventListener(this, eHUDEvent_OnFireModeChanged);
	CHUDEventDispatcher::AddHUDEventListener(this, eHUDEvent_OnWeaponFireModeChanged);
	CHUDEventDispatcher::AddHUDEventListener(this, eHUDEvent_OnHitTarget);
	CHUDEventDispatcher::AddHUDEventListener(this, eHUDEvent_FadeCrosshair);
	CHUDEventDispatcher::AddHUDEventListener(this, eHUDEvent_OnCrosshairVisibilityChanged);
	CHUDEventDispatcher::AddHUDEventListener(this, eHUDEvent_OnCrosshairModeChanged);
	CHUDEventDispatcher::AddHUDEventListener(this, eHUDEvent_ForceCrosshairType);
	m_hudEventsRegistered = true;
}

void CGameUIService::UnregisterHudEvents()
{
	if (!m_hudEventsRegistered)
		return;
	CHUDEventDispatcher::RemoveHUDEventListener(this);
	m_hudEventsRegistered = false;
}

void CGameUIService::OnHUDEvent(const SHUDEvent& event)
{
	if (!m_crosshair)
		return;
	SCrosshairState& state = *m_crosshair;
	switch (event.eventType)
	{
	case eHUDEvent_OnClientWeaponFired:
		if (IWeapon* const weapon = GetClientWeapon(); weapon && event.eventPtrData == weapon)
		{
			state.SelectWeapon(weapon);
			state.SetZoomed(weapon->IsZoomed());
			state.shots = std::min(state.shots + 1, ShotsForFullSpread);
		}
		break;
	case eHUDEvent_OnStopFire:
		if (event.eventPtrData == state.pWeapon)
			state.shots = 0;
		break;
	case eHUDEvent_OnHitTarget:
		state.hitPending = true;
		break;
	case eHUDEvent_OnItemSelected:
		state.SelectWeapon(GetClientWeapon());
		state.shots = 0;
		break;
	case eHUDEvent_OnWeaponFireModeChanged:
	case eHUDEvent_OnFireModeChanged:
		state.shots = 0;
		state.forcedCrosshairType = -1;
		break;
	case eHUDEvent_ForceCrosshairType:
		if (event.GetDataSize() >= 2)
		{
			IWeapon* const pEventWeapon = static_cast<IWeapon*>(
				const_cast<void*>(event.GetData(0).GetPtr()));
			if (pEventWeapon && pEventWeapon == GetClientWeapon())
			{
				state.SelectWeapon(pEventWeapon);
				state.forcedCrosshairType = event.GetData(1).GetInt();
			}
		}
		break;
	case eHUDEvent_FadeCrosshair:
		if (event.GetDataSize() >= 3)
		{
			state.fadeStartAlpha = state.alpha;
			state.fadeTargetAlpha = ClampUnit(event.GetData(0).GetFloat());
			state.fadeDuration = std::max(0.0f, event.GetData(1).GetFloat());
			state.fadeDelay = std::max(0.0f, event.GetData(2).GetFloat());
			state.fadeElapsed = 0.0f;
			if (state.fadeDelay == 0.0f && state.fadeDuration == 0.0f)
				state.alpha = state.fadeTargetAlpha;
		}
		break;
	case eHUDEvent_OnCrosshairModeChanged:
		if (event.GetDataSize() > 0)
			state.forceOff = event.GetData(0).GetInt() != 0;
		break;
	case eHUDEvent_OnCrosshairVisibilityChanged:
		if (event.GetDataSize() > 0)
		{
			const SHUDEventData& data = event.GetData(0);
			state.visible = data.m_type == SHUDEventData::eSEDT_bool
				? data.GetBool() : (data.m_type == SHUDEventData::eSEDT_int
					? data.GetInt() != 0 : state.visible);
		}
		else
		{
			state.visible = event.eventIntData != 0;
		}
		break;
	default:
		break;
	}
}

void CGameUIService::Shutdown()
{
	if (m_stopping)
		return;
	if (m_input && gEnv->pInput == m_input)
		m_input->RemoveEventListener(this);
	m_input = nullptr;
	m_stopping = true;
	SetRuntimePresentationEnabled(false);
	UnregisterHudEvents();
	if (ICryGameUI* ui = GetRuntime())
		for (const auto& page : m_pages)
			ui->DestroyCanvas(page.second.canvas);
	m_pages.clear();
	m_dialogs.clear();
	m_subscriptions.clear();
}

std::unique_ptr<IGameUIService> CreateGameUIService(ISystem* system, bool dedicatedServer)
{
	if (!system || dedicatedServer)
		return nullptr;
	return std::make_unique<CGameUIService>(*system);
}
}
