#pragma once

#include "FairyGuiHandles.h"

#include <cstdint>

namespace Cry::FairyGUI
{
enum class EFairyGuiEventId : uint16_t
{
	Constructed,
	Click,
	DoubleClick,
	PointerDown,
	PointerUp,
	PointerMove,
	PointerEnter,
	PointerLeave,
	DragStart,
	DragMove,
	DragEnd,
	Drop,
	MouseWheel,
	FocusIn,
	FocusOut,
	KeyDown,
	KeyUp,
	TextInput,
	ImeStart,
	ImeUpdate,
	ImeCommit,
	ImeCancel,
	Changed,
	Submit,
	TransitionComplete,
	Scroll,
	ScrollEnd,
	PullDownRelease,
	PullUpRelease
};

enum class EFairyGuiEventPhase : uint8_t
{
	Capture,
	Target,
	Bubble
};

using FairyGuiPointerCaptureCallback = bool (*)(void* pContext, uint32_t pointerId,
	SFairyGuiObjectHandle target);
using FairyGuiPointerReleaseCallback = void (*)(void* pContext, uint32_t pointerId);

struct SFairyGuiEvent
{
	EFairyGuiEventId id = EFairyGuiEventId::Changed;
	SFairyGuiObjectHandle target;
	SFairyGuiObjectHandle currentTarget;
	SFairyGuiObjectHandle dragSource;
	float stageX = 0.0f;
	float stageY = 0.0f;
	float wheelDelta = 0.0f;
	uint32_t pointerId = 0;
	uint32_t modifiers = 0;
	uint16_t keyCode = 0;
	uint32_t codepoint = 0;
	// Logical list/tree item index when an event bubbles through a list. A
	// negative value means that the event did not originate from an item.
	int32_t itemIndex = -1;
	EFairyGuiEventPhase phase = EFairyGuiEventPhase::Target;
	bool defaultPrevented = false;
	bool propagationStopped = false;
	bool immediatePropagationStopped = false;
	// Set when a listener in the current dispatch has claimed pointer capture.
	// This lets nested gesture owners keep the innermost capture until the
	// movement direction chooses the actual drag owner.
	bool pointerCaptureClaimed = false;
	void* pPointerCaptureContext = nullptr;
	FairyGuiPointerCaptureCallback pointerCaptureCallback = nullptr;
	FairyGuiPointerReleaseCallback pointerReleaseCallback = nullptr;

	void PreventDefault() { defaultPrevented = true; }
	void StopPropagation() { propagationStopped = true; }
	void StopImmediatePropagation()
	{
		propagationStopped = true;
		immediatePropagationStopped = true;
	}
	bool CapturePointer()
	{
		const bool captured = pointerCaptureCallback != nullptr && currentTarget.IsValid()
			&& pointerCaptureCallback(pPointerCaptureContext, pointerId, currentTarget);
		pointerCaptureClaimed = pointerCaptureClaimed || captured;
		return captured;
	}
	void ReleasePointerCapture()
	{
		if (pointerReleaseCallback != nullptr)
		{
			pointerReleaseCallback(pPointerCaptureContext, pointerId);
		}
	}
};

using FairyGuiEventCallback = void (*)(SFairyGuiEvent& event, void* pUserData);
}
