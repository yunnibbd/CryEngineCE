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
	LeftMouseButton
};

struct FKeyEvent
{
	EKeyCode key = EKeyCode::Unknown;
	bool bPressed = false;
};

}