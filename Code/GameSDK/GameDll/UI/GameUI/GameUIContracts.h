#pragma once

#include <CryFairyGUI/Interface/FairyGuiBusinessEvents.h>

#include <cstdint>

namespace GameUI
{
enum class EPackage : uint8_t
{
	Bootstrap,
	FrontEnd,
	Hud,
	Lobby,
	Dialogs,
	WorldSpace,
	Count
};

// Stable product-owned identifiers. They deliberately do not depend on UI
// resource names, generated hashes or the legacy string-based Flash ABI.
namespace Event
{
constexpr Cry::FairyGUI::SFairyGuiBusinessEventType OpenScreen{ 0x47414D4555490001ULL };
constexpr Cry::FairyGUI::SFairyGuiBusinessEventType CloseScreen{ 0x47414D4555490002ULL };
constexpr Cry::FairyGUI::SFairyGuiBusinessEventType ExecuteCommand{ 0x47414D4555490003ULL };
constexpr Cry::FairyGUI::SFairyGuiBusinessEventType GameStateChanged{ 0x47414D4555490004ULL };
constexpr Cry::FairyGUI::SFairyGuiBusinessEventType SettingsChanged{ 0x47414D4555490005ULL };
constexpr Cry::FairyGUI::SFairyGuiBusinessEventType LobbyChanged{ 0x47414D4555490006ULL };
constexpr Cry::FairyGUI::SFairyGuiBusinessEventType HudChanged{ 0x47414D4555490007ULL };
constexpr Cry::FairyGUI::SFairyGuiBusinessEventType InputChanged{ 0x47414D4555490008ULL };
}

namespace Schema
{
constexpr Cry::FairyGUI::SFairyGuiBusinessEventSchema Screen{ 0x47414D4555491001ULL };
constexpr Cry::FairyGUI::SFairyGuiBusinessEventSchema Command{ 0x47414D4555491002ULL };
constexpr Cry::FairyGUI::SFairyGuiBusinessEventSchema State{ 0x47414D4555491003ULL };
constexpr Cry::FairyGUI::SFairyGuiBusinessEventSchema Property{ 0x47414D4555491004ULL };
}

namespace Field
{
constexpr uint64_t Name = 1;
constexpr uint64_t Value = 2;
constexpr uint64_t Context = 3;
constexpr uint64_t EntityId = 4;
constexpr uint64_t UserId = 5;
constexpr uint64_t Enabled = 6;
constexpr uint64_t ActivationMode = 7;
constexpr uint64_t Amount = 8;
constexpr uint64_t RelatedEntityId = 9;
constexpr uint64_t Kills = 10;
constexpr uint64_t Deaths = 11;
constexpr uint64_t TeamFaction = 12;
constexpr uint64_t DialogId = 13;
constexpr uint64_t DialogType = 14;
constexpr uint64_t Title = 15;
constexpr uint64_t Message = 16;
constexpr uint64_t PrimaryAction = 17;
constexpr uint64_t SecondaryAction = 18;
constexpr uint64_t Result = 19;
constexpr uint64_t ResourceName = 20;
constexpr uint64_t EntityClass = 21;
constexpr uint64_t Material = 22;
constexpr uint64_t Offset = 23;
constexpr uint64_t Index = 24;
constexpr uint64_t Speed = 25;
constexpr uint64_t Scale = 26;
constexpr uint64_t AttachedToCamera = 27;
constexpr uint64_t LevelName = 28;
constexpr uint64_t Server = 29;
constexpr uint64_t GameRules = 30;
constexpr uint64_t Resume = 31;
constexpr uint64_t ServerId = 32;
constexpr uint64_t PlayerName = 33;
constexpr uint64_t PlayerId = 34;
constexpr uint64_t ContainerId = 35;
constexpr uint64_t FriendIndex = 36;
constexpr uint64_t LeaderboardId = 37;
constexpr uint64_t Mode = 38;
constexpr uint64_t EntryCount = 39;
constexpr uint64_t MapPath = 40;
constexpr uint64_t Lan = 41;
constexpr uint64_t Muted = 42;
constexpr uint64_t TrophyId = 43;
constexpr uint64_t Columns = 44;
constexpr uint64_t StatName = 45;
constexpr uint64_t StatValue = 46;
constexpr uint64_t ColumnCount = 47;
constexpr uint64_t TextureName = 48;
constexpr uint64_t TargetPath = 49;
constexpr uint64_t ResolutionIndex = 50;
constexpr uint64_t Width = 51;
constexpr uint64_t Height = 52;
constexpr uint64_t Fullscreen = 53;
constexpr uint64_t GraphicsQuality = 54;
constexpr uint64_t MusicVolume = 55;
constexpr uint64_t SfxVolume = 56;
constexpr uint64_t VideoVolume = 57;
constexpr uint64_t Sensitivity = 58;
constexpr uint64_t InvertMouse = 59;
constexpr uint64_t InvertController = 60;
constexpr uint64_t LevelPath = 61;
constexpr uint64_t Complete = 62;
}
}
