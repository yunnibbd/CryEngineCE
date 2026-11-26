#pragma once

#include <cstdint>

namespace Cry::FairyGUI
{
enum class EFairyGuiScaleMode : uint8_t
{
	MatchWidth,
	MatchHeight,
	MatchWidthOrHeight,
	NoScale
};

enum class EFairyGuiColorSpace : uint8_t
{
	Srgb,
	Linear,
	Hdr10
};

// Platform window integrations use this protocol to feed native IME composition
// without exposing Win32, SDL, Cocoa, or any other platform type to the runtime.
enum class EFairyGuiImeEventType : uint8_t
{
	Start,
	Update,
	Commit,
	Cancel
};

// Platform window integrations use this protocol for mouse, pen, and touch
// input that is not represented by CryInput. pointerId must remain stable from
// Down through Up/Cancel; zero is reserved for the engine hardware mouse.
enum class EFairyGuiPointerEventType : uint8_t
{
	Move,
	Down,
	Up,
	DoubleClick,
	Wheel,
	Cancel
};

struct SFairyGuiPointerEvent
{
	EFairyGuiPointerEventType type = EFairyGuiPointerEventType::Move;
	uint32_t pointerId = 0;
	float screenX = 0.0f;
	float screenY = 0.0f;
	float wheelDelta = 0.0f;
	uint32_t buttons = 0;
	uint32_t modifiers = 0;
};

enum class EFairyGuiErrorCode : uint16_t
{
	None,
	InvalidArgument,
	InvalidUtf8,
	FileNotFound,
	ReadFailed,
	MalformedPackage,
	UnsupportedVersion,
	UnsupportedCompression,
	PackageNotFound,
	ResourceNotFound,
	CapabilityUnavailable,
	SystemShuttingDown
};

struct SFairyGuiError
{
	EFairyGuiErrorCode code = EFairyGuiErrorCode::None;
	uint64_t offset = 0;
	char message[256] = {};
};
}
