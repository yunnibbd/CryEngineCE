// Copyright 2015-2021 Crytek GmbH / Crytek Group. All rights reserved.
#include <StdAfx.h>
#include "ViewportInteraction.h"

#include "Commands/PolledKey.h"

REGISTER_POLLED_KEY(viewport, forward, "Moves the camera forward", CKeyboardShortcut("W; Up"));
REGISTER_POLLED_KEY(viewport, backward, "Moves the camera backward", CKeyboardShortcut("S; Down"));
REGISTER_POLLED_KEY(viewport, left, "Moves the camera left", CKeyboardShortcut("A; Left"));
REGISTER_POLLED_KEY(viewport, right, "Moves the camera right", CKeyboardShortcut("D; Right"));
REGISTER_POLLED_KEY(viewport, up, "Moves the camera up", CKeyboardShortcut("E"));
REGISTER_POLLED_KEY(viewport, down, "Moves the camera down", CKeyboardShortcut("Q"));

bool ViewportInteraction::CheckPolledKey(Key key)
{
	switch (key)
	{
	case eKey_Forward:
		return GET_POLLED_KEY(viewport, forward);
	case eKey_Backward:
		return GET_POLLED_KEY(viewport, backward);
	case eKey_Left:
		return GET_POLLED_KEY(viewport, left);
	case eKey_Right:
		return GET_POLLED_KEY(viewport, right);
	case eKey_Up:
		return GET_POLLED_KEY(viewport, up);
	case eKey_Down:
		return GET_POLLED_KEY(viewport, down);
	default:
		assert(0);
		return false;
	}
}
