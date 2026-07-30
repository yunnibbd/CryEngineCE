// Copyright 2016-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "Win32Fonts.h"

namespace
{
HFONT CreateEditorFont(int height, int weight, bool italic)
{
	return CreateFontA(height, 0, 0, 0, weight, italic ? TRUE : FALSE, FALSE, FALSE,
		DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
		DEFAULT_PITCH, "Ms Shell Dlg 2");
}
}

SWin32Fonts& SWin32Fonts::GetInstance()
{
	static SWin32Fonts fonts;
	return fonts;
}

SWin32Fonts::SWin32Fonts()
	: systemFont(nullptr)
	, systemFontBold(nullptr)
	, systemFontItalic(nullptr)
	, defaultFontHeight(0)
{
	HDC screenDc = GetDC(nullptr);
	const int dpi = screenDc ? GetDeviceCaps(screenDc, LOGPIXELSY) : 96;
	if (screenDc)
		ReleaseDC(nullptr, screenDc);

	defaultFontHeight = -MulDiv(8, dpi, 72);
	systemFont = CreateEditorFont(defaultFontHeight, FW_NORMAL, false);
	systemFontBold = CreateEditorFont(defaultFontHeight, FW_BOLD, false);
	systemFontItalic = CreateEditorFont(defaultFontHeight, FW_NORMAL, true);
}

SWin32Fonts::~SWin32Fonts()
{
	if (systemFont)
		DeleteObject(systemFont);
	if (systemFontBold)
		DeleteObject(systemFontBold);
	if (systemFontItalic)
		DeleteObject(systemFontItalic);
}
