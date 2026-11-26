#include "StdAfx.h"
#include "GameUIService.h"
#include "GameUIPageController.h"
#include "../../FireMode.h"
#include "../../FireModeParams.h"
#include "../UITypes.h"

#include <IActorSystem.h>
#include <IItem.h>
#include <CryFairyGUI/Interface/IFairyGuiPlugin.h>
#include <CryFairyGUI/Interface/IFairyGuiObject.h>
#include <CryFairyGUI/Interface/IFairyGuiSystem.h>
#include <CryGame/IGameFramework.h>
#include <ILevelSystem.h>
#include <CryInput/IHardwareMouse.h>
#include <CrySystem/IConsole.h>
#include <CrySystem/ILog.h>
#include <CrySystem/ISystem.h>
#include <CrySystem/ITimer.h>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstring>
#include <cstdio>
#include <vector>

namespace GameUI
{
enum class ERuntimeAction : uint32_t
{
	None,
	Navigate,
	NavigateBack,
	LoadLevel,
	ExecuteCommand,
	ExecuteNumberCommand,
	ExecuteBooleanCommand,
	ExecuteTextCommand,
	SetResolution,
	ReadLeaderboard,
	ResumeGame,
	ReloadLevel,
	ReturnToFrontEnd,
	ExitGame
};

struct SRuntimeButton
{
	CGameUIService* pOwner = nullptr;
	ERuntimeAction action = ERuntimeAction::None;
	std::string sourceScreen;
	std::string argument;
	std::string gameRules;
	bool server = false;
	uint64_t fieldId = 0;
	double fieldValue = 0.0;
	std::string fieldText;
	Cry::FairyGUI::SFairyGuiObjectHandle object;
	Cry::FairyGUI::SFairyGuiListenerHandle listener;
};

struct SRuntimeScreen
{
	std::string name;
	std::vector<Cry::FairyGUI::SFairyGuiObjectHandle> objects;
	std::vector<std::unique_ptr<SRuntimeButton>> buttons;
};

struct SCrosshairRuntimeState
{
	std::array<Cry::FairyGUI::SFairyGuiObjectHandle, 4> primaryArms;
	std::array<Cry::FairyGUI::SFairyGuiObjectHandle, 4> alternateArms;
	std::array<Cry::FairyGUI::SFairyGuiObjectHandle, 4> hitArms;
	Cry::FairyGUI::SFairyGuiObjectHandle centerDot;
	IWeapon* pWeapon = nullptr;
	int crosshairType = eHCH_Normal;
	int forcedCrosshairType = -1;
	bool forceOff = false;
	bool visible = true;
	float alpha = 1.0f;
	float fadeStartAlpha = 1.0f;
	float fadeTargetAlpha = 1.0f;
	float fadeDelay = 0.0f;
	float fadeDuration = 0.0f;
	float fadeElapsed = 0.0f;
	float shotKick = 0.0f;
	float displayedSpread = 0.0f;
	float hitFlash = 0.0f;
};

struct SDeferredRuntimeAction
{
	ERuntimeAction action = ERuntimeAction::None;
	std::string sourceScreen;
	std::string argument;
	std::string gameRules;
	bool server = false;
	uint64_t fieldId = 0;
	double fieldValue = 0.0;
	std::string fieldText;
};

namespace
{
struct SPackageDefinition
{
	const char* path;
};

struct SScreenDefinition
{
	const char* name;
	EPackage package;
	const char* resourceName;
};

constexpr SPackageDefinition PackageDefinitions[] =
{
	{ "ui/gamesdk/bootstrap/modalwaiting.fui" },
	{ "ui/gamesdk/frontend/mainmenu.fui" },
	{ "ui/gamesdk/hud/basics.fui" },
	{ "ui/gamesdk/lobby/bag.fui" },
	{ "ui/gamesdk/dialogs/guide.fui" },
	{ "ui/gamesdk/worldspace/joystick.fui" }
};

static_assert(CRY_ARRAY_COUNT(PackageDefinitions) == static_cast<size_t>(EPackage::Count),
	"Every GameSDK UI package role must have a default path");

constexpr SScreenDefinition ScreenDefinitions[] =
{
	{ "Bootstrap", EPackage::Bootstrap, "Main" },
	{ "FrontEnd", EPackage::FrontEnd, "Main" },
	{ "InGameMenu", EPackage::FrontEnd, "Main" },
	{ "Hud", EPackage::Hud, "Main" },
	{ "Lobby", EPackage::Lobby, "Main" },
	{ "Dialog", EPackage::Dialogs, "Main" }
};

void ReportFailure(const char* operation, const Cry::FairyGUI::SFairyGuiError& error)
{
	CryWarning(VALIDATOR_MODULE_GAME, VALIDATOR_WARNING,
		"[GameUI] %s failed (code %u, offset %llu): %s",
		operation,
		static_cast<unsigned int>(error.code),
		static_cast<unsigned long long>(error.offset),
		error.message);
}

const SScreenDefinition* FindScreenDefinition(const std::string& name)
{
	for (const SScreenDefinition& definition : ScreenDefinitions)
	{
		if (name == definition.name)
			return &definition;
	}
	return nullptr;
}

std::string ReadScreenName(const Cry::FairyGUI::SFairyGuiBusinessEventField* pFields,
	uint32_t fieldCount)
{
	for (uint32_t i = 0; i < fieldCount; ++i)
	{
		const Cry::FairyGUI::SFairyGuiBusinessEventField& field = pFields[i];
		if (field.id == Field::Name &&
			field.value.type == Cry::FairyGUI::EFairyGuiBusinessValueType::Utf8 &&
			field.value.pUtf8Value != nullptr)
		{
			return std::string(field.value.pUtf8Value, field.value.utf8Length);
		}
	}
	return {};
}

int ReadCVarInt(const char* name, int fallback)
{
	if (gEnv != nullptr && gEnv->pConsole != nullptr)
	{
		if (ICVar* const pCVar = gEnv->pConsole->GetCVar(name))
			return pCVar->GetIVal();
	}
	return fallback;
}

float ReadCVarFloat(const char* name, float fallback)
{
	if (gEnv != nullptr && gEnv->pConsole != nullptr)
	{
		if (ICVar* const pCVar = gEnv->pConsole->GetCVar(name))
			return pCVar->GetFVal();
	}
	return fallback;
}

struct SRuntimeLevelEntry
{
	std::string displayName;
	std::string commandName;
	std::string gameRules;
	bool server = false;
};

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

float EstimateUtf8TextWidthInEms(const char* text)
{
	if (text == nullptr)
		return 0.0f;

	float width = 0.0f;
	for (const unsigned char* cursor = reinterpret_cast<const unsigned char*>(text);
		*cursor != 0;)
	{
		if (*cursor < 0x80)
		{
			if (*cursor == ' ')
				width += 0.34f;
			else if (*cursor == 'i' || *cursor == 'l' || *cursor == 'I'
				|| *cursor == '!' || *cursor == '|' || *cursor == '.')
				width += 0.32f;
			else if (*cursor == 'm' || *cursor == 'w' || *cursor == 'M'
				|| *cursor == 'W')
				width += 0.82f;
			else
				width += 0.58f;
			++cursor;
			continue;
		}

		// CJK characters and full-width punctuation occupy approximately one em.
		width += 1.0f;
		if ((*cursor & 0xE0) == 0xC0)
			cursor += 2;
		else if ((*cursor & 0xF0) == 0xE0)
			cursor += 3;
		else if ((*cursor & 0xF8) == 0xF0)
			cursor += 4;
		else
			++cursor;
	}
	return width;
}

float FitButtonFontSize(const char* text, float width, float height)
{
	constexpr float nominalFontSize = 25.0f;
	constexpr float minimumFontSize = 15.0f;
	const float emWidth = std::max(EstimateUtf8TextWidthInEms(text), 1.0f);
	const float widthLimitedSize = std::max(width - 24.0f, 1.0f) / emWidth;
	const float heightLimitedSize = std::max(height - 8.0f, 1.0f) / 1.15f;
	return std::max(minimumFontSize,
		std::min(nominalFontSize, std::min(widthLimitedSize, heightLimitedSize)));
}

std::vector<SRuntimeLevelEntry> EnumerateRuntimeLevels()
{
	std::vector<SRuntimeLevelEntry> levels;
	std::vector<std::string> levelIdentities;
	ILevelSystem* const pLevelSystem = gEnv != nullptr && gEnv->pGameFramework != nullptr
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

		SRuntimeLevelEntry entry;
		const char* const pName = pInfo->GetName();
		const char* const pDisplayName = pInfo->GetDisplayName();
		entry.displayName = pDisplayName != nullptr && pDisplayName[0] != '\0'
			&& pDisplayName[0] != '@' ? pDisplayName : (pName != nullptr ? pName : "未命名关卡");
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

	std::sort(levels.begin(), levels.end(), [](const SRuntimeLevelEntry& lhs,
		const SRuntimeLevelEntry& rhs)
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
	if (gEnv == nullptr || gEnv->pGameFramework == nullptr)
		return nullptr;
	IActor* const pActor = gEnv->pGameFramework->GetClientActor();
	IItem* const pItem = pActor != nullptr ? pActor->GetCurrentItem() : nullptr;
	return pItem != nullptr ? pItem->GetIWeapon() : nullptr;
}

const char* GetClientWeaponClassName()
{
	if (gEnv == nullptr || gEnv->pGameFramework == nullptr)
		return "";
	IActor* const pActor = gEnv->pGameFramework->GetClientActor();
	IItem* const pItem = pActor != nullptr ? pActor->GetCurrentItem() : nullptr;
	IEntity* const pEntity = pItem != nullptr ? pItem->GetEntity() : nullptr;
	IEntityClass* const pClass = pEntity != nullptr ? pEntity->GetClass() : nullptr;
	return pClass != nullptr && pClass->GetName() != nullptr ? pClass->GetName() : "";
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

void ConfigureCrosshairBar(Cry::FairyGUI::IFairyGuiSystem& runtime,
	Cry::FairyGUI::SFairyGuiObjectHandle handle, float centerX, float centerY,
	float width, float height, float rotation, bool visible, float alpha)
{
	Cry::FairyGUI::IFairyGuiObject* const pObject = runtime.ResolveObject(handle);
	if (pObject == nullptr)
		return;
	pObject->SetVisible(visible);
	if (!visible)
		return;
	pObject->SetSize(width, height);
	pObject->SetPivot(0.5f, 0.5f, false);
	pObject->SetPosition(centerX - width * 0.5f, centerY - height * 0.5f);
	pObject->SetRotation(rotation);
	pObject->SetAlpha(ClampUnit(alpha));
}
}

CGameUIService::CGameUIService(ISystem& system)
	: m_system(system)
	, m_crosshair(new SCrosshairRuntimeState())
{
}

CGameUIService::~CGameUIService()
{
	Shutdown();
}

size_t CGameUIService::ToIndex(EPackage package)
{
	return static_cast<size_t>(package);
}

bool CGameUIService::Initialize()
{
	Cry::FairyGUI::IFairyGuiSystem* const pRuntime = GetRuntime();
	if (pRuntime == nullptr)
		return false;

	pRuntime->SetDesignResolution(1136, 640,
		Cry::FairyGUI::EFairyGuiScaleMode::MatchWidthOrHeight);
	CryLogAlways("[GameUI] FairyGUI runtime frontend initialized");
	// The minimal GameSDK frontend is built from runtime FairyGUI primitives.
	// Authored packages remain available for optional screens, but are loaded
	// lazily so a clean project no longer depends on legacy frontend assets.
	return true;
}

Cry::FairyGUI::IFairyGuiSystem* CGameUIService::GetRuntime() const
{
	Cry::FairyGUI::IFairyGuiSystem* const pRuntime =
		Cry::FairyGUI::QueryFairyGuiSystem(&m_system);
	if (pRuntime != nullptr && !pRuntime->GetRuntimeStats().shuttingDown)
	{
		return pRuntime;
	}
	return nullptr;
}

bool CGameUIService::IsAvailable() const
{
	return GetRuntime() != nullptr;
}

void CGameUIService::Update()
{
	if (!m_hudEventsRegistered)
		RegisterHudEvents();

	// A click is dispatched synchronously by FairyGUI. Destroying the clicked
	// object from inside its own listener invalidates the event dispatcher before
	// it can finish unwinding. Execute all button work on the following game tick.
	std::vector<SDeferredRuntimeAction> actions;
	actions.swap(m_deferredRuntimeActions);
	for (const SDeferredRuntimeAction& action : actions)
		ProcessRuntimeAction(action);

	const float frameTime = gEnv != nullptr && gEnv->pTimer != nullptr
		? gEnv->pTimer->GetFrameTime() : 0.0f;
	UpdateRuntimeCrosshair(frameTime);
}

void CGameUIService::SetRuntimePresentationEnabled(bool enabled)
{
	if (m_runtimePresentationEnabled == enabled)
		return;

	m_runtimePresentationEnabled = enabled;
	if (enabled)
		return;

	// Runtime GameSDK screens are not level entities. Dispose them when their host
	// (for example Sandbox game mode) is no longer presenting game UI so they
	// cannot remain visible or retain input listeners in editor mode.
	while (!m_runtimeScreens.empty())
	{
		HideRuntimeScreen(m_runtimeScreens.begin()->first);
	}
	while (!m_screens.empty())
	{
		HideScreen(m_screens.begin()->first);
	}
	SetHardwareMouseVisible(false);
	m_runtimeBackTargets.clear();
	m_deferredRuntimeActions.clear();
}

bool CGameUIService::LoadPackage(EPackage package, const char* path)
{
	const size_t index = ToIndex(package);
	if (index >= m_packages.size() || path == nullptr || path[0] == '\0')
	{
		return false;
	}
	if (m_packages[index].IsValid())
	{
		return true;
	}

	Cry::FairyGUI::IFairyGuiSystem* const pRuntime = GetRuntime();
	if (pRuntime == nullptr)
	{
		return false;
	}

	Cry::FairyGUI::SFairyGuiError error;
	if (!pRuntime->LoadPackage(path, m_packages[index], &error))
	{
		ReportFailure("LoadPackage", error);
		return false;
	}
	return true;
}

bool CGameUIService::EnsurePackageLoaded(EPackage package)
{
	const size_t index = ToIndex(package);
	if (index >= CRY_ARRAY_COUNT(PackageDefinitions))
		return false;
	return LoadPackage(package, PackageDefinitions[index].path);
}

void CGameUIService::UnloadPackage(EPackage package)
{
	const size_t index = ToIndex(package);
	if (index >= m_packages.size() || !m_packages[index].IsValid())
	{
		return;
	}
	if (Cry::FairyGUI::IFairyGuiSystem* const pRuntime = GetRuntime())
	{
		pRuntime->UnloadPackage(m_packages[index]);
	}
	m_packages[index].Reset();
}

bool CGameUIService::CreateObject(EPackage package, const char* resourceName,
	Cry::FairyGUI::SFairyGuiObjectHandle& outObject)
{
	outObject.Reset();
	const size_t index = ToIndex(package);
	if (index >= m_packages.size() || !EnsurePackageLoaded(package) ||
		resourceName == nullptr || resourceName[0] == '\0')
	{
		return false;
	}
	Cry::FairyGUI::IFairyGuiSystem* const pRuntime = GetRuntime();
	if (pRuntime == nullptr)
	{
		return false;
	}

	Cry::FairyGUI::SFairyGuiError error;
	if (!pRuntime->CreateObject(m_packages[index], resourceName, outObject, &error))
	{
		ReportFailure("CreateObject", error);
		return false;
	}
	return true;
}

bool CGameUIService::ShowScreen(const std::string& name)
{
	if (!m_runtimePresentationEnabled)
		return false;

	if (IsRuntimeScreen(name))
		return ShowRuntimeScreen(name);

	const SScreenDefinition* const pDefinition = FindScreenDefinition(name);
	if (pDefinition == nullptr)
	{
		CryWarning(VALIDATOR_MODULE_GAME, VALIDATOR_WARNING,
			"[GameUI] No FairyGUI screen mapping exists for '%s'", name.c_str());
		return false;
	}

	Cry::FairyGUI::IFairyGuiSystem* const pRuntime = GetRuntime();
	if (pRuntime == nullptr)
		return false;

	auto existing = m_screens.find(name);
	if (existing != m_screens.end())
	{
		if (Cry::FairyGUI::IFairyGuiObject* const pObject =
			pRuntime->ResolveObject(existing->second))
		{
			pObject->SetVisible(true);
			pObject->BringToFront();
			UpdateHardwareMouseVisibility();
			return true;
		}
		m_pageControllers.erase(name);
		m_screens.erase(existing);
	}

	Cry::FairyGUI::SFairyGuiObjectHandle screen;
	if (!CreateObject(pDefinition->package, pDefinition->resourceName, screen))
		return false;

	Cry::FairyGUI::SFairyGuiError error;
	if (!pRuntime->ReparentObject(screen, pRuntime->GetRoot(), &error))
	{
		ReportFailure("ReparentObject", error);
		if (Cry::FairyGUI::IFairyGuiObject* const pObject = pRuntime->ResolveObject(screen))
			pObject->Dispose();
		return false;
	}

	if (Cry::FairyGUI::IFairyGuiObject* const pObject = pRuntime->ResolveObject(screen))
	{
		pObject->SetVisible(true);
		pObject->BringToFront();
	}
	m_screens.emplace(name, screen);
	std::unique_ptr<CGameUIPageController> controller(
		new CGameUIPageController(*this, screen, name.c_str()));
	if (controller->Initialize())
		m_pageControllers.emplace(name, std::move(controller));
	UpdateHardwareMouseVisibility();
	return true;
}

void CGameUIService::HideScreen(const std::string& name)
{
	if (IsRuntimeScreen(name))
	{
		HideRuntimeScreen(name);
		return;
	}

	auto existing = m_screens.find(name);
	if (existing == m_screens.end())
		return;
	m_pageControllers.erase(name);

	if (Cry::FairyGUI::IFairyGuiSystem* const pRuntime = GetRuntime())
	{
		if (Cry::FairyGUI::IFairyGuiObject* const pObject =
			pRuntime->ResolveObject(existing->second))
		{
			pObject->Dispose();
		}
	}
	m_screens.erase(existing);
	UpdateHardwareMouseVisibility();
}

void CGameUIService::SetHardwareMouseVisible(bool visible)
{
	if (m_hardwareMouseVisible == visible)
		return;

	IHardwareMouse* const pHardwareMouse = m_system.GetIHardwareMouse();
	if (pHardwareMouse == nullptr)
		return;

	if (visible)
		pHardwareMouse->IncrementCounter();
	else
		pHardwareMouse->DecrementCounter();
	m_hardwareMouseVisible = visible;
}

void CGameUIService::UpdateHardwareMouseVisibility()
{
	bool needsHardwareMouse = !m_screens.empty();
	if (!needsHardwareMouse)
	{
		for (const auto& screen : m_runtimeScreens)
		{
			// Loading and the in-game HUD are display-only. All other GameSDK
			// screens contain controls and therefore own one cursor reference.
			if (screen.first != "Bootstrap" && screen.first != "Hud")
			{
				needsHardwareMouse = true;
				break;
			}
		}
	}
	SetHardwareMouseVisible(m_runtimePresentationEnabled && needsHardwareMouse);
}

bool CGameUIService::IsRuntimeScreen(const std::string& name) const
{
	return name == "Bootstrap" || name == "FrontEnd" || name == "LevelSelect"
		|| name == "SinglePlayer" || name == "Multiplayer" || name == "Options"
		|| name == "MultiplayerJoin" || name == "MultiplayerHost"
		|| name == "GraphicsOptions" || name == "SoundOptions"
		|| name == "ControlOptions" || name == "GamepadLayout"
		|| name == "StereoOptions" || name == "Profile"
		|| name == "UserStats" || name == "WeaponCustomization"
		|| name == "Leaderboard" || name == "Credits"
		|| name == "InGameMenu" || name == "Hud";
}

bool CGameUIService::AddRuntimeRectangle(SRuntimeScreen& screen, float x, float y,
	float width, float height, uint32_t fillColorRgba, bool touchable,
	uint32_t lineColorRgba, float lineWidth,
	Cry::FairyGUI::SFairyGuiObjectHandle* pOutObject)
{
	Cry::FairyGUI::IFairyGuiSystem* const pRuntime = GetRuntime();
	if (pRuntime == nullptr)
		return false;
	Cry::FairyGUI::SFairyGuiObjectHandle object;
	Cry::FairyGUI::SFairyGuiError error;
	if (!pRuntime->CreateRectangle(pRuntime->GetRoot(), {}, x, y, width, height,
		lineWidth, lineColorRgba, fillColorRgba, object, &error))
	{
		ReportFailure("CreateRectangle", error);
		return false;
	}
	if (Cry::FairyGUI::IFairyGuiObject* const pObject = pRuntime->ResolveObject(object))
		pObject->SetTouchable(touchable);
	screen.objects.push_back(object);
	if (pOutObject != nullptr)
		*pOutObject = object;
	return true;
}

bool CGameUIService::AddRuntimeText(SRuntimeScreen& screen, float x, float y,
	float width, float height, const char* text, float fontSize, uint32_t colorRgba,
	uint8_t horizontalAlign, uint8_t verticalAlign, bool bold, bool singleLine)
{
	Cry::FairyGUI::IFairyGuiSystem* const pRuntime = GetRuntime();
	if (pRuntime == nullptr)
		return false;
	Cry::FairyGUI::SFairyGuiObjectHandle object;
	Cry::FairyGUI::SFairyGuiError error;
	if (!pRuntime->CreateText(pRuntime->GetRoot(), x, y, width, height, text,
		fontSize, colorRgba, horizontalAlign, verticalAlign, bold, singleLine,
		object, &error))
	{
		ReportFailure("CreateText", error);
		return false;
	}
	// Runtime labels are visual children layered above their backgrounds. They
	// must not intercept pointer hit-testing intended for the button rectangle.
	if (Cry::FairyGUI::IFairyGuiObject* const pObject = pRuntime->ResolveObject(object))
		pObject->SetTouchable(false);
	screen.objects.push_back(object);
	return true;
}

bool CGameUIService::AddRuntimeImage(SRuntimeScreen& screen, float x, float y,
	float width, float height, const char* texturePath, uint8_t fillMode, float alpha)
{
	Cry::FairyGUI::IFairyGuiSystem* const pRuntime = GetRuntime();
	if (pRuntime == nullptr)
		return false;
	Cry::FairyGUI::SFairyGuiObjectHandle object;
	Cry::FairyGUI::SFairyGuiError error;
	if (!pRuntime->CreateImage(pRuntime->GetRoot(), x, y, width, height,
		texturePath, fillMode, alpha, object, &error))
	{
		ReportFailure("CreateImage", error);
		return false;
	}
	screen.objects.push_back(object);
	return true;
}

bool CGameUIService::AddRuntimeButton(SRuntimeScreen& screen, float x, float y,
	float width, float height, const char* text, uint32_t action, const char* argument,
	bool server, const char* gameRules, uint64_t fieldId, double fieldValue,
	const char* fieldText)
{
	Cry::FairyGUI::IFairyGuiSystem* const pRuntime = GetRuntime();
	if (pRuntime == nullptr)
		return false;
	if (!AddRuntimeRectangle(screen, x, y, width, height, 0x167FA3FFu, true,
		0x65DDEBFFu, 2.0f))
	{
		return false;
	}
	const Cry::FairyGUI::SFairyGuiObjectHandle buttonObject = screen.objects.back();
	const float fontSize = FitButtonFontSize(text, width, height);
	if (!AddRuntimeText(screen, x, y, width, height, text, fontSize, 0xFFFFFFFFu,
		1, 1, true, true))
	{
		return false;
	}

	std::unique_ptr<SRuntimeButton> button(new SRuntimeButton());
	button->pOwner = this;
	button->action = static_cast<ERuntimeAction>(action);
	button->sourceScreen = screen.name;
	button->argument = argument != nullptr ? argument : "";
	button->gameRules = gameRules != nullptr ? gameRules : "";
	button->server = server;
	button->fieldId = fieldId;
	button->fieldValue = fieldValue;
	button->fieldText = fieldText != nullptr ? fieldText : "";
	button->object = buttonObject;
	Cry::FairyGUI::IFairyGuiObject* const pObject = pRuntime->ResolveObject(buttonObject);
	if (pObject == nullptr)
		return false;
	button->listener = pObject->AddEventListener(Cry::FairyGUI::EFairyGuiEventId::Click,
		&CGameUIService::OnRuntimeButtonClicked, button.get());
	if (!button->listener.IsValid())
		return false;
	screen.buttons.push_back(std::move(button));
	return true;
}

bool CGameUIService::PublishCommand(const char* command, const char* argument,
	bool server, const char* gameRules)
{
	if (command == nullptr || command[0] == '\0')
		return false;
	Cry::FairyGUI::SFairyGuiBusinessEventField fields[4];
	uint32_t fieldCount = 0;
	fields[fieldCount++] = { Field::Name,
		Cry::FairyGUI::SFairyGuiBusinessValue::Utf8(command,
			static_cast<uint32_t>(strlen(command))) };
	if (argument != nullptr && argument[0] != '\0')
	{
		fields[fieldCount++] = { Field::LevelName,
			Cry::FairyGUI::SFairyGuiBusinessValue::Utf8(argument,
				static_cast<uint32_t>(strlen(argument))) };
		fields[fieldCount++] = { Field::Server,
			Cry::FairyGUI::SFairyGuiBusinessValue::Boolean(server) };
	}
	if (gameRules != nullptr && gameRules[0] != '\0')
	{
		fields[fieldCount++] = { Field::GameRules,
			Cry::FairyGUI::SFairyGuiBusinessValue::Utf8(gameRules,
				static_cast<uint32_t>(strlen(gameRules))) };
	}
	return Publish(Event::ExecuteCommand, Schema::Command, fields, fieldCount);
}

bool CGameUIService::PublishHostGameCommand(const char* mapPath,
	const char* gameRules, bool lan)
{
	if (mapPath == nullptr || mapPath[0] == '\0' ||
		gameRules == nullptr || gameRules[0] == '\0')
	{
		return false;
	}

	static const char command[] = "Lobby.HostGame";
	const Cry::FairyGUI::SFairyGuiBusinessEventField fields[] =
	{
		{ Field::Name, Cry::FairyGUI::SFairyGuiBusinessValue::Utf8(command,
			static_cast<uint32_t>(strlen(command))) },
		{ Field::Lan, Cry::FairyGUI::SFairyGuiBusinessValue::Boolean(lan) },
		{ Field::MapPath, Cry::FairyGUI::SFairyGuiBusinessValue::Utf8(mapPath,
			static_cast<uint32_t>(strlen(mapPath))) },
		{ Field::GameRules, Cry::FairyGUI::SFairyGuiBusinessValue::Utf8(gameRules,
			static_cast<uint32_t>(strlen(gameRules))) }
	};
	return Publish(Event::ExecuteCommand, Schema::Command, fields,
		CRY_ARRAY_COUNT(fields));
}

bool CGameUIService::PublishNumberCommand(const char* command, uint64_t fieldId,
	double value)
{
	if (command == nullptr || command[0] == '\0' || fieldId == 0)
		return false;
	const Cry::FairyGUI::SFairyGuiBusinessEventField fields[] =
	{
		{ Field::Name, Cry::FairyGUI::SFairyGuiBusinessValue::Utf8(command,
			static_cast<uint32_t>(strlen(command))) },
		{ fieldId, Cry::FairyGUI::SFairyGuiBusinessValue::Number(value) }
	};
	return Publish(Event::ExecuteCommand, Schema::Command, fields,
		CRY_ARRAY_COUNT(fields));
}

bool CGameUIService::PublishBooleanCommand(const char* command, uint64_t fieldId,
	bool value)
{
	if (command == nullptr || command[0] == '\0' || fieldId == 0)
		return false;
	const Cry::FairyGUI::SFairyGuiBusinessEventField fields[] =
	{
		{ Field::Name, Cry::FairyGUI::SFairyGuiBusinessValue::Utf8(command,
			static_cast<uint32_t>(strlen(command))) },
		{ fieldId, Cry::FairyGUI::SFairyGuiBusinessValue::Boolean(value) }
	};
	return Publish(Event::ExecuteCommand, Schema::Command, fields,
		CRY_ARRAY_COUNT(fields));
}

bool CGameUIService::PublishTextCommand(const char* command, uint64_t fieldId,
	const char* value)
{
	if (command == nullptr || command[0] == '\0' || fieldId == 0 || value == nullptr)
		return false;
	const Cry::FairyGUI::SFairyGuiBusinessEventField fields[] =
	{
		{ Field::Name, Cry::FairyGUI::SFairyGuiBusinessValue::Utf8(command,
			static_cast<uint32_t>(strlen(command))) },
		{ fieldId, Cry::FairyGUI::SFairyGuiBusinessValue::Utf8(value,
			static_cast<uint32_t>(strlen(value))) }
	};
	return Publish(Event::ExecuteCommand, Schema::Command, fields,
		CRY_ARRAY_COUNT(fields));
}

bool CGameUIService::PublishResolutionCommand(int width, int height)
{
	static const char command[] = "Settings.SetResolution";
	const bool fullscreen = ReadCVarInt("r_Fullscreen", 0) != 0;
	const Cry::FairyGUI::SFairyGuiBusinessEventField fields[] =
	{
		{ Field::Name, Cry::FairyGUI::SFairyGuiBusinessValue::Utf8Literal(command) },
		{ Field::Width, Cry::FairyGUI::SFairyGuiBusinessValue::SignedInteger(width) },
		{ Field::Height, Cry::FairyGUI::SFairyGuiBusinessValue::SignedInteger(height) },
		{ Field::Fullscreen, Cry::FairyGUI::SFairyGuiBusinessValue::Boolean(fullscreen) }
	};
	return Publish(Event::ExecuteCommand, Schema::Command, fields,
		CRY_ARRAY_COUNT(fields));
}

bool CGameUIService::PublishLeaderboardCommand()
{
	static const char command[] = "Lobby.ReadLeaderboard";
	const Cry::FairyGUI::SFairyGuiBusinessEventField fields[] =
	{
		{ Field::Name, Cry::FairyGUI::SFairyGuiBusinessValue::Utf8Literal(command) },
		{ Field::LeaderboardId, Cry::FairyGUI::SFairyGuiBusinessValue::SignedInteger(0) },
		{ Field::Mode, Cry::FairyGUI::SFairyGuiBusinessValue::SignedInteger(0) },
		{ Field::EntryCount, Cry::FairyGUI::SFairyGuiBusinessValue::SignedInteger(20) }
	};
	return Publish(Event::ExecuteCommand, Schema::Command, fields,
		CRY_ARRAY_COUNT(fields));
}

bool CGameUIService::NavigateRuntimeScreen(const std::string& source,
	const std::string& target)
{
	if (source.empty() || target.empty() || !IsRuntimeScreen(target))
		return false;
	// Build the destination while the source remains visible. Apart from avoiding
	// a black frame, this makes navigation transactional: a malformed or missing
	// destination can never destroy the only usable screen.
	if (!ShowRuntimeScreen(target))
		return false;
	m_runtimeBackTargets[target] = source;
	HideRuntimeScreen(source);
	return true;
}

bool CGameUIService::NavigateBack(const std::string& source)
{
	std::string target = "FrontEnd";
	auto existing = m_runtimeBackTargets.find(source);
	if (existing != m_runtimeBackTargets.end())
		target = existing->second;
	if (!ShowRuntimeScreen(target))
		return false;
	if (existing != m_runtimeBackTargets.end())
		m_runtimeBackTargets.erase(existing);
	HideRuntimeScreen(source);
	return true;
}

void CGameUIService::OnRuntimeButtonClicked(Cry::FairyGUI::SFairyGuiEvent& event,
	void* pUserData)
{
	SRuntimeButton* const pButton = static_cast<SRuntimeButton*>(pUserData);
	if (pButton == nullptr || pButton->pOwner == nullptr)
		return;
	event.StopPropagation();
	pButton->pOwner->QueueRuntimeAction(static_cast<uint32_t>(pButton->action),
		pButton->sourceScreen, pButton->argument, pButton->gameRules,
		pButton->server, pButton->fieldId, pButton->fieldValue, pButton->fieldText);
}

void CGameUIService::QueueRuntimeAction(uint32_t action,
	const std::string& sourceScreen, const std::string& argument,
	const std::string& gameRules, bool server, uint64_t fieldId,
	double fieldValue, const std::string& fieldText)
{
	SDeferredRuntimeAction request;
	request.action = static_cast<ERuntimeAction>(action);
	request.sourceScreen = sourceScreen;
	request.argument = argument;
	request.gameRules = gameRules;
	request.server = server;
	request.fieldId = fieldId;
	request.fieldValue = fieldValue;
	request.fieldText = fieldText;
	m_deferredRuntimeActions.push_back(std::move(request));
}

void CGameUIService::ProcessRuntimeAction(const SDeferredRuntimeAction& request)
{
	switch (request.action)
	{
	case ERuntimeAction::Navigate:
		NavigateRuntimeScreen(request.sourceScreen, request.argument);
		break;
	case ERuntimeAction::NavigateBack:
		NavigateBack(request.sourceScreen);
		break;
	case ERuntimeAction::LoadLevel:
		if (request.server)
		{
			// Multiplayer maps must create a lobby session before the map command is
			// issued. Keeping the picker visible also leaves a usable recovery path
			// when session creation fails; LEVEL_LOAD_START owns the loading overlay.
			PublishHostGameCommand(request.argument.c_str(),
				request.gameRules.c_str(), true);
		}
		else if (PublishCommand("Game.LoadLevel", request.argument.c_str(), false,
			request.gameRules.c_str()))
		{
			HideRuntimeScreen(request.sourceScreen);
		}
		break;
	case ERuntimeAction::ExecuteCommand:
		PublishCommand(request.argument.c_str());
		break;
	case ERuntimeAction::ExecuteNumberCommand:
		PublishNumberCommand(request.argument.c_str(), request.fieldId, request.fieldValue);
		if (request.sourceScreen == "GraphicsOptions" ||
			request.sourceScreen == "ControlOptions" ||
			request.sourceScreen == "StereoOptions")
		{
			HideRuntimeScreen(request.sourceScreen);
			ShowRuntimeScreen(request.sourceScreen);
		}
		break;
	case ERuntimeAction::ExecuteBooleanCommand:
		PublishBooleanCommand(request.argument.c_str(), request.fieldId,
			request.fieldValue != 0.0);
		if (request.fieldId == Field::Resume && request.fieldValue != 0.0 &&
			(request.argument == "Game.Save" || request.argument == "Game.Load"))
		{
			PublishCommand("Game.ClosePauseMenu");
		}
		else if (request.sourceScreen == "GraphicsOptions" ||
			request.sourceScreen == "ControlOptions" ||
			request.sourceScreen == "GamepadLayout" ||
			request.sourceScreen == "WeaponCustomization")
		{
			HideRuntimeScreen(request.sourceScreen);
			ShowRuntimeScreen(request.sourceScreen);
		}
		break;
	case ERuntimeAction::ExecuteTextCommand:
		PublishTextCommand(request.argument.c_str(), request.fieldId,
			request.fieldText.c_str());
		break;
	case ERuntimeAction::SetResolution:
	{
		int width = 0;
		int height = 0;
		if (std::sscanf(request.argument.c_str(), "%dx%d", &width, &height) == 2 &&
			width > 0 && height > 0)
		{
			PublishResolutionCommand(width, height);
			HideRuntimeScreen(request.sourceScreen);
			ShowRuntimeScreen(request.sourceScreen);
		}
		break;
	}
	case ERuntimeAction::ReadLeaderboard:
		PublishLeaderboardCommand();
		break;
	case ERuntimeAction::ResumeGame:
		PublishCommand("Game.ClosePauseMenu");
		break;
	case ERuntimeAction::ReloadLevel:
		PublishCommand("Game.ReloadLevel");
		PublishCommand("Game.ClosePauseMenu");
		break;
	case ERuntimeAction::ReturnToFrontEnd:
		PublishCommand("Game.ReturnToMenu");
		break;
	case ERuntimeAction::ExitGame:
		PublishCommand("Game.Exit");
		break;
	default:
		break;
	}
}

bool CGameUIService::ShowRuntimeScreen(const std::string& name)
{
	if (!m_runtimePresentationEnabled)
		return false;

	Cry::FairyGUI::IFairyGuiSystem* const pRuntime = GetRuntime();
	if (pRuntime == nullptr)
		return false;
	auto existing = m_runtimeScreens.find(name);
	if (existing != m_runtimeScreens.end())
	{
		for (const Cry::FairyGUI::SFairyGuiObjectHandle object : existing->second->objects)
		{
			if (Cry::FairyGUI::IFairyGuiObject* const pObject = pRuntime->ResolveObject(object))
			{
				pObject->SetVisible(true);
				pObject->BringToFront();
			}
		}
		UpdateHardwareMouseVisibility();
		return true;
	}

	std::unique_ptr<SRuntimeScreen> screen(new SRuntimeScreen());
	screen->name = name;
	bool success = true;
	if (name == "Bootstrap")
	{
		success = AddRuntimeRectangle(*screen, 0, 0, 1136, 640, 0x0B111BF0u)
			&& AddRuntimeText(*screen, 0, 255, 1136, 70, "正在加载关卡...",
				34.0f, 0xFFFFFFFFu, 1, 1, true)
			&& AddRuntimeText(*screen, 0, 325, 1136, 36, "FairyGUI",
				18.0f, 0x76DDEBFFu, 1, 1, false);
	}
	else if (name == "FrontEnd")
	{
		// Draw a solid background so the frontend can appear before textures are loaded.
		success = AddRuntimeRectangle(*screen, 0, 0, 1136, 640, 0x09111DFFu);
		success = success
			&& AddRuntimeRectangle(*screen, 0, 0, 1136, 640, 0x06101AC8u)
			&& AddRuntimeRectangle(*screen, 34, 24, 448, 592, 0x0D1A27E8u,
				false, 0x42647CFFu, 1.5f)
			&& AddRuntimeText(*screen, 72, 48, 374, 48, "CRYENGINE GameSDK",
				34.0f, 0xFFFFFFFFu, 0, 1, true)
			&& AddRuntimeText(*screen, 74, 94, 370, 28, "FairyGUI 游戏前端",
				17.0f, 0x7ADDEBFFu, 0, 1, false)
			&& AddRuntimeButton(*screen, 72, 136, 372, 34, "单人游戏",
				static_cast<uint32_t>(ERuntimeAction::Navigate), "SinglePlayer")
			&& AddRuntimeButton(*screen, 72, 175, 372, 34, "多人游戏",
				static_cast<uint32_t>(ERuntimeAction::Navigate), "Multiplayer")
			&& AddRuntimeButton(*screen, 72, 214, 372, 34, "继续游戏 / 载入存档",
				static_cast<uint32_t>(ERuntimeAction::ExecuteCommand), "Game.Load")
			&& AddRuntimeButton(*screen, 72, 253, 372, 34, "选项",
				static_cast<uint32_t>(ERuntimeAction::Navigate), "Options")
			&& AddRuntimeButton(*screen, 72, 292, 372, 34, "玩家档案",
				static_cast<uint32_t>(ERuntimeAction::Navigate), "Profile")
			&& AddRuntimeButton(*screen, 72, 331, 372, 34, "用户统计",
				static_cast<uint32_t>(ERuntimeAction::Navigate), "UserStats")
			&& AddRuntimeButton(*screen, 72, 370, 372, 34, "排行榜",
				static_cast<uint32_t>(ERuntimeAction::Navigate), "Leaderboard")
			&& AddRuntimeButton(*screen, 72, 409, 372, 34, "武器定制",
				static_cast<uint32_t>(ERuntimeAction::Navigate), "WeaponCustomization")
			&& AddRuntimeButton(*screen, 72, 448, 372, 34, "手柄布局",
				static_cast<uint32_t>(ERuntimeAction::Navigate), "GamepadLayout")
			&& AddRuntimeButton(*screen, 72, 487, 372, 34, "制作人员",
				static_cast<uint32_t>(ERuntimeAction::Navigate), "Credits")
			&& AddRuntimeButton(*screen, 72, 536, 372, 38, "退出游戏",
				static_cast<uint32_t>(ERuntimeAction::ExitGame))
			&& AddRuntimeText(*screen, 72, 582, 372, 20,
				"单人游戏  ·  多人游戏  ·  档案  ·  选项", 12.0f,
				0x8FA9BAFFu, 0, 1, false, true);
	}
	else if (name == "SinglePlayer")
	{
		success = AddRuntimeRectangle(*screen, 0, 0, 1136, 640, 0x0C1420FAu)
			&& AddRuntimeText(*screen, 0, 48, 1136, 58, "单人游戏",
				38.0f, 0xFFFFFFFFu, 1, 1, true)
			&& AddRuntimeText(*screen, 0, 108, 1136, 30,
				"开始战役、载入进度或直接选择关卡", 18.0f,
				0x9CC7D8FFu, 1, 1, false)
			&& AddRuntimeButton(*screen, 210, 180, 330, 58, "开始 Woodland 战役",
				static_cast<uint32_t>(ERuntimeAction::LoadLevel),
				"singleplayer/woodland", false, "SinglePlayer")
			&& AddRuntimeButton(*screen, 596, 180, 330, 58, "继续 / 载入存档",
				static_cast<uint32_t>(ERuntimeAction::ExecuteCommand), "Game.Load")
			&& AddRuntimeButton(*screen, 210, 266, 330, 58, "VR Demo",
				static_cast<uint32_t>(ERuntimeAction::LoadLevel),
				"singleplayer/vr_demo", false, "SinglePlayer")
			&& AddRuntimeButton(*screen, 596, 266, 330, 58, "选择全部关卡",
				static_cast<uint32_t>(ERuntimeAction::Navigate), "LevelSelect")
			&& AddRuntimeText(*screen, 210, 374, 716, 70,
				"模式：单人战役    难度：使用当前档案设置\n进度由 GameSDK 存档系统管理",
				20.0f, 0xDCE7EFFFu, 1, 1, false)
			&& AddRuntimeButton(*screen, 418, 500, 300, 54, "返回主菜单",
				static_cast<uint32_t>(ERuntimeAction::NavigateBack));
	}
	else if (name == "Multiplayer")
	{
		success = AddRuntimeRectangle(*screen, 0, 0, 1136, 640, 0x0C1420FAu)
			&& AddRuntimeText(*screen, 0, 48, 1136, 58, "多人游戏",
				38.0f, 0xFFFFFFFFu, 1, 1, true)
			&& AddRuntimeText(*screen, 0, 108, 1136, 30,
				"搜索服务器、建立主机并查看在线统计", 18.0f,
				0x9CC7D8FFu, 1, 1, false)
			&& AddRuntimeButton(*screen, 210, 174, 330, 54, "加入多人游戏",
				static_cast<uint32_t>(ERuntimeAction::Navigate), "MultiplayerJoin")
			&& AddRuntimeButton(*screen, 596, 174, 330, 54, "建立多人游戏",
				static_cast<uint32_t>(ERuntimeAction::Navigate), "MultiplayerHost")
			&& AddRuntimeButton(*screen, 210, 246, 330, 54, "排行榜",
				static_cast<uint32_t>(ERuntimeAction::Navigate), "Leaderboard")
			&& AddRuntimeButton(*screen, 596, 246, 330, 54, "用户统计",
				static_cast<uint32_t>(ERuntimeAction::Navigate), "UserStats")
			&& AddRuntimeButton(*screen, 210, 318, 330, 54, "玩家档案",
				static_cast<uint32_t>(ERuntimeAction::Navigate), "Profile")
			&& AddRuntimeButton(*screen, 596, 318, 330, 54, "刷新在线玩家",
				static_cast<uint32_t>(ERuntimeAction::ExecuteCommand), "Multiplayer.GetPlayers")
			&& AddRuntimeText(*screen, 210, 404, 716, 46,
				"加入、主机、玩家、统计和排行榜入口均使用 GameSDK 业务事件",
				18.0f, 0xDCE7EFFFu, 1, 1, false)
			&& AddRuntimeButton(*screen, 418, 500, 300, 54, "返回主菜单",
				static_cast<uint32_t>(ERuntimeAction::NavigateBack));
	}
	else if (name == "MultiplayerJoin")
	{
		success = AddRuntimeRectangle(*screen, 0, 0, 1136, 640, 0x0C1420FAu)
			&& AddRuntimeText(*screen, 0, 42, 1136, 56, "加入多人游戏",
				36.0f, 0xFFFFFFFFu, 1, 1, true)
			&& AddRuntimeButton(*screen, 186, 118, 236, 50, "搜索互联网",
				static_cast<uint32_t>(ERuntimeAction::ExecuteBooleanCommand),
				"Lobby.SearchGames", false, nullptr, Field::Lan, 0.0)
			&& AddRuntimeButton(*screen, 450, 118, 236, 50, "搜索局域网",
				static_cast<uint32_t>(ERuntimeAction::ExecuteBooleanCommand),
				"Lobby.SearchGames", false, nullptr, Field::Lan, 1.0)
			&& AddRuntimeButton(*screen, 714, 118, 236, 50, "连接本机服务器",
				static_cast<uint32_t>(ERuntimeAction::ExecuteTextCommand),
				"Multiplayer.ConnectToServer", false, nullptr, Field::Value, 0.0,
				"127.0.0.1")
			&& AddRuntimeRectangle(*screen, 138, 198, 860, 258, 0x18283BF2u,
				false, 0x35536FFFu, 2.0f)
			&& AddRuntimeText(*screen, 162, 214, 812, 38,
				"服务器                    模式                 地图            玩家",
				20.0f, 0xFFFFFFFFu, 0, 1, true)
			&& AddRuntimeText(*screen, 162, 268, 812, 124,
				"等待搜索结果...\n\n互联网与局域网结果由 Lobby.SearchGames 异步更新。\n本机直连用于开发环境快速验证。",
				19.0f, 0xC8D6E1FFu, 0, 1, false)
			&& AddRuntimeButton(*screen, 418, 512, 300, 54, "返回多人游戏",
				static_cast<uint32_t>(ERuntimeAction::NavigateBack));
	}
	else if (name == "MultiplayerHost")
	{
		success = AddRuntimeRectangle(*screen, 0, 0, 1136, 640, 0x0C1420FAu)
			&& AddRuntimeText(*screen, 0, 42, 1136, 56, "建立多人游戏",
				36.0f, 0xFFFFFFFFu, 1, 1, true)
			&& AddRuntimeText(*screen, 0, 102, 1136, 34,
				"选择地图和规则；主机参数通过 Game.LoadLevel 业务事件提交",
				18.0f, 0x9CC7D8FFu, 1, 1, false)
			&& AddRuntimeText(*screen, 188, 164, 350, 34, "Team Instant Action",
				21.0f, 0xFFFFFFFFu, 1, 1, true)
			&& AddRuntimeText(*screen, 598, 164, 350, 34, "Instant Action",
				21.0f, 0xFFFFFFFFu, 1, 1, true)
			&& AddRuntimeButton(*screen, 188, 210, 350, 58, "Airfield",
				static_cast<uint32_t>(ERuntimeAction::LoadLevel),
				"multiplayer/airfield", true, "TeamInstantAction")
			&& AddRuntimeButton(*screen, 598, 210, 350, 58, "Airfield",
				static_cast<uint32_t>(ERuntimeAction::LoadLevel),
				"multiplayer/airfield", true, "InstantAction")
			&& AddRuntimeButton(*screen, 188, 294, 350, 58, "Woodland",
				static_cast<uint32_t>(ERuntimeAction::LoadLevel),
				"singleplayer/woodland", true, "TeamInstantAction")
			&& AddRuntimeButton(*screen, 598, 294, 350, 58, "Woodland",
				static_cast<uint32_t>(ERuntimeAction::LoadLevel),
				"singleplayer/woodland", true, "InstantAction")
			&& AddRuntimeText(*screen, 188, 388, 760, 54,
				"网络：联机主机    最大玩家数、队伍与轮次沿用当前 GameSDK 配置",
				18.0f, 0xC8D6E1FFu, 1, 1, false)
			&& AddRuntimeButton(*screen, 418, 500, 300, 54, "返回多人游戏",
				static_cast<uint32_t>(ERuntimeAction::NavigateBack));
	}
	else if (name == "LevelSelect")
	{
		const std::vector<SRuntimeLevelEntry> levels = EnumerateRuntimeLevels();
		success = AddRuntimeRectangle(*screen, 0, 0, 1136, 640, 0x0C1420FAu)
			&& AddRuntimeText(*screen, 0, 52, 1136, 58, "选择关卡",
				38.0f, 0xFFFFFFFFu, 1, 1, true);
		if (success && levels.empty())
		{
			success = AddRuntimeText(*screen, 188, 190, 760, 80,
				"没有扫描到可用关卡。请确认 levels 目录和 level.pak/level.cry 文件完整。",
				20.0f, 0xC8D6E1FFu, 1, 1, false);
		}
		else if (success)
		{
			const size_t columnCount = levels.size() <= 6 ? 2u : 3u;
			const size_t rowCount = (levels.size() + columnCount - 1u) / columnCount;
			const float horizontalGap = 24.0f;
			const float left = 110.0f;
			const float availableWidth = 916.0f;
			const float buttonWidth = (availableWidth
				- horizontalGap * static_cast<float>(columnCount - 1u))
				/ static_cast<float>(columnCount);
			const float verticalGap = 12.0f;
			const float availableHeight = 350.0f;
			const float buttonHeight = std::max(32.0f, std::min(58.0f,
				(availableHeight - verticalGap * static_cast<float>(rowCount - 1u))
				/ static_cast<float>(rowCount)));
			for (size_t index = 0; success && index < levels.size(); ++index)
			{
				const size_t column = index % columnCount;
				const size_t row = index / columnCount;
				const float x = left + static_cast<float>(column)
					* (buttonWidth + horizontalGap);
				const float y = 130.0f + static_cast<float>(row)
					* (buttonHeight + verticalGap);
				const SRuntimeLevelEntry& level = levels[index];
				const std::string label = level.displayName
					+ (level.server ? "（多人）" : "（单人）");
				success = AddRuntimeButton(*screen, x, y, buttonWidth, buttonHeight,
					label.c_str(), static_cast<uint32_t>(ERuntimeAction::LoadLevel),
					level.commandName.c_str(), level.server, level.gameRules.c_str());
			}
			CryLogAlways("[GameUI] LevelSelect enumerated %u levels",
				static_cast<unsigned int>(levels.size()));
		}
		success = success && AddRuntimeButton(*screen, 418, 540, 300, 54, "返回",
			static_cast<uint32_t>(ERuntimeAction::NavigateBack));
	}
	else if (name == "Options")
	{
		success = AddRuntimeRectangle(*screen, 0, 0, 1136, 640, 0x0C1420FAu)
			&& AddRuntimeRectangle(*screen, 218, 62, 700, 500, 0x18283BF2u,
				false, 0x35536FFFu, 2.0f)
			&& AddRuntimeText(*screen, 0, 86, 1136, 58, "选项",
				38.0f, 0xFFFFFFFFu, 1, 1, true)
			&& AddRuntimeButton(*screen, 250, 174, 300, 58, "图形与显示",
				static_cast<uint32_t>(ERuntimeAction::Navigate), "GraphicsOptions")
			&& AddRuntimeButton(*screen, 586, 174, 300, 58, "声音",
				static_cast<uint32_t>(ERuntimeAction::Navigate), "SoundOptions")
			&& AddRuntimeButton(*screen, 250, 250, 300, 58, "鼠标与控制器",
				static_cast<uint32_t>(ERuntimeAction::Navigate), "ControlOptions")
			&& AddRuntimeButton(*screen, 586, 250, 300, 58, "手柄布局",
				static_cast<uint32_t>(ERuntimeAction::Navigate), "GamepadLayout")
			&& AddRuntimeButton(*screen, 250, 326, 300, 58, "立体显示 / HMD",
				static_cast<uint32_t>(ERuntimeAction::Navigate), "StereoOptions")
			&& AddRuntimeButton(*screen, 586, 326, 300, 58, "玩家档案",
				static_cast<uint32_t>(ERuntimeAction::Navigate), "Profile")
			&& AddRuntimeButton(*screen, 418, 442, 300, 54, "返回",
				static_cast<uint32_t>(ERuntimeAction::NavigateBack));
	}
	else if (name == "GraphicsOptions")
	{
		char status[256];
		std::snprintf(status, sizeof(status),
			"当前：%d x %d    %s    图形质量 %d",
			ReadCVarInt("r_Width", 0), ReadCVarInt("r_Height", 0),
			ReadCVarInt("r_Fullscreen", 0) != 0 ? "全屏" : "窗口",
			ReadCVarInt("sys_spec", 0));
		success = AddRuntimeRectangle(*screen, 0, 0, 1136, 640, 0x0C1420FAu)
			&& AddRuntimeText(*screen, 0, 42, 1136, 56, "图形与显示",
				36.0f, 0xFFFFFFFFu, 1, 1, true)
			&& AddRuntimeText(*screen, 0, 100, 1136, 38, status,
				20.0f, 0xBCE5F2FFu, 1, 1, false)
			&& AddRuntimeText(*screen, 150, 158, 836, 30, "图形质量",
				20.0f, 0xFFFFFFFFu, 1, 1, true)
			&& AddRuntimeButton(*screen, 150, 198, 190, 50, "低",
				static_cast<uint32_t>(ERuntimeAction::ExecuteNumberCommand),
				"Settings.SetGraphicsQuality", false, nullptr,
				Field::GraphicsQuality, 1.0)
			&& AddRuntimeButton(*screen, 365, 198, 190, 50, "中",
				static_cast<uint32_t>(ERuntimeAction::ExecuteNumberCommand),
				"Settings.SetGraphicsQuality", false, nullptr,
				Field::GraphicsQuality, 2.0)
			&& AddRuntimeButton(*screen, 580, 198, 190, 50, "高",
				static_cast<uint32_t>(ERuntimeAction::ExecuteNumberCommand),
				"Settings.SetGraphicsQuality", false, nullptr,
				Field::GraphicsQuality, 3.0)
			&& AddRuntimeButton(*screen, 795, 198, 190, 50, "非常高",
				static_cast<uint32_t>(ERuntimeAction::ExecuteNumberCommand),
				"Settings.SetGraphicsQuality", false, nullptr,
				Field::GraphicsQuality, 4.0)
			&& AddRuntimeText(*screen, 150, 278, 836, 30, "分辨率与显示模式",
				20.0f, 0xFFFFFFFFu, 1, 1, true)
			&& AddRuntimeButton(*screen, 150, 318, 190, 50, "1280 x 720",
				static_cast<uint32_t>(ERuntimeAction::SetResolution), "1280x720")
			&& AddRuntimeButton(*screen, 365, 318, 190, 50, "1920 x 1080",
				static_cast<uint32_t>(ERuntimeAction::SetResolution), "1920x1080")
			&& AddRuntimeButton(*screen, 580, 318, 190, 50, "窗口模式",
				static_cast<uint32_t>(ERuntimeAction::ExecuteBooleanCommand),
				"Settings.SetFullscreen", false, nullptr, Field::Fullscreen, 0.0)
			&& AddRuntimeButton(*screen, 795, 318, 190, 50, "全屏模式",
				static_cast<uint32_t>(ERuntimeAction::ExecuteBooleanCommand),
				"Settings.SetFullscreen", false, nullptr, Field::Fullscreen, 1.0)
			&& AddRuntimeText(*screen, 0, 396, 1136, 36,
				"部分图形设置在重新载入关卡后完全生效", 17.0f,
				0xAAB8C7FFu, 1, 1, false)
			&& AddRuntimeButton(*screen, 418, 500, 300, 54, "返回选项",
				static_cast<uint32_t>(ERuntimeAction::NavigateBack));
	}
	else if (name == "SoundOptions")
	{
		success = AddRuntimeRectangle(*screen, 0, 0, 1136, 640, 0x0C1420FAu)
			&& AddRuntimeText(*screen, 0, 48, 1136, 56, "声音",
				36.0f, 0xFFFFFFFFu, 1, 1, true)
			&& AddRuntimeText(*screen, 118, 138, 900, 34,
				"音乐音量", 21.0f, 0xFFFFFFFFu, 0, 1, true)
			&& AddRuntimeButton(*screen, 330, 128, 180, 50, "静音",
				static_cast<uint32_t>(ERuntimeAction::ExecuteNumberCommand),
				"Settings.SetSound", false, nullptr, Field::MusicVolume, 0.0)
			&& AddRuntimeButton(*screen, 530, 128, 180, 50, "50%",
				static_cast<uint32_t>(ERuntimeAction::ExecuteNumberCommand),
				"Settings.SetSound", false, nullptr, Field::MusicVolume, 0.5)
			&& AddRuntimeButton(*screen, 730, 128, 180, 50, "100%",
				static_cast<uint32_t>(ERuntimeAction::ExecuteNumberCommand),
				"Settings.SetSound", false, nullptr, Field::MusicVolume, 1.0)
			&& AddRuntimeText(*screen, 118, 238, 900, 34,
				"音效音量", 21.0f, 0xFFFFFFFFu, 0, 1, true)
			&& AddRuntimeButton(*screen, 330, 228, 180, 50, "静音",
				static_cast<uint32_t>(ERuntimeAction::ExecuteNumberCommand),
				"Settings.SetSound", false, nullptr, Field::SfxVolume, 0.0)
			&& AddRuntimeButton(*screen, 530, 228, 180, 50, "50%",
				static_cast<uint32_t>(ERuntimeAction::ExecuteNumberCommand),
				"Settings.SetSound", false, nullptr, Field::SfxVolume, 0.5)
			&& AddRuntimeButton(*screen, 730, 228, 180, 50, "100%",
				static_cast<uint32_t>(ERuntimeAction::ExecuteNumberCommand),
				"Settings.SetSound", false, nullptr, Field::SfxVolume, 1.0)
			&& AddRuntimeText(*screen, 118, 338, 900, 34,
				"视频音量", 21.0f, 0xFFFFFFFFu, 0, 1, true)
			&& AddRuntimeButton(*screen, 330, 328, 180, 50, "静音",
				static_cast<uint32_t>(ERuntimeAction::ExecuteNumberCommand),
				"Settings.SetSound", false, nullptr, Field::VideoVolume, 0.0)
			&& AddRuntimeButton(*screen, 530, 328, 180, 50, "50%",
				static_cast<uint32_t>(ERuntimeAction::ExecuteNumberCommand),
				"Settings.SetSound", false, nullptr, Field::VideoVolume, 0.5)
			&& AddRuntimeButton(*screen, 730, 328, 180, 50, "100%",
				static_cast<uint32_t>(ERuntimeAction::ExecuteNumberCommand),
				"Settings.SetSound", false, nullptr, Field::VideoVolume, 1.0)
			&& AddRuntimeButton(*screen, 418, 500, 300, 54, "返回选项",
				static_cast<uint32_t>(ERuntimeAction::NavigateBack));
	}
	else if (name == "ControlOptions")
	{
		char status[256];
		std::snprintf(status, sizeof(status),
			"当前灵敏度 %.2f    鼠标反转 %s    控制器反转 %s",
			ReadCVarFloat("cl_sensitivity", 1.0f),
			ReadCVarInt("cl_invertMouse", 0) != 0 ? "开" : "关",
			ReadCVarInt("cl_invertController", 0) != 0 ? "开" : "关");
		success = AddRuntimeRectangle(*screen, 0, 0, 1136, 640, 0x0C1420FAu)
			&& AddRuntimeText(*screen, 0, 48, 1136, 56, "鼠标与控制器",
				36.0f, 0xFFFFFFFFu, 1, 1, true)
			&& AddRuntimeText(*screen, 0, 108, 1136, 34, status,
				19.0f, 0xBCE5F2FFu, 1, 1, false)
			&& AddRuntimeText(*screen, 120, 184, 230, 40, "视角灵敏度",
				21.0f, 0xFFFFFFFFu, 0, 1, true)
			&& AddRuntimeButton(*screen, 350, 178, 180, 50, "低",
				static_cast<uint32_t>(ERuntimeAction::ExecuteNumberCommand),
				"Settings.SetGame", false, nullptr, Field::Sensitivity, 0.75)
			&& AddRuntimeButton(*screen, 550, 178, 180, 50, "中",
				static_cast<uint32_t>(ERuntimeAction::ExecuteNumberCommand),
				"Settings.SetGame", false, nullptr, Field::Sensitivity, 1.5)
			&& AddRuntimeButton(*screen, 750, 178, 180, 50, "高",
				static_cast<uint32_t>(ERuntimeAction::ExecuteNumberCommand),
				"Settings.SetGame", false, nullptr, Field::Sensitivity, 3.0)
			&& AddRuntimeText(*screen, 120, 284, 230, 40, "鼠标 Y 轴反转",
				21.0f, 0xFFFFFFFFu, 0, 1, true)
			&& AddRuntimeButton(*screen, 350, 278, 280, 50, "关闭反转",
				static_cast<uint32_t>(ERuntimeAction::ExecuteBooleanCommand),
				"Settings.SetGame", false, nullptr, Field::InvertMouse, 0.0)
			&& AddRuntimeButton(*screen, 650, 278, 280, 50, "开启反转",
				static_cast<uint32_t>(ERuntimeAction::ExecuteBooleanCommand),
				"Settings.SetGame", false, nullptr, Field::InvertMouse, 1.0)
			&& AddRuntimeText(*screen, 120, 384, 230, 40, "控制器 Y 轴反转",
				21.0f, 0xFFFFFFFFu, 0, 1, true)
			&& AddRuntimeButton(*screen, 350, 378, 280, 50, "关闭反转",
				static_cast<uint32_t>(ERuntimeAction::ExecuteBooleanCommand),
				"Settings.SetGame", false, nullptr, Field::InvertController, 0.0)
			&& AddRuntimeButton(*screen, 650, 378, 280, 50, "开启反转",
				static_cast<uint32_t>(ERuntimeAction::ExecuteBooleanCommand),
				"Settings.SetGame", false, nullptr, Field::InvertController, 1.0)
			&& AddRuntimeButton(*screen, 418, 500, 300, 54, "返回选项",
				static_cast<uint32_t>(ERuntimeAction::NavigateBack));
	}
	else if (name == "GamepadLayout")
	{
		char status[192];
		std::snprintf(status, sizeof(status), "控制器 Y 轴反转：%s",
			ReadCVarInt("cl_invertController", 0) != 0 ? "开启" : "关闭");
		success = AddRuntimeRectangle(*screen, 0, 0, 1136, 640, 0x0C1420FAu)
			&& AddRuntimeText(*screen, 0, 40, 1136, 56, "手柄布局",
				36.0f, 0xFFFFFFFFu, 1, 1, true)
			&& AddRuntimeRectangle(*screen, 158, 124, 820, 310, 0x18283BF2u,
				false, 0x35536FFFu, 2.0f)
			&& AddRuntimeText(*screen, 190, 148, 756, 220,
				"左摇杆    移动                右摇杆    观察\n"
				"LT          瞄准                RT          射击\n"
				"LB / RB     投掷物 / 武器附件   A           跳跃\n"
				"B           蹲伏                X           使用 / 换弹\n"
				"Y           切换武器            Start       暂停菜单",
				21.0f, 0xDCE7EFFFu, 0, 1, false)
			&& AddRuntimeText(*screen, 190, 372, 756, 34, status,
				19.0f, 0x9CC7D8FFu, 1, 1, false)
			&& AddRuntimeButton(*screen, 258, 452, 280, 50, "关闭控制器反转",
				static_cast<uint32_t>(ERuntimeAction::ExecuteBooleanCommand),
				"Settings.SetGame", false, nullptr, Field::InvertController, 0.0)
			&& AddRuntimeButton(*screen, 598, 452, 280, 50, "开启控制器反转",
				static_cast<uint32_t>(ERuntimeAction::ExecuteBooleanCommand),
				"Settings.SetGame", false, nullptr, Field::InvertController, 1.0)
			&& AddRuntimeButton(*screen, 418, 532, 300, 54, "返回",
				static_cast<uint32_t>(ERuntimeAction::NavigateBack));
	}
	else if (name == "StereoOptions")
	{
		char status[192];
		std::snprintf(status, sizeof(status), "当前立体输出模式：%d",
			ReadCVarInt("r_StereoOutput", 0));
		success = AddRuntimeRectangle(*screen, 0, 0, 1136, 640, 0x0C1420FAu)
			&& AddRuntimeText(*screen, 0, 48, 1136, 56, "立体显示 / HMD",
				36.0f, 0xFFFFFFFFu, 1, 1, true)
			&& AddRuntimeText(*screen, 0, 112, 1136, 36, status,
				20.0f, 0xBCE5F2FFu, 1, 1, false)
			&& AddRuntimeRectangle(*screen, 188, 174, 760, 190, 0x18283BF2u,
				false, 0x35536FFFu, 2.0f)
			&& AddRuntimeText(*screen, 220, 198, 696, 70,
				"选择渲染输出设备。HMD 模式会通知 GameSDK StereoFramework，\n"
				"实际可用模式取决于当前渲染器和已连接设备。",
				20.0f, 0xDCE7EFFFu, 1, 1, false)
			&& AddRuntimeButton(*screen, 220, 292, 210, 52, "关闭立体显示",
				static_cast<uint32_t>(ERuntimeAction::ExecuteNumberCommand),
				"Settings.SetStereoOutput", false, nullptr, Field::Mode, 0.0)
			&& AddRuntimeButton(*screen, 463, 292, 210, 52, "标准 3D 输出",
				static_cast<uint32_t>(ERuntimeAction::ExecuteNumberCommand),
				"Settings.SetStereoOutput", false, nullptr, Field::Mode, 1.0)
			&& AddRuntimeButton(*screen, 706, 292, 210, 52, "HMD 输出",
				static_cast<uint32_t>(ERuntimeAction::ExecuteNumberCommand),
				"Settings.SetStereoOutput", false, nullptr, Field::Mode, 7.0)
			&& AddRuntimeButton(*screen, 418, 500, 300, 54, "返回选项",
				static_cast<uint32_t>(ERuntimeAction::NavigateBack));
	}
	else if (name == "Profile")
	{
		success = AddRuntimeRectangle(*screen, 0, 0, 1136, 640, 0x0C1420FAu)
			&& AddRuntimeText(*screen, 0, 52, 1136, 56, "玩家档案与统计",
				36.0f, 0xFFFFFFFFu, 1, 1, true)
			&& AddRuntimeRectangle(*screen, 228, 130, 680, 330, 0x18283BF2u,
				false, 0x35536FFFu, 2.0f)
			&& AddRuntimeText(*screen, 270, 158, 596, 44,
				"当前档案：本地玩家", 25.0f, 0xFFFFFFFFu, 0, 1, true)
			&& AddRuntimeText(*screen, 270, 204, 596, 96,
				"战役进度：由存档系统维护\n多人统计：可从在线服务读取\n成就与排行榜：使用 GameSDK Lobby 后端",
				20.0f, 0xC8D6E1FFu, 0, 1, false)
			&& AddRuntimeButton(*screen, 270, 306, 280, 50, "设置玩家名：Player",
				static_cast<uint32_t>(ERuntimeAction::ExecuteTextCommand),
				"Multiplayer.SetPlayerName", false, nullptr, Field::Value, 0.0, "Player")
			&& AddRuntimeButton(*screen, 586, 306, 280, 50, "设置玩家名：GameSDK",
				static_cast<uint32_t>(ERuntimeAction::ExecuteTextCommand),
				"Multiplayer.SetPlayerName", false, nullptr, Field::Value, 0.0, "GameSDK")
			&& AddRuntimeButton(*screen, 270, 374, 280, 50, "读取玩家统计",
				static_cast<uint32_t>(ERuntimeAction::ExecuteCommand),
				"Lobby.GetUserStats")
			&& AddRuntimeButton(*screen, 586, 374, 280, 50, "打开排行榜",
				static_cast<uint32_t>(ERuntimeAction::Navigate), "Leaderboard")
			&& AddRuntimeButton(*screen, 418, 510, 300, 54, "返回",
				static_cast<uint32_t>(ERuntimeAction::NavigateBack));
	}
	else if (name == "UserStats")
	{
		success = AddRuntimeRectangle(*screen, 0, 0, 1136, 640, 0x0C1420FAu)
			&& AddRuntimeText(*screen, 0, 48, 1136, 56, "用户统计",
				36.0f, 0xFFFFFFFFu, 1, 1, true)
			&& AddRuntimeRectangle(*screen, 198, 132, 740, 300, 0x18283BF2u,
				false, 0x35536FFFu, 2.0f)
			&& AddRuntimeText(*screen, 230, 158, 170, 38, "项目",
				21.0f, 0xFFFFFFFFu, 0, 1, true)
			&& AddRuntimeText(*screen, 455, 158, 190, 38, "当前值",
				21.0f, 0xFFFFFFFFu, 1, 1, true)
			&& AddRuntimeText(*screen, 690, 158, 190, 38, "最佳值",
				21.0f, 0xFFFFFFFFu, 1, 1, true);
		const char* const statNames[] = { "击杀", "死亡", "胜利", "游戏时间" };
		for (size_t index = 0; success && index < CRY_ARRAY_COUNT(statNames); ++index)
		{
			const float y = 208.0f + static_cast<float>(index) * 34.0f;
			success = AddRuntimeText(*screen, 230, y, 170, 30, statNames[index],
				19.0f, 0xC8D6E1FFu, 0, 1, true)
				&& AddRuntimeText(*screen, 455, y, 190, 30, "等待服务",
					19.0f, 0xC8D6E1FFu, 1, 1, true)
				&& AddRuntimeText(*screen, 690, y, 190, 30, "等待服务",
					19.0f, 0xC8D6E1FFu, 1, 1, true);
		}
		success = success
			&& AddRuntimeButton(*screen, 230, 362, 210, 48, "读取用户统计",
				static_cast<uint32_t>(ERuntimeAction::ExecuteCommand), "Lobby.GetUserStats")
			&& AddRuntimeButton(*screen, 463, 362, 210, 48, "刷新在线玩家",
				static_cast<uint32_t>(ERuntimeAction::ExecuteCommand), "Multiplayer.GetPlayers")
			&& AddRuntimeButton(*screen, 696, 362, 210, 48, "更新比赛分数",
				static_cast<uint32_t>(ERuntimeAction::ExecuteCommand),
				"Multiplayer.RequestUpdatedScores")
			&& AddRuntimeButton(*screen, 418, 500, 300, 54, "返回",
				static_cast<uint32_t>(ERuntimeAction::NavigateBack));
	}
	else if (name == "WeaponCustomization")
	{
		char status[192];
		std::snprintf(status, sizeof(status), "当前允许武器定制：%s",
			ReadCVarInt("g_allowWeaponCustomisation", 1) != 0 ? "是" : "否");
		success = AddRuntimeRectangle(*screen, 0, 0, 1136, 640, 0x0C1420FAu)
			&& AddRuntimeText(*screen, 0, 48, 1136, 56, "武器定制",
				36.0f, 0xFFFFFFFFu, 1, 1, true)
			&& AddRuntimeRectangle(*screen, 198, 138, 740, 286, 0x18283BF2u,
				false, 0x35536FFFu, 2.0f)
			&& AddRuntimeText(*screen, 230, 166, 676, 38, status,
				21.0f, 0xBCE5F2FFu, 1, 1, true)
			&& AddRuntimeText(*screen, 230, 220, 676, 90,
				"武器槽：主武器 / 副武器\n附件槽：瞄具 / 枪管 / 下挂 / 弹匣\n可用附件由当前玩家、武器和 FlowGraph 查询结果决定。",
				20.0f, 0xDCE7EFFFu, 0, 1, false)
			&& AddRuntimeButton(*screen, 270, 336, 280, 52, "禁用武器定制",
				static_cast<uint32_t>(ERuntimeAction::ExecuteBooleanCommand),
				"Settings.SetWeaponCustomization", false, nullptr, Field::Enabled, 0.0)
			&& AddRuntimeButton(*screen, 586, 336, 280, 52, "启用武器定制",
				static_cast<uint32_t>(ERuntimeAction::ExecuteBooleanCommand),
				"Settings.SetWeaponCustomization", false, nullptr, Field::Enabled, 1.0)
			&& AddRuntimeText(*screen, 230, 438, 676, 48,
				"装备与附件变更需要进入关卡并持有支持定制的武器。",
				17.0f, 0xAAB8C7FFu, 1, 1, false)
			&& AddRuntimeButton(*screen, 418, 510, 300, 54, "返回",
				static_cast<uint32_t>(ERuntimeAction::NavigateBack));
	}
	else if (name == "Leaderboard")
	{
		success = AddRuntimeRectangle(*screen, 0, 0, 1136, 640, 0x0C1420FAu)
			&& AddRuntimeText(*screen, 0, 52, 1136, 56, "排行榜",
				36.0f, 0xFFFFFFFFu, 1, 1, true)
			&& AddRuntimeRectangle(*screen, 218, 142, 700, 250, 0x18283BF2u,
				false, 0x35536FFFu, 2.0f)
			&& AddRuntimeText(*screen, 250, 170, 636, 40,
				"名次        玩家        击杀        死亡", 22.0f,
				0xFFFFFFFFu, 1, 1, true)
			&& AddRuntimeText(*screen, 250, 224, 636, 90,
				"等待在线排行榜数据...\n若离线运行，可继续使用单人游戏和本地存档。",
				19.0f, 0xC8D6E1FFu, 1, 1, false)
			&& AddRuntimeButton(*screen, 438, 330, 260, 50, "刷新前 20 名",
				static_cast<uint32_t>(ERuntimeAction::ReadLeaderboard))
			&& AddRuntimeButton(*screen, 418, 500, 300, 54, "返回",
				static_cast<uint32_t>(ERuntimeAction::NavigateBack));
	}
	else if (name == "Credits")
	{
		success = AddRuntimeRectangle(*screen, 0, 0, 1136, 640, 0x0C1420FAu)
			&& AddRuntimeText(*screen, 0, 62, 1136, 56, "制作人员",
				36.0f, 0xFFFFFFFFu, 1, 1, true)
			&& AddRuntimeText(*screen, 218, 148, 700, 260,
				"CRYENGINE GameSDK Sample\n\n引擎与示例：CRYENGINE 团队及贡献者\n界面运行时：FairyGUI C++ for CRYENGINE",
				22.0f, 0xDCE7EFFFu, 1, 1, false)
			&& AddRuntimeButton(*screen, 418, 500, 300, 54, "返回主菜单",
				static_cast<uint32_t>(ERuntimeAction::NavigateBack));
	}
	else if (name == "InGameMenu")
	{
		success = AddRuntimeRectangle(*screen, 0, 0, 1136, 640, 0x05090FB8u, true)
			&& AddRuntimeRectangle(*screen, 248, 54, 640, 530, 0x172639F8u,
				false, 0x4F718FFFu, 2.0f)
			&& AddRuntimeText(*screen, 0, 78, 1136, 55, "游戏暂停",
				38.0f, 0xFFFFFFFFu, 1, 1, true)
			&& AddRuntimeButton(*screen, 268, 164, 280, 54, "继续游戏",
				static_cast<uint32_t>(ERuntimeAction::ResumeGame))
			&& AddRuntimeButton(*screen, 588, 164, 280, 54, "保存游戏",
				static_cast<uint32_t>(ERuntimeAction::ExecuteBooleanCommand),
				"Game.Save", false, nullptr, Field::Resume, 1.0)
			&& AddRuntimeButton(*screen, 268, 238, 280, 54, "载入游戏",
				static_cast<uint32_t>(ERuntimeAction::ExecuteBooleanCommand),
				"Game.Load", false, nullptr, Field::Resume, 1.0)
			&& AddRuntimeButton(*screen, 588, 238, 280, 54, "重新开始关卡",
				static_cast<uint32_t>(ERuntimeAction::ReloadLevel))
			&& AddRuntimeButton(*screen, 268, 312, 280, 54, "选项",
				static_cast<uint32_t>(ERuntimeAction::Navigate), "Options")
			&& AddRuntimeButton(*screen, 588, 312, 280, 54, "返回主菜单",
				static_cast<uint32_t>(ERuntimeAction::ReturnToFrontEnd))
			&& AddRuntimeButton(*screen, 428, 404, 280, 54, "退出游戏",
				static_cast<uint32_t>(ERuntimeAction::ExitGame));
	}
	else if (name == "Hud")
	{
		// The crosshair is a runtime HUD element, but its shape and motion are
		// driven by the selected weapon's authored fire-mode parameters.
		success = CreateRuntimeCrosshair(*screen);
	}
	else
	{
		return false;
	}

	if (!success)
	{
		m_runtimeScreens.emplace(name, std::move(screen));
		HideRuntimeScreen(name);
		return false;
	}
	const Cry::FairyGUI::SFairyGuiRuntimeStats stats = pRuntime->GetRuntimeStats();
	CryLogAlways("[GameUI] Runtime screen '%s' created (%u objects, runtime objects=%u)",
		name.c_str(), static_cast<uint32_t>(screen->objects.size()), stats.liveObjectCount);
	m_runtimeScreens.emplace(name, std::move(screen));
	UpdateHardwareMouseVisibility();
	return true;
}

void CGameUIService::HideRuntimeScreen(const std::string& name)
{
	auto existing = m_runtimeScreens.find(name);
	if (existing == m_runtimeScreens.end())
		return;
	if (Cry::FairyGUI::IFairyGuiSystem* const pRuntime = GetRuntime())
	{
		for (const std::unique_ptr<SRuntimeButton>& button : existing->second->buttons)
		{
			if (button && button->listener.IsValid())
			{
				if (Cry::FairyGUI::IFairyGuiObject* const pObject =
					pRuntime->ResolveObject(button->object))
				{
					pObject->RemoveEventListener(button->listener);
				}
			}
		}
		for (auto object = existing->second->objects.rbegin();
			object != existing->second->objects.rend(); ++object)
		{
			if (Cry::FairyGUI::IFairyGuiObject* const pObject = pRuntime->ResolveObject(*object))
				pObject->Dispose();
		}
	}
	if (name == "Hud")
		ResetRuntimeCrosshairHandles();
	m_runtimeScreens.erase(existing);
	UpdateHardwareMouseVisibility();
}

bool CGameUIService::CreateRuntimeCrosshair(SRuntimeScreen& screen)
{
	if (!m_crosshair)
		m_crosshair.reset(new SCrosshairRuntimeState());

	ResetRuntimeCrosshairHandles();
	SCrosshairRuntimeState& state = *m_crosshair;
	state.pWeapon = nullptr;
	state.crosshairType = eHCH_Normal;
	state.forcedCrosshairType = -1;
	state.forceOff = false;
	state.visible = true;
	state.alpha = 1.0f;
	state.fadeStartAlpha = 1.0f;
	state.fadeTargetAlpha = 1.0f;
	state.fadeDelay = 0.0f;
	state.fadeDuration = 0.0f;
	state.fadeElapsed = 0.0f;
	state.shotKick = 0.0f;
	state.displayedSpread = 0.0f;
	state.hitFlash = 0.0f;

	bool success = true;
	for (Cry::FairyGUI::SFairyGuiObjectHandle& arm : state.primaryArms)
	{
		success = success && AddRuntimeRectangle(screen, 0.0f, 0.0f, 1.0f, 1.0f,
			0xD7F6FFFFu, false, 0x00000000u, 0.0f, &arm);
	}
	for (Cry::FairyGUI::SFairyGuiObjectHandle& arm : state.alternateArms)
	{
		success = success && AddRuntimeRectangle(screen, 0.0f, 0.0f, 1.0f, 1.0f,
			0xD7F6FFFFu, false, 0x00000000u, 0.0f, &arm);
	}
	success = success && AddRuntimeRectangle(screen, 0.0f, 0.0f, 1.0f, 1.0f,
		0xD7F6FFFFu, false, 0x00000000u, 0.0f, &state.centerDot);
	for (Cry::FairyGUI::SFairyGuiObjectHandle& arm : state.hitArms)
	{
		success = success && AddRuntimeRectangle(screen, 0.0f, 0.0f, 1.0f, 1.0f,
			0xFF6555FFu, false, 0x00000000u, 0.0f, &arm);
	}
	return success;
}

void CGameUIService::ResetRuntimeCrosshairHandles()
{
	if (!m_crosshair)
		return;
	for (Cry::FairyGUI::SFairyGuiObjectHandle& arm : m_crosshair->primaryArms)
		arm.Reset();
	for (Cry::FairyGUI::SFairyGuiObjectHandle& arm : m_crosshair->alternateArms)
		arm.Reset();
	for (Cry::FairyGUI::SFairyGuiObjectHandle& arm : m_crosshair->hitArms)
		arm.Reset();
	m_crosshair->centerDot.Reset();
	m_crosshair->pWeapon = nullptr;
	m_crosshair->displayedSpread = 0.0f;
}

void CGameUIService::UpdateRuntimeCrosshair(float frameTime)
{
	if (!m_crosshair || m_runtimeScreens.find("Hud") == m_runtimeScreens.end())
		return;
	Cry::FairyGUI::IFairyGuiSystem* const pRuntime = GetRuntime();
	if (pRuntime == nullptr)
		return;

	SCrosshairRuntimeState& state = *m_crosshair;
	IWeapon* const pWeapon = GetClientWeapon();
	if (state.pWeapon != pWeapon)
	{
		state.pWeapon = pWeapon;
		state.forcedCrosshairType = -1;
		state.forceOff = false;
		state.visible = true;
		state.alpha = 1.0f;
		state.fadeStartAlpha = 1.0f;
		state.fadeTargetAlpha = 1.0f;
		state.fadeDelay = 0.0f;
		state.fadeDuration = 0.0f;
		state.fadeElapsed = 0.0f;
		state.shotKick = 0.0f;
		state.displayedSpread = GetCrosshairSpread(pWeapon) * 12.0f;
	}
	state.crosshairType = GetConfiguredCrosshairType(pWeapon);

	const float dt = std::max(0.0f, frameTime);
	if (state.fadeDelay > 0.0f || state.fadeDuration > 0.0f)
	{
		state.fadeElapsed += dt;
		if (state.fadeElapsed >= state.fadeDelay)
		{
			const float fadeTime = state.fadeElapsed - state.fadeDelay;
			const float amount = state.fadeDuration > 0.0001f
				? ClampUnit(fadeTime / state.fadeDuration) : 1.0f;
			state.alpha = state.fadeStartAlpha
				+ (state.fadeTargetAlpha - state.fadeStartAlpha) * amount;
			if (amount >= 1.0f)
			{
				state.fadeDelay = 0.0f;
				state.fadeDuration = 0.0f;
				state.fadeElapsed = 0.0f;
			}
		}
	}
	state.shotKick = std::max(0.0f, state.shotKick - dt * 36.0f);
	state.hitFlash = std::max(0.0f, state.hitFlash - dt * 4.0f);

	for (const Cry::FairyGUI::SFairyGuiObjectHandle arm : state.primaryArms)
		ConfigureCrosshairBar(*pRuntime, arm, 0, 0, 1, 1, 0, false, 0);
	for (const Cry::FairyGUI::SFairyGuiObjectHandle arm : state.alternateArms)
		ConfigureCrosshairBar(*pRuntime, arm, 0, 0, 1, 1, 0, false, 0);
	ConfigureCrosshairBar(*pRuntime, state.centerDot, 0, 0, 1, 1, 0, false, 0);
	for (const Cry::FairyGUI::SFairyGuiObjectHandle arm : state.hitArms)
		ConfigureCrosshairBar(*pRuntime, arm, 0, 0, 1, 1, 0, false, 0);

	const int crosshairType = state.forcedCrosshairType >= 0
		? state.forcedCrosshairType : state.crosshairType;
	const float alpha = state.visible && !state.forceOff && pWeapon != nullptr
		&& crosshairType != eHCH_None ? ClampUnit(state.alpha) : 0.0f;
	if (alpha <= 0.001f)
		return;

	constexpr float centerX = 568.0f;
	constexpr float centerY = 320.0f;
	const float targetSpread = GetCrosshairSpread(pWeapon) * 12.0f + state.shotKick;
	// Weapon accuracy can change abruptly for each networked shot. Present that
	// value with a stable HUD interpolation: opening is deliberately slower,
	// while recovery remains responsive after the trigger is released.
	const float spreadRate = targetSpread > state.displayedSpread ? 18.0f : 42.0f;
	const float spreadDelta = targetSpread - state.displayedSpread;
	const float spreadStep = spreadRate * dt;
	if (std::fabs(spreadDelta) <= spreadStep)
		state.displayedSpread = targetSpread;
	else
		state.displayedSpread += spreadDelta > 0.0f ? spreadStep : -spreadStep;
	const float spread = state.displayedSpread;
	auto showAxis = [&](float gap, float length, float thickness)
	{
		ConfigureCrosshairBar(*pRuntime, state.primaryArms[0], centerX - gap - length * 0.5f,
			centerY, length, thickness, 0.0f, true, alpha);
		ConfigureCrosshairBar(*pRuntime, state.primaryArms[1], centerX + gap + length * 0.5f,
			centerY, length, thickness, 0.0f, true, alpha);
		ConfigureCrosshairBar(*pRuntime, state.primaryArms[2], centerX,
			centerY - gap - length * 0.5f, length, thickness, 90.0f, true, alpha);
		ConfigureCrosshairBar(*pRuntime, state.primaryArms[3], centerX,
			centerY + gap + length * 0.5f, length, thickness, 90.0f, true, alpha);
	};
	auto showDiagonal = [&](float gap, float length, float thickness)
	{
		const float offset = gap * 0.70710678f;
		ConfigureCrosshairBar(*pRuntime, state.alternateArms[0], centerX - offset,
			centerY - offset, length, thickness, 45.0f, true, alpha);
		ConfigureCrosshairBar(*pRuntime, state.alternateArms[1], centerX + offset,
			centerY - offset, length, thickness, -45.0f, true, alpha);
		ConfigureCrosshairBar(*pRuntime, state.alternateArms[2], centerX + offset,
			centerY + offset, length, thickness, 45.0f, true, alpha);
		ConfigureCrosshairBar(*pRuntime, state.alternateArms[3], centerX - offset,
			centerY + offset, length, thickness, -45.0f, true, alpha);
	};
	auto showDashedCircle = [&](float radius, float dashLength, float thickness)
	{
		constexpr float degreesToRadians = 3.14159265358979323846f / 180.0f;
		for (size_t i = 0; i < 8; ++i)
		{
			const float angleDegrees = static_cast<float>(i) * 45.0f;
			const float angleRadians = angleDegrees * degreesToRadians;
			const Cry::FairyGUI::SFairyGuiObjectHandle handle = i < 4
				? state.primaryArms[i] : state.alternateArms[i - 4];
			ConfigureCrosshairBar(*pRuntime, handle,
				centerX + std::cos(angleRadians) * radius,
				centerY + std::sin(angleRadians) * radius,
				dashLength, thickness, angleDegrees + 90.0f, true, alpha);
		}
	};

	const char* const pWeaponClass = GetClientWeaponClassName();
	const bool isShotgun = std::strcmp(pWeaponClass, "Shotgun") == 0;

	switch (crosshairType)
	{
	case eHCH_Shotgun:
		showDashedCircle(19.0f + spread, 7.0f, 1.25f);
		break;
	case eHCH_LTAG:
		showAxis(15.0f + spread * 0.65f, 18.0f, 1.25f);
		showDiagonal(8.0f + spread * 0.35f, 7.0f, 1.0f);
		ConfigureCrosshairBar(*pRuntime, state.centerDot, centerX, centerY,
			2.5f, 2.5f, 0.0f, true, alpha);
		break;
	case eHCH_Gaus:
		showDiagonal(7.0f + spread * 0.5f, 17.0f, 1.25f);
		ConfigureCrosshairBar(*pRuntime, state.centerDot, centerX, centerY,
			3.0f, 3.0f, 45.0f, true, alpha);
		break;
	case eHCH_Normal:
	default:
		// Most GameSDK rifles and pistols use the normal XML crosshair type and
		// share the original fine cross. Only shotguns use the segmented circle.
		if (isShotgun)
			showDashedCircle(19.0f + spread, 7.0f, 1.25f);
		else
			showAxis(7.0f + spread * 0.5f, 8.0f, 1.0f);
		break;
	}

	if (state.hitFlash > 0.001f)
	{
		const float hitAlpha = alpha * ClampUnit(state.hitFlash);
		constexpr float hitOffset = 9.0f;
		constexpr float hitLength = 9.0f;
		ConfigureCrosshairBar(*pRuntime, state.hitArms[0], centerX - hitOffset,
			centerY - hitOffset, hitLength, 1.25f, 45.0f, true, hitAlpha);
		ConfigureCrosshairBar(*pRuntime, state.hitArms[1], centerX + hitOffset,
			centerY - hitOffset, hitLength, 1.25f, -45.0f, true, hitAlpha);
		ConfigureCrosshairBar(*pRuntime, state.hitArms[2], centerX + hitOffset,
			centerY + hitOffset, hitLength, 1.25f, 45.0f, true, hitAlpha);
		ConfigureCrosshairBar(*pRuntime, state.hitArms[3], centerX - hitOffset,
			centerY + hitOffset, hitLength, 1.25f, -45.0f, true, hitAlpha);
	}
}

void CGameUIService::RegisterHudEvents()
{
	if (m_hudEventsRegistered)
		return;
	CHUDEventDispatcher::AddHUDEventListener(this, eHUDEvent_OnShoot);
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
	SCrosshairRuntimeState& state = *m_crosshair;
	switch (event.eventType)
	{
	case eHUDEvent_OnShoot:
		if (event.GetDataSize() > 0 && gEnv != nullptr && gEnv->pGameFramework != nullptr
			&& static_cast<EntityId>(event.GetData(0).GetInt())
				== gEnv->pGameFramework->GetClientActorId())
		{
			state.shotKick = std::max(state.shotKick, 10.0f);
		}
		break;
	case eHUDEvent_OnHitTarget:
		state.hitFlash = 1.0f;
		break;
	case eHUDEvent_OnItemSelected:
	case eHUDEvent_OnWeaponFireModeChanged:
		state.pWeapon = nullptr;
		state.forcedCrosshairType = -1;
		break;
	case eHUDEvent_OnFireModeChanged:
		state.pWeapon = event.GetDataSize() > 0
			? static_cast<IWeapon*>(const_cast<void*>(event.GetData(0).GetPtr())) : nullptr;
		state.forcedCrosshairType = -1;
		break;
	case eHUDEvent_ForceCrosshairType:
		if (event.GetDataSize() >= 2)
		{
			IWeapon* const pEventWeapon = static_cast<IWeapon*>(
				const_cast<void*>(event.GetData(0).GetPtr()));
			if (pEventWeapon == state.pWeapon || pEventWeapon == GetClientWeapon())
				state.forcedCrosshairType = event.GetData(1).GetInt();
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

void CGameUIService::HandleScreenEvent(
	Cry::FairyGUI::SFairyGuiBusinessEventType type,
	const Cry::FairyGUI::SFairyGuiBusinessEventField* pFields,
	uint32_t fieldCount)
{
	const std::string name = ReadScreenName(pFields, fieldCount);
	if (name.empty())
		return;
	if (type == Event::OpenScreen)
		ShowScreen(name);
	else if (type == Event::CloseScreen)
	{
		HideScreen(name);
		if (name == "InGameMenu")
		{
			HideRuntimeScreen("Options");
			HideRuntimeScreen("GraphicsOptions");
			HideRuntimeScreen("SoundOptions");
			HideRuntimeScreen("ControlOptions");
			HideRuntimeScreen("GamepadLayout");
			HideRuntimeScreen("StereoOptions");
			HideRuntimeScreen("Profile");
		}
	}
}

bool CGameUIService::Publish(Cry::FairyGUI::SFairyGuiBusinessEventType type,
	Cry::FairyGUI::SFairyGuiBusinessEventSchema schema,
	const Cry::FairyGUI::SFairyGuiBusinessEventField* pFields,
	uint32_t fieldCount,
	Cry::FairyGUI::SFairyGuiObjectHandle source)
{
	Cry::FairyGUI::IFairyGuiSystem* const pRuntime = GetRuntime();
	if (pRuntime == nullptr || !type.IsValid() || !schema.IsValid() ||
		(fieldCount != 0 && pFields == nullptr))
	{
		return false;
	}
	if (schema == Schema::Screen &&
		(type == Event::OpenScreen || type == Event::CloseScreen))
	{
		HandleScreenEvent(type, pFields, fieldCount);
	}

	Cry::FairyGUI::SFairyGuiBusinessEvent event;
	event.type = type;
	event.schema = schema;
	event.source = source;
	event.pFields = pFields;
	event.fieldCount = fieldCount;

	Cry::FairyGUI::SFairyGuiError error;
	if (!pRuntime->PublishBusinessEvent(event, nullptr, &error))
	{
		ReportFailure("PublishBusinessEvent", error);
		return false;
	}
	return true;
}

Cry::FairyGUI::SFairyGuiEventSubscriptionHandle CGameUIService::Subscribe(
	Cry::FairyGUI::SFairyGuiBusinessEventType type,
	Cry::FairyGUI::SFairyGuiBusinessEventSchema schema,
	Cry::FairyGUI::FairyGuiBusinessEventCallback callback,
	void* pUserData,
	int32_t priority,
	bool once)
{
	Cry::FairyGUI::IFairyGuiSystem* const pRuntime = GetRuntime();
	if (pRuntime == nullptr || !type.IsValid() || !schema.IsValid() || callback == nullptr)
		return {};

	return pRuntime->SubscribeBusinessEvent(type, schema, callback, pUserData, priority, once);
}

bool CGameUIService::Unsubscribe(Cry::FairyGUI::SFairyGuiEventSubscriptionHandle subscription)
{
	if (!subscription.IsValid())
		return false;

	if (Cry::FairyGUI::IFairyGuiSystem* const pRuntime = GetRuntime())
		return pRuntime->UnsubscribeBusinessEvent(subscription);
	return false;
}

void CGameUIService::Shutdown()
{
	UnregisterHudEvents();
	while (!m_runtimeScreens.empty())
	{
		HideRuntimeScreen(m_runtimeScreens.begin()->first);
	}
	while (!m_screens.empty())
	{
		HideScreen(m_screens.begin()->first);
	}
	SetHardwareMouseVisible(false);
	m_runtimeBackTargets.clear();
	m_deferredRuntimeActions.clear();
	for (size_t i = 0; i < m_packages.size(); ++i)
	{
		UnloadPackage(static_cast<EPackage>(i));
	}
}

std::unique_ptr<IGameUIService> CreateGameUIService(ISystem* pSystem, bool dedicatedServer)
{
	if (pSystem == nullptr || dedicatedServer)
	{
		return std::unique_ptr<IGameUIService>(new CNullGameUIService());
	}
	return std::unique_ptr<IGameUIService>(new CGameUIService(*pSystem));
}
}
