// Copyright 2016-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include "EditorCommonAPI.h"

#include <CryMath/Cry_Math.h>
#include <CryMath/Cry_Color.h>
#include <qt_windows.h>

namespace Win32ColorUtils
{
inline Vec3 RgbToVec(COLORREF color)
{
	return Vec3(GetRValue(color) / 255.0f, GetGValue(color) / 255.0f, GetBValue(color) / 255.0f);
}

inline COLORREF VecToRgb(const Vec3& color)
{
	return RGB(color.x * 255, color.y * 255, color.z * 255);
}

inline ColorB ColorRefToColorB(COLORREF color)
{
	return ColorB(GetRValue(color), GetGValue(color), GetBValue(color));
}

inline COLORREF ColorBToColorRef(ColorB color)
{
	return RGB(color.r, color.g, color.b);
}

EDITOR_COMMON_API COLORREF ColorLinearToGamma(ColorF color);
EDITOR_COMMON_API ColorF   ColorGammaToLinear(COLORREF color);
}
