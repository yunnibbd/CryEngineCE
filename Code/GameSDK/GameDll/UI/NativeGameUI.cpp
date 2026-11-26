#include "StdAfx.h"
#include "NativeGameUI.h"
#include "Game.h"
#include "IPlayerProfiles.h"
#include "ProfileOptions.h"

#include <IActorSystem.h>
#include <CryGame/IGameFramework.h>
#include <CrySystem/ICryPluginManager.h>
#include <CrySystem/IConsole.h>
#include <CrySystem/IProjectManager.h>
#include <CrySystem/File/ICryPak.h>

namespace
{
using Cry::GameUI::SBindingValue;

constexpr char SettingsAsset[] = "GameUI/GameSDK.uicanvas";
constexpr char Sensitivity[] = "cl_sensitivity";
constexpr char InvertMouse[] = "cl_invertMouse";
constexpr char Subtitles[] = "hud_subtitles";
constexpr char LocalSensitivity[] = "NativeUI.MouseSensitivity";
constexpr char LocalInvertMouse[] = "NativeUI.InvertMouse";
constexpr char LocalSubtitles[] = "NativeUI.Subtitles";
constexpr char LocalNote[] = "NativeUI.PlayerNote";
constexpr float MinimumSensitivity = 1.0f;
constexpr float MaximumSensitivity = 100.0f;
const char* const SubtitleModes[] = { "off", "all", "cutscenes" };

Cry::GameUI::ICryGameUI* GetNativeGameUI()
{
	Cry::IPluginManager* manager = gEnv->pSystem->GetIPluginManager();
	return manager ? manager->QueryPlugin<Cry::GameUI::ICryGameUI>() : nullptr;
}

IPlayerProfile* CurrentProfile(IPlayerProfileManager* profiles)
{
	return profiles ? profiles->GetCurrentProfile(profiles->GetCurrentUser()) : nullptr;
}

float ReadOption(const char* cvar, float fallback, bool defaults)
{
	CProfileOptions* options = g_pGame ? g_pGame->GetProfileOptions() : nullptr;
	const COption* option = options ? options->GetOptionByCVar(cvar) : nullptr;
	if (defaults)
		return option ? static_cast<float>(atof(option->GetDefault().c_str())) : fallback;
	ICVar* variable = gEnv->pConsole->GetCVar(cvar);
	return variable ? variable->GetFVal() : fallback;
}

void WriteOption(const char* cvar, float value)
{
	ICVar* variable = gEnv->pConsole->GetCVar(cvar);
	if (!variable || variable->GetFVal() == value)
		return;
	CProfileOptions* options = g_pGame ? g_pGame->GetProfileOptions() : nullptr;
	const COption* option = options ? options->GetOptionByCVar(cvar) : nullptr;
	if (option)
		options->SetOptionValue(option->GetName().c_str(), value);
	if (variable->GetFVal() != value)
		variable->Set(value);
}
}

bool CNativeGameUI::SSettings::operator==(const SSettings& other) const
{
	return fabs_tpl(sensitivity - other.sensitivity) < 0.001f
	       && invert == other.invert && subtitles == other.subtitles && note == other.note;
}

CNativeGameUI::~CNativeGameUI()
{
	Reset();
}

void CNativeGameUI::Reset()
{
	if (m_canvas)
	{
		if (auto* ui = GetNativeGameUI())
			ui->DestroyCanvas(m_canvas);
		m_canvas = 0;
	}
	if (m_ownsPause && gEnv->pGameFramework)
		gEnv->pGameFramework->PauseGame(false, false);
	m_menu = EMenu::Closed;
	m_ownsPause = m_toggleRequested = m_triedLoad = m_inGame = false;
	m_health = m_maxHealth = -1.0f;
	m_committed = m_draft = {};
}

void CNativeGameUI::Update(IGameFramework& framework)
{
	if (gEnv->IsDedicated() || (gEnv->IsEditor() && !gEnv->IsEditorGameMode()))
		return;
	auto* ui = GetNativeGameUI();
	if (!ui)
		return;

	const IActor* actor = framework.GetClientActor();
	const bool inGame = framework.IsGameStarted() && actor;
	if (m_inGame && !inGame)
		Reset();
	m_inGame = inGame;
	if (!m_triedLoad)
	{
		m_triedLoad = true;
		const Cry::IProjectManager* project = gEnv->pSystem->GetIProjectManager();
		const char* root = project ? project->GetCurrentAssetDirectoryRelative() : nullptr;
		// A project-rooted path keeps CryPak's engine mod from masking the published canvas.
		const string projectAsset = root && *root ? string("./") + root + "/" + SettingsAsset : string();
		const char* absoluteRoot = project ? project->GetCurrentAssetDirectoryAbsolute() : nullptr;
		const string looseAsset = absoluteRoot && *absoluteRoot ? string(absoluteRoot) + "/" + SettingsAsset : string();
		const char* source = "%ENGINE%/GameUI/GameSDK.uicanvas";
		if (!looseAsset.empty() && gEnv->pCryPak->IsFileExist(looseAsset.c_str(), ICryPak::eFileLocation_OnDisk))
			source = looseAsset.c_str();
		else if (!projectAsset.empty() && gEnv->pCryPak->IsFileExist(projectAsset.c_str(), ICryPak::eFileLocation_InPak))
			source = projectAsset.c_str();
		m_canvas = ui->CreateCanvas(source);
		if (m_canvas)
		{
			m_committed = ReadSettings(framework, false);
			ApplySettings(m_committed);
			ui->SetLauncherCanvas(m_canvas, false);
		}
	}
	if (!m_canvas)
		return;

	ui->SetGroupVisible(m_canvas, "hud", inGame);
	if (inGame)
	{
		const float health = max(0.0f, actor->GetHealth());
		const float maxHealth = actor->GetMaxHealth();
		if (health != m_health || maxHealth != m_maxHealth)
		{
			m_health = health;
			m_maxHealth = maxHealth;
			stack_string label;
			label.Format("Health  %.0f / %.0f", health, maxHealth);
			ui->SetBinding(m_canvas, "health.label", SBindingValue::Text(label.c_str()));
			ui->SetBinding(m_canvas, "health.value", SBindingValue::Number(maxHealth > 0.0f ? health / maxHealth : 0.0f));
		}
	}

	if (m_toggleRequested)
	{
		m_toggleRequested = false;
		if (m_menu == EMenu::Confirm)
			SetMenu(*ui, framework, EMenu::Settings);
		else if (m_menu == EMenu::Settings)
		{
			UpdateSettings(*ui);
			SetMenu(*ui, framework, m_draft == m_committed ? (inGame ? EMenu::Pause : EMenu::Closed) : EMenu::Confirm);
		}
		else
			SetMenu(*ui, framework, m_menu == EMenu::Closed ? (inGame ? EMenu::Pause : EMenu::Settings) : EMenu::Closed);
	}
	if (m_menu == EMenu::Pause)
	{
		if (ui->ConsumeAction(m_canvas, "resume"))
			SetMenu(*ui, framework, EMenu::Closed);
		else if (ui->ConsumeAction(m_canvas, "settings"))
			SetMenu(*ui, framework, EMenu::Settings);
	}
	else if (m_menu == EMenu::Settings)
	{
		if (!UpdateSettings(*ui))
			return;
		if (ui->ConsumeAction(m_canvas, "defaults"))
		{
			m_draft = ReadSettings(framework, true);
			PublishSettings(*ui);
		}
		else if (ui->ConsumeAction(m_canvas, "apply"))
		{
			if (SaveSettings(framework))
				SetMenu(*ui, framework, inGame ? EMenu::Pause : EMenu::Closed);
			else
				ui->SetBinding(m_canvas, "settings.status", SBindingValue::Text("Could not save the local profile"));
		}
		else if (ui->ConsumeAction(m_canvas, "back"))
			SetMenu(*ui, framework, m_draft == m_committed ? (inGame ? EMenu::Pause : EMenu::Closed) : EMenu::Confirm);
	}
	else if (m_menu == EMenu::Confirm)
	{
		if (ui->ConsumeAction(m_canvas, "discard"))
			SetMenu(*ui, framework, inGame ? EMenu::Pause : EMenu::Closed);
		else if (ui->ConsumeAction(m_canvas, "keepEditing"))
			SetMenu(*ui, framework, EMenu::Settings);
	}
}

bool CNativeGameUI::UpdateSettings(Cry::GameUI::ICryGameUI& ui)
{
	SSettings draft = m_draft;
	SBindingValue value;
	using Cry::GameUI::EBindingType;
	if (!ui.GetBinding(m_canvas, "settings.sensitivity", value) || value.type != EBindingType::Number)
		return false;
	draft.sensitivity = MinimumSensitivity + value.number * (MaximumSensitivity - MinimumSensitivity);
	if (!ui.GetBinding(m_canvas, "settings.invert", value) || value.type != EBindingType::Toggle)
		return false;
	draft.invert = value.toggle;
	if (!ui.GetBinding(m_canvas, "settings.subtitles", value) || value.type != EBindingType::Text)
		return false;
	for (int i = 0; i < CRY_ARRAY_COUNT(SubtitleModes); ++i)
		if (value.text == SubtitleModes[i])
			draft.subtitles = i;
	if (!ui.GetBinding(m_canvas, "settings.note", value) || value.type != EBindingType::Text)
		return false;
	draft.note = value.text;
	if (!(m_draft == draft))
	{
		m_draft = std::move(draft);
		ui.SetBinding(m_canvas, "settings.status", SBindingValue::Text(m_draft == m_committed ? "" : "Unsaved changes"));
	}
	if (ui.GetBinding(m_canvas, "settings.tab", value) && value.type == EBindingType::Text)
	{
		ui.SetGroupVisible(m_canvas, "controls", value.text == "controls");
		ui.SetGroupVisible(m_canvas, "accessibility", value.text == "accessibility");
	}
	return true;
}

void CNativeGameUI::PublishSettings(Cry::GameUI::ICryGameUI& ui)
{
	ui.SetBinding(m_canvas, "settings.sensitivity",
		SBindingValue::Number((m_draft.sensitivity - MinimumSensitivity) / (MaximumSensitivity - MinimumSensitivity)));
	ui.SetBinding(m_canvas, "settings.invert", SBindingValue::Toggle(m_draft.invert));
	ui.SetBinding(m_canvas, "settings.subtitles", SBindingValue::Text(SubtitleModes[m_draft.subtitles]));
	ui.SetBinding(m_canvas, "settings.note", SBindingValue::Text(m_draft.note.c_str()));
	ui.SetBinding(m_canvas, "settings.status", SBindingValue::Text(m_draft == m_committed ? "" : "Unsaved changes"));
}

CNativeGameUI::SSettings CNativeGameUI::ReadSettings(IGameFramework& framework, bool defaults) const
{
	SSettings settings;
	settings.sensitivity = ReadOption(Sensitivity, settings.sensitivity, defaults);
	settings.invert = ReadOption(InvertMouse, 0.0f, defaults) != 0;
	settings.subtitles = static_cast<int>(ReadOption(Subtitles, 0.0f, defaults));
	if (!defaults)
		if (IPlayerProfile* profile = CurrentProfile(framework.GetIPlayerProfileManager()))
		{
			profile->GetAttribute(LocalSensitivity, settings.sensitivity, false);
			profile->GetAttribute(LocalInvertMouse, settings.invert, false);
			profile->GetAttribute(LocalSubtitles, settings.subtitles, false);
			profile->GetAttribute(LocalNote, settings.note, false);
		}
	settings.sensitivity = clamp_tpl(settings.sensitivity, MinimumSensitivity, MaximumSensitivity);
	settings.subtitles = clamp_tpl(settings.subtitles, 0, 2);
	if (settings.note.size() > 512)
		settings.note.clear();
	return settings;
}

void CNativeGameUI::ApplySettings(const SSettings& settings)
{
	WriteOption(Sensitivity, settings.sensitivity);
	WriteOption(InvertMouse, settings.invert ? 1.0f : 0.0f);
	WriteOption(Subtitles, static_cast<float>(settings.subtitles));
}

bool CNativeGameUI::SaveSettings(IGameFramework& framework)
{
	if (m_draft == m_committed)
		return true;
#if CRY_PLATFORM_WINDOWS || CRY_PLATFORM_LINUX
	IPlayerProfileManager* profiles = framework.GetIPlayerProfileManager();
	IPlayerProfile* profile = CurrentProfile(profiles);
	if (!profile || profiles->IsLoadingProfile() || profiles->IsSavingProfile())
		return false;
	const char* const keys[] = { LocalSensitivity, LocalInvertMouse, LocalSubtitles, LocalNote };
	TFlowInputData previous[CRY_ARRAY_COUNT(keys)];
	bool present[CRY_ARRAY_COUNT(keys)];
	for (size_t i = 0; i < CRY_ARRAY_COUNT(keys); ++i)
		present[i] = profile->GetAttribute(keys[i], previous[i], false);

	const bool stored = profile->SetAttribute(LocalSensitivity, m_draft.sensitivity)
	                    && profile->SetAttribute(LocalInvertMouse, m_draft.invert)
	                    && profile->SetAttribute(LocalSubtitles, m_draft.subtitles)
	                    && profile->SetAttribute(LocalNote, m_draft.note);
	IPlayerProfileManager::EProfileOperationResult result;
	if (stored)
	{
		ApplySettings(m_draft);
		if (profiles->SaveProfile(profiles->GetCurrentUser(), result, ePR_Options))
		{
			m_committed = m_draft;
			CryLogAlways("[CryGameUI] Saved GameSDK settings to the local profile");
			return true;
		}
		ApplySettings(m_committed);
	}
	for (size_t i = 0; i < CRY_ARRAY_COUNT(keys); ++i)
	{
		if (present[i])
			profile->SetAttribute(keys[i], previous[i]);
		else
			profile->DeleteAttribute(keys[i]);
	}
#endif
	return false;
}

void CNativeGameUI::SetMenu(Cry::GameUI::ICryGameUI& ui, IGameFramework& framework, EMenu menu)
{
	if (menu == m_menu)
		return;
	const EMenu previous = m_menu;
	const bool wasOpen = IsMenuOpen();
	const bool open = menu != EMenu::Closed;
	if (!wasOpen && open && gEnv->pInput)
		gEnv->pInput->ClearKeyState();
	m_menu = menu;
	if (open && !wasOpen && m_inGame && !gEnv->bMultiplayer && !framework.IsGamePaused())
	{
		framework.PauseGame(true, false);
		m_ownsPause = framework.IsGamePaused();
	}
	else if (!open && m_ownsPause)
	{
		framework.PauseGame(false, false);
		m_ownsPause = false;
	}
	if (menu == EMenu::Settings && previous != EMenu::Confirm)
	{
		m_committed = ReadSettings(framework, false);
		m_draft = m_committed;
		ui.SetBinding(m_canvas, "settings.tab", SBindingValue::Text("controls"));
		ui.SetGroupVisible(m_canvas, "controls", true);
		ui.SetGroupVisible(m_canvas, "accessibility", false);
		PublishSettings(ui);
	}
	ui.SetGroupVisible(m_canvas, "pause", menu == EMenu::Pause);
	ui.SetGroupVisible(m_canvas, "settings", menu == EMenu::Settings || menu == EMenu::Confirm);
	ui.SetGroupVisible(m_canvas, "confirm", menu == EMenu::Confirm);
	const char* group = menu == EMenu::Confirm ? "confirm" : menu == EMenu::Settings ? "settings" :
		menu == EMenu::Pause ? "pause" : "";
	if (previous == EMenu::Confirm)
		ui.PopInputGroup(m_canvas);
	if (menu == EMenu::Confirm)
		ui.PushInputGroup(m_canvas, group);
	else if (previous != EMenu::Confirm || menu != EMenu::Settings)
		ui.SetInputGroup(m_canvas, group);
	if (open != wasOpen)
		ui.SetLauncherCanvas(m_canvas, open);
	CryLog("[CryGameUI] GameSDK menu %s", open ? group : "closed");
}

bool CNativeGameUI::OnInputEvent(const SInputEvent& event)
{
	if (!m_canvas || (gEnv->pConsole && gEnv->pConsole->IsOpened()))
		return false;
	if (event.keyId == eKI_Escape)
	{
#if !CRY_PLATFORM_WINDOWS
		if (event.state == eIS_Pressed)
			OnEscapePressed();
#endif
		return true;
	}
	if (event.keyId == eKI_XI_Start)
	{
		if (event.state == eIS_Pressed)
			m_toggleRequested = true;
		return true;
	}
	if (IsMenuOpen())
	{
		if (auto* ui = GetNativeGameUI())
			return ui->HandleInputEvent(m_canvas, event);
	}
	return false;
}

bool CNativeGameUI::OnEscapePressed()
{
	if (!m_canvas || (gEnv->pConsole && gEnv->pConsole->IsOpened()))
		return false;
	if (auto* ui = GetNativeGameUI())
		if (ui->HandleKey(m_canvas, Cry::GameUI::EKey::Cancel))
			return true;
	m_toggleRequested = true;
	return true;
}
