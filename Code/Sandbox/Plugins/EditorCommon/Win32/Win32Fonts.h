// Copyright 2016-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include "EditorCommonAPI.h"

#include <qt_windows.h>

class EDITOR_COMMON_API SWin32Fonts
{
public:
	static SWin32Fonts& GetInstance();

	~SWin32Fonts();

	HFONT systemFont;
	HFONT systemFontBold;
	HFONT systemFontItalic;
	int   defaultFontHeight;

private:
	SWin32Fonts();
	SWin32Fonts(const SWin32Fonts&) = delete;
	SWin32Fonts& operator=(const SWin32Fonts&) = delete;
};
