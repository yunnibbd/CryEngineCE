// Copyright 2004-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

//! Axis constraints shared by viewport and level-editor interfaces.
//! Kept outside CLevelEditorSharedState so MFC-free consumers do not need EditTool.h.
enum class ELevelEditorAxis
{
	None = 0x0,
	X    = 0x1,
	Y    = 0x2,
	Z    = 0x4,
	View = 0x8,
	XY   = X | Y,
	XZ   = X | Z,
	YZ   = Y | Z,
	XYZ  = X | Y | Z
};
