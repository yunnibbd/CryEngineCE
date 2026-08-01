#pragma once

#include "../Foundation/UIMath.h"

#include <cstdint>
#include <string>

namespace Cry::FairyGUI
{
enum class EKeyCode : uint16_t
{
	Unknown,
	Backspace,
	DeleteKey,
	Left,
	Right,
	Up,
	Down,
	Home,
	End,
	Enter,
	Escape,
	Tab,
	Space
};

struct FPointerInput
{
	enum class EType : uint8_t { Move, Down, Up, DoubleClick, Wheel, Cancel };
	EType type = EType::Move;
	uint32_t pointerId = 0;
	FVec2 screenPosition;
	float wheelDelta = 0.0f;
	uint32_t buttons = 0;
	uint32_t modifiers = 0;
};

struct FKeyInput
{
	enum class EType : uint8_t { Down, Up };
	EType type = EType::Down;
	EKeyCode key = EKeyCode::Unknown;
	uint32_t modifiers = 0;
	bool repeated = false;
};

struct FTextInput
{
	uint32_t codepoint = 0;
};

struct FImeInput
{
	enum class EType : uint8_t { Start, Update, Commit, Cancel };
	EType type = EType::Start;
	std::string text;
	size_t selectionStart = 0;
	size_t selectionLength = 0;
};
}
