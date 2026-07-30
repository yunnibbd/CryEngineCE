// Copyright 2016-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "Win32ColorUtils.h"

#include <cmath>

COLORREF Win32ColorUtils::ColorLinearToGamma(ColorF color)
{
	float r = clamp_tpl(color.r, 0.0f, 1.0f);
	float g = clamp_tpl(color.g, 0.0f, 1.0f);
	float b = clamp_tpl(color.b, 0.0f, 1.0f);

	r = static_cast<float>(r <= 0.0031308f ? 12.92 * r : 1.055 * std::pow(static_cast<double>(r), 1.0 / 2.4) - 0.055);
	g = static_cast<float>(g <= 0.0031308f ? 12.92 * g : 1.055 * std::pow(static_cast<double>(g), 1.0 / 2.4) - 0.055);
	b = static_cast<float>(b <= 0.0031308f ? 12.92 * b : 1.055 * std::pow(static_cast<double>(b), 1.0 / 2.4) - 0.055);

	return RGB(FtoI(r * 255.0f), FtoI(g * 255.0f), FtoI(b * 255.0f));
}

ColorF Win32ColorUtils::ColorGammaToLinear(COLORREF color)
{
	const float r = static_cast<float>(GetRValue(color)) / 255.0f;
	const float g = static_cast<float>(GetGValue(color)) / 255.0f;
	const float b = static_cast<float>(GetBValue(color)) / 255.0f;

	return ColorF(
		static_cast<float>(r <= 0.04045f ? r / 12.92 : std::pow((static_cast<double>(r) + 0.055) / 1.055, 2.4)),
		static_cast<float>(g <= 0.04045f ? g / 12.92 : std::pow((static_cast<double>(g) + 0.055) / 1.055, 2.4)),
		static_cast<float>(b <= 0.04045f ? b / 12.92 : std::pow((static_cast<double>(b) + 0.055) / 1.055, 2.4)));
}
