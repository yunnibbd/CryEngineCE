#pragma once

#include "../../Format/FuiWireEnums.h"
#include "UIEnums.h"

namespace Cry::FairyGUI
{
inline bool TryConvertWireBlendMode(Format::EWireBlendMode wireMode, EBlendMode& outMode)
{
	switch (wireMode)
	{
	case Format::EWireBlendMode::Normal:
	case Format::EWireBlendMode::OneOneMinusSrcAlpha:
		outMode = EBlendMode::NormalPremultiplied;
		return true;
	case Format::EWireBlendMode::None:
	case Format::EWireBlendMode::Add:
		// Both are One/One after the package texture has entered the PMA pipeline.
		outMode = EBlendMode::Add;
		return true;
	case Format::EWireBlendMode::Multiply:
		outMode = EBlendMode::Multiply;
		return true;
	case Format::EWireBlendMode::Screen:
		outMode = EBlendMode::Screen;
		return true;
	case Format::EWireBlendMode::Off:
		outMode = EBlendMode::Replace;
		return true;
	default:
		return false;
	}
}

inline bool TryConvertWireBlendMode(uint8_t wireMode, EBlendMode& outMode)
{
	return TryConvertWireBlendMode(static_cast<Format::EWireBlendMode>(wireMode), outMode);
}
}
