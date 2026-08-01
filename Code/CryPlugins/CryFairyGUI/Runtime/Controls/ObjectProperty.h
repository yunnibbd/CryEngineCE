#pragma once

#include "../../Format/Result.h"

#include <cstdint>
#include <string_view>

namespace Cry::FairyGUI
{
class CGObject;

enum class EObjectProperty : int16_t
{
	Text = 0,
	Icon = 1,
	Color = 2,
	OutlineColor = 3,
	Playing = 4,
	Frame = 5,
	DeltaTime = 6,
	TimeScale = 7,
	FontSize = 8,
	Selected = 9
};

Format::TResult<void> ApplyObjectProperty(CGObject& object, int16_t property,
	std::string_view value, size_t errorOffset = 0);
}
