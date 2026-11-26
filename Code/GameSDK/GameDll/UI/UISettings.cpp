// Copyright 2011-2022 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "UISettings.h"
#include "UIManager.h"
#include "GameUI/IGameUIService.h"
#include "Game.h"
#include "ProfileOptions.h"

#include <ILevelSystem.h>
#include <CryAudio/IAudioSystem.h>
#include "ScreenResolution.h"

#define OPTION_MUSIC_VOLUME "MusicVolume"
#define OPTION_SFX_VOLUME   "SFXVolume"

static float g_music = 1.0f;
static float g_sfx = 1.0f;

namespace UISettingsMigration
{
using TField = Cry::FairyGUI::SFairyGuiBusinessEventField;
using TValue = Cry::FairyGUI::SFairyGuiBusinessValue;

GameUI::IGameUIService* GetService()
{
	return g_pGame != nullptr && g_pGame->GetUI() != nullptr
		? g_pGame->GetUI()->GetGameUIService() : nullptr;
}

TField Text(uint64_t id, const char* value)
{
	const char* const safeValue = value != nullptr ? value : "";
	return { id, TValue::Utf8(safeValue, static_cast<uint32_t>(strlen(safeValue))) };
}

TField Integer(uint64_t id, int64_t value)
{
	return { id, TValue::SignedInteger(value) };
}

TField Number(uint64_t id, double value)
{
	return { id, TValue::Number(value) };
}

TField Boolean(uint64_t id, bool value)
{
	return { id, TValue::Boolean(value) };
}

void Publish(const TField* pFields, uint32_t fieldCount)
{
	if (GameUI::IGameUIService* const pService = GetService())
		pService->Publish(GameUI::Event::SettingsChanged, GameUI::Schema::State, pFields, fieldCount);
}

const TValue* Find(const Cry::FairyGUI::SFairyGuiBusinessEvent& event, uint64_t id)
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
	const TValue* const pValue = Find(event, id);
	if (pValue == nullptr || pValue->type != Cry::FairyGUI::EFairyGuiBusinessValueType::Utf8
		|| pValue->pUtf8Value == nullptr)
		return string();
	return string(pValue->pUtf8Value, pValue->utf8Length);
}

int ReadInteger(const Cry::FairyGUI::SFairyGuiBusinessEvent& event, uint64_t id, int fallback = 0)
{
	const TValue* const pValue = Find(event, id);
	if (pValue == nullptr)
		return fallback;
	if (pValue->type == Cry::FairyGUI::EFairyGuiBusinessValueType::SignedInteger)
		return static_cast<int>(pValue->signedIntegerValue);
	if (pValue->type == Cry::FairyGUI::EFairyGuiBusinessValueType::UnsignedInteger)
		return static_cast<int>(pValue->unsignedIntegerValue);
	if (pValue->type == Cry::FairyGUI::EFairyGuiBusinessValueType::Number)
		return static_cast<int>(pValue->numberValue);
	return fallback;
}

double ReadNumber(const Cry::FairyGUI::SFairyGuiBusinessEvent& event, uint64_t id, double fallback = 0.0)
{
	const TValue* const pValue = Find(event, id);
	if (pValue == nullptr)
		return fallback;
	if (pValue->type == Cry::FairyGUI::EFairyGuiBusinessValueType::Number)
		return pValue->numberValue;
	if (pValue->type == Cry::FairyGUI::EFairyGuiBusinessValueType::SignedInteger)
		return static_cast<double>(pValue->signedIntegerValue);
	if (pValue->type == Cry::FairyGUI::EFairyGuiBusinessValueType::UnsignedInteger)
		return static_cast<double>(pValue->unsignedIntegerValue);
	return fallback;
}

bool ReadBoolean(const Cry::FairyGUI::SFairyGuiBusinessEvent& event, uint64_t id, bool fallback = false)
{
	const TValue* const pValue = Find(event, id);
	if (pValue == nullptr)
		return fallback;
	if (pValue->type == Cry::FairyGUI::EFairyGuiBusinessValueType::Boolean)
		return pValue->booleanValue;
	if (pValue->type == Cry::FairyGUI::EFairyGuiBusinessValueType::SignedInteger)
		return pValue->signedIntegerValue != 0;
	if (pValue->type == Cry::FairyGUI::EFairyGuiBusinessValueType::UnsignedInteger)
		return pValue->unsignedIntegerValue != 0;
	return fallback;
}
}

static void SetVolume(CryAudio::ControlId id, float volume)
{
	if (gEnv->pAudioSystem != nullptr)
		gEnv->pAudioSystem->SetParameterGlobally(id, volume);
}

CUISettings::CUISettings()
	: m_pRXVar(nullptr)
	, m_pRYVar(nullptr)
	, m_pFSVar(nullptr)
	, m_pGQVar(nullptr)
	, m_pVideoVar(nullptr)
	, m_pMouseSensitivity(nullptr)
	, m_pInvertMouse(nullptr)
	, m_pInvertController(nullptr)
	, m_currResId(0)
{
}

#define GET_CVAR_SAFE(var, name) { var = gEnv->pConsole->GetCVar(name); if (!var) { var = SNullCVar::Get(); gEnv->pLog->LogError("UISetting uses undefined CVar: %s", name); } }

void CUISettings::InitEventSystem()
{
	GET_CVAR_SAFE(m_pRXVar, "r_Width");
	GET_CVAR_SAFE(m_pRYVar, "r_Height");
	GET_CVAR_SAFE(m_pFSVar, "r_Fullscreen");
	GET_CVAR_SAFE(m_pGQVar, "sys_spec");
	m_musicVolumeId = CryAudio::StringToId("volume_music");
	m_sfxVolumeId = CryAudio::StringToId("volume_sfx");
	GET_CVAR_SAFE(m_pVideoVar, "sys_flash_video_soundvolume");
	GET_CVAR_SAFE(m_pMouseSensitivity, "cl_sensitivity");
	GET_CVAR_SAFE(m_pInvertMouse, "cl_invertMouse");
	GET_CVAR_SAFE(m_pInvertController, "cl_invertController");

	m_Resolutions.clear();
	for (unsigned int i = 0; i < ScreenResolution::GetNumScreenResolutions(); ++i)
	{
		ScreenResolution::SScreenResolution resolution;
		ScreenResolution::GetScreenResolutionAtIndex(i, resolution);
		m_Resolutions.emplace_back(resolution.iWidth, resolution.iHeight);
	}

	if (GameUI::IGameUIService* const pService = UISettingsMigration::GetService())
	{
		m_commandSubscription = pService->Subscribe(GameUI::Event::ExecuteCommand,
			GameUI::Schema::Command, &CUISettings::OnBusinessEvent, this);
	}
	InitSettings();
}

void CUISettings::UnloadEventSystem()
{
	if (GameUI::IGameUIService* const pService = UISettingsMigration::GetService())
		pService->Unsubscribe(m_commandSubscription);
	m_commandSubscription.Reset();
}

void CUISettings::InitSettings()
{
	for (unsigned int i = 0; i < m_Resolutions.size(); ++i)
	{
		if (m_Resolutions[i].first == m_pRXVar->GetIVal() && m_Resolutions[i].second == m_pRYVar->GetIVal())
		{
			m_currResId = static_cast<int>(i);
			break;
		}
	}
	SendGraphicSettingsChange();

	if (g_pGame != nullptr && g_pGame->GetProfileOptions() != nullptr)
	{
		COption* pOption = g_pGame->GetProfileOptions()->GetOption(OPTION_MUSIC_VOLUME);
		if (pOption != nullptr)
		{
			g_music = static_cast<float>(atof(pOption->Get().c_str()));
			SetVolume(m_musicVolumeId, g_music);
		}
		pOption = g_pGame->GetProfileOptions()->GetOption(OPTION_SFX_VOLUME);
		if (pOption != nullptr)
		{
			g_sfx = static_cast<float>(atof(pOption->Get().c_str()));
			SetVolume(m_sfxVolumeId, g_sfx);
		}
	}

	SendSoundSettingsChange();
	SendGameSettingsChange();
}

void CUISettings::OnUpdate(float fDeltaTime)
{
	(void)fDeltaTime;
#ifndef _RELEASE
	static int rX = -1;
	static int rY = -1;
	if (rX != m_pRXVar->GetIVal() || rY != m_pRYVar->GetIVal())
	{
		rX = m_pRXVar->GetIVal();
		rY = m_pRYVar->GetIVal();
		m_currResId = 0;
		for (unsigned int i = 0; i < m_Resolutions.size(); ++i)
		{
			if (m_Resolutions[i].first == rX && m_Resolutions[i].second == rY)
			{
				m_currResId = static_cast<int>(i);
				break;
			}
		}
		SendGraphicSettingsChange();
	}

	static float lastVideo = -1.0f;
	const float newVideo = m_pVideoVar->GetFVal();
	if (newVideo != lastVideo)
	{
		lastVideo = newVideo;
		SendSoundSettingsChange();
	}

	static float sensitivity = -1.0f;
	static bool invertMouse = m_pInvertMouse->GetIVal() != 0;
	static bool invertController = m_pInvertController->GetIVal() != 0;
	if (sensitivity != m_pMouseSensitivity->GetFVal()
		|| invertMouse != (m_pInvertMouse->GetIVal() != 0)
		|| invertController != (m_pInvertController->GetIVal() != 0))
	{
		sensitivity = m_pMouseSensitivity->GetFVal();
		invertMouse = m_pInvertMouse->GetIVal() != 0;
		invertController = m_pInvertController->GetIVal() != 0;
		SendGameSettingsChange();
	}
#endif
}

void CUISettings::OnSetGraphicSettings(int resIndex, int graphicsQuality, bool fullscreen)
{
#if CRY_PLATFORM_DESKTOP
	if (resIndex >= 0 && static_cast<size_t>(resIndex) < m_Resolutions.size())
	{
		m_currResId = resIndex;
		m_pRXVar->Set(m_Resolutions[resIndex].first);
		m_pRYVar->Set(m_Resolutions[resIndex].second);
		m_pGQVar->Set(graphicsQuality);
		m_pFSVar->Set(fullscreen);
		if (g_pGame != nullptr && g_pGame->GetProfileOptions() != nullptr)
			g_pGame->GetProfileOptions()->SetOptionValue("Resolution", resIndex);
		SendGraphicSettingsChange();
	}
#endif
}

void CUISettings::OnSetGraphicsQuality(int graphicsQuality)
{
#if CRY_PLATFORM_DESKTOP
	m_pGQVar->Set(graphicsQuality);
	SendGraphicSettingsChange();
#endif
}

void CUISettings::OnSetFullscreen(bool fullscreen)
{
#if CRY_PLATFORM_DESKTOP
	m_pFSVar->Set(fullscreen);
	SendGraphicSettingsChange();
#endif
}

void CUISettings::OnSetResolution(int resX, int resY, bool fullscreen)
{
#if CRY_PLATFORM_DESKTOP
	m_pRXVar->Set(resX);
	m_pRYVar->Set(resY);
	m_pFSVar->Set(fullscreen);
#endif
}

void CUISettings::OnSetSoundSettings(float music, float sfx, float video)
{
	SetVolume(m_musicVolumeId, music);
	SetVolume(m_sfxVolumeId, sfx);
	g_music = music;
	g_sfx = sfx;
	m_pVideoVar->Set(video);
	if (g_pGame != nullptr && g_pGame->GetProfileOptions() != nullptr)
	{
		g_pGame->GetProfileOptions()->SetOptionValue(OPTION_MUSIC_VOLUME, music);
		g_pGame->GetProfileOptions()->SetOptionValue(OPTION_SFX_VOLUME, sfx);
		g_pGame->GetProfileOptions()->SaveProfile();
	}
	SendSoundSettingsChange();
}

void CUISettings::OnSetGameSettings(float sensitivity, bool invertMouse, bool invertController)
{
	m_pMouseSensitivity->Set(sensitivity);
	m_pInvertMouse->Set(invertMouse);
	m_pInvertController->Set(invertController);
	SendGameSettingsChange();
}

void CUISettings::OnGetResolutions() { SendResolutions(); }
void CUISettings::OnGetCurrGraphicsSettings() { SendGraphicSettingsChange(); }
void CUISettings::OnGetCurrSoundSettings() { SendSoundSettingsChange(); }
void CUISettings::OnGetCurrGameSettings() { SendGameSettingsChange(); }

void CUISettings::OnGetLevels(string levelPathFilter)
{
	if (gEnv->pGameFramework != nullptr && gEnv->pGameFramework->GetILevelSystem() != nullptr)
	{
		int i = 0;
		while (ILevelInfo* pLevelInfo = gEnv->pGameFramework->GetILevelSystem()->GetLevelInfo(i++))
		{
			if (CryStringUtils::stristr(pLevelInfo->GetPath(), levelPathFilter.c_str()))
			{
				const UISettingsMigration::TField fields[] =
				{
					UISettingsMigration::Text(GameUI::Field::Name, "Settings.LevelItem"),
					UISettingsMigration::Text(GameUI::Field::Title, pLevelInfo->GetDisplayName()),
					UISettingsMigration::Text(GameUI::Field::LevelName, pLevelInfo->GetName()),
					UISettingsMigration::Text(GameUI::Field::LevelPath, pLevelInfo->GetPath())
				};
				UISettingsMigration::Publish(fields, CRY_ARRAY_COUNT(fields));
			}
		}
	}
	const UISettingsMigration::TField completed[] =
	{
		UISettingsMigration::Text(GameUI::Field::Name, "Settings.LevelsCompleted"),
		UISettingsMigration::Boolean(GameUI::Field::Complete, true)
	};
	UISettingsMigration::Publish(completed, CRY_ARRAY_COUNT(completed));
}

void CUISettings::OnLogoutUser()
{
	if (gEnv->pGameFramework != nullptr && gEnv->pGameFramework->GetIPlayerProfileManager() != nullptr)
	{
		IPlayerProfileManager* const pProfileManager = gEnv->pGameFramework->GetIPlayerProfileManager();
		pProfileManager->LogoutUser(pProfileManager->GetCurrentUser());
	}
}

void CUISettings::SendResolutions()
{
	for (unsigned int i = 0; i < m_Resolutions.size(); ++i)
	{
		string label;
		label.Format("%i x %i", m_Resolutions[i].first, m_Resolutions[i].second);
		const UISettingsMigration::TField fields[] =
		{
			UISettingsMigration::Text(GameUI::Field::Name, "Settings.ResolutionItem"),
			UISettingsMigration::Integer(GameUI::Field::ResolutionIndex, i),
			UISettingsMigration::Integer(GameUI::Field::Width, m_Resolutions[i].first),
			UISettingsMigration::Integer(GameUI::Field::Height, m_Resolutions[i].second),
			UISettingsMigration::Text(GameUI::Field::Title, label.c_str())
		};
		UISettingsMigration::Publish(fields, CRY_ARRAY_COUNT(fields));
	}
	const UISettingsMigration::TField completed[] =
	{
		UISettingsMigration::Text(GameUI::Field::Name, "Settings.ResolutionsCompleted"),
		UISettingsMigration::Integer(GameUI::Field::EntryCount, m_Resolutions.size()),
		UISettingsMigration::Boolean(GameUI::Field::Complete, true)
	};
	UISettingsMigration::Publish(completed, CRY_ARRAY_COUNT(completed));
}

void CUISettings::SendGraphicSettingsChange()
{
	const int width = m_pRXVar->GetIVal();
	const int height = m_pRYVar->GetIVal();
	const UISettingsMigration::TField fields[] =
	{
		UISettingsMigration::Text(GameUI::Field::Name, "Settings.GraphicsChanged"),
		UISettingsMigration::Integer(GameUI::Field::ResolutionIndex, m_currResId),
		UISettingsMigration::Integer(GameUI::Field::Width, width),
		UISettingsMigration::Integer(GameUI::Field::Height, height),
		UISettingsMigration::Integer(GameUI::Field::GraphicsQuality, m_pGQVar->GetIVal()),
		UISettingsMigration::Boolean(GameUI::Field::Fullscreen, m_pFSVar->GetIVal() != 0)
	};
	UISettingsMigration::Publish(fields, CRY_ARRAY_COUNT(fields));
}

void CUISettings::SendSoundSettingsChange()
{
	const UISettingsMigration::TField fields[] =
	{
		UISettingsMigration::Text(GameUI::Field::Name, "Settings.SoundChanged"),
		UISettingsMigration::Number(GameUI::Field::MusicVolume, g_music),
		UISettingsMigration::Number(GameUI::Field::SfxVolume, g_sfx),
		UISettingsMigration::Number(GameUI::Field::VideoVolume, m_pVideoVar->GetFVal())
	};
	UISettingsMigration::Publish(fields, CRY_ARRAY_COUNT(fields));
}

void CUISettings::SendGameSettingsChange()
{
	const UISettingsMigration::TField fields[] =
	{
		UISettingsMigration::Text(GameUI::Field::Name, "Settings.GameChanged"),
		UISettingsMigration::Number(GameUI::Field::Sensitivity, m_pMouseSensitivity->GetFVal()),
		UISettingsMigration::Boolean(GameUI::Field::InvertMouse, m_pInvertMouse->GetIVal() != 0),
		UISettingsMigration::Boolean(GameUI::Field::InvertController, m_pInvertController->GetIVal() != 0)
	};
	UISettingsMigration::Publish(fields, CRY_ARRAY_COUNT(fields));
}

void CUISettings::OnBusinessEvent(const Cry::FairyGUI::SFairyGuiBusinessEvent& event, void* pUserData)
{
	CUISettings* const pThis = static_cast<CUISettings*>(pUserData);
	if (pThis == nullptr)
		return;
	const string command = UISettingsMigration::ReadText(event, GameUI::Field::Name);
	if (command == "Settings.SetGraphics")
	{
		pThis->OnSetGraphicSettings(
			UISettingsMigration::ReadInteger(event, GameUI::Field::ResolutionIndex),
			UISettingsMigration::ReadInteger(event, GameUI::Field::GraphicsQuality),
			UISettingsMigration::ReadBoolean(event, GameUI::Field::Fullscreen));
	}
	else if (command == "Settings.SetGraphicsQuality")
	{
		pThis->OnSetGraphicsQuality(
			UISettingsMigration::ReadInteger(event, GameUI::Field::GraphicsQuality));
	}
	else if (command == "Settings.SetFullscreen")
	{
		pThis->OnSetFullscreen(
			UISettingsMigration::ReadBoolean(event, GameUI::Field::Fullscreen));
	}
	else if (command == "Settings.SetResolution")
	{
		pThis->OnSetResolution(
			UISettingsMigration::ReadInteger(event, GameUI::Field::Width),
			UISettingsMigration::ReadInteger(event, GameUI::Field::Height),
			UISettingsMigration::ReadBoolean(event, GameUI::Field::Fullscreen));
	}
	else if (command == "Settings.SetSound")
	{
		pThis->OnSetSoundSettings(
			static_cast<float>(UISettingsMigration::ReadNumber(event, GameUI::Field::MusicVolume, g_music)),
			static_cast<float>(UISettingsMigration::ReadNumber(event, GameUI::Field::SfxVolume, g_sfx)),
			static_cast<float>(UISettingsMigration::ReadNumber(event, GameUI::Field::VideoVolume, pThis->m_pVideoVar->GetFVal())));
	}
	else if (command == "Settings.SetGame")
	{
		pThis->OnSetGameSettings(
			static_cast<float>(UISettingsMigration::ReadNumber(event, GameUI::Field::Sensitivity, pThis->m_pMouseSensitivity->GetFVal())),
			UISettingsMigration::ReadBoolean(event, GameUI::Field::InvertMouse, pThis->m_pInvertMouse->GetIVal() != 0),
			UISettingsMigration::ReadBoolean(event, GameUI::Field::InvertController, pThis->m_pInvertController->GetIVal() != 0));
	}
	else if (command == "Settings.SetStereoOutput")
	{
		if (gEnv != nullptr && gEnv->pConsole != nullptr)
		{
			if (ICVar* const pStereoOutput = gEnv->pConsole->GetCVar("r_StereoOutput"))
				pStereoOutput->Set(UISettingsMigration::ReadInteger(event, GameUI::Field::Mode));
		}
	}
	else if (command == "Settings.SetWeaponCustomization")
	{
		if (gEnv != nullptr && gEnv->pConsole != nullptr)
		{
			if (ICVar* const pAllowCustomization =
				gEnv->pConsole->GetCVar("g_allowWeaponCustomisation"))
			{
				pAllowCustomization->Set(
					UISettingsMigration::ReadBoolean(event, GameUI::Field::Enabled));
			}
		}
	}
	else if (command == "Settings.GetResolutions") pThis->OnGetResolutions();
	else if (command == "Settings.GetGraphics") pThis->OnGetCurrGraphicsSettings();
	else if (command == "Settings.GetSound") pThis->OnGetCurrSoundSettings();
	else if (command == "Settings.GetGame") pThis->OnGetCurrGameSettings();
	else if (command == "Settings.GetLevels") pThis->OnGetLevels(UISettingsMigration::ReadText(event, GameUI::Field::LevelPath));
	else if (command == "Settings.Logout") pThis->OnLogoutUser();
}

REGISTER_UI_EVENTSYSTEM(CUISettings);
