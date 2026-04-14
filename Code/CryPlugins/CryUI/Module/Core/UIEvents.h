#pragma once

#include "UITypes.h"

namespace CryUI
{

struct FPointerEvent
{
	FVector2f screenPosition;
	bool bLeftButtonDown = false;
	bool bRightButtonDown = false;
	float wheelDelta = 0.0f;
};

enum class EKeyCode : uint32_t
{
	Unknown,
	Enter,
	Escape,
	Space,
	Tab,
	Backspace,
	DeleteKey,
	Left,
	Right,
	Up,
	Down,
	Home,
	End
};

struct FKeyEvent
{
	EKeyCode key = EKeyCode::Unknown;
	bool bPressed = false;
};

struct FCharacterEvent
{
	uint32_t codepoint = 0;
};

}