#pragma once

#include <cstdint>

namespace Cry::FairyGUI::Format
{
enum class EWirePackageItemType : uint8_t
{
	Image = 0,
	MovieClip = 1,
	Sound = 2,
	Component = 3,
	Atlas = 4,
	Font = 5,
	Swf = 6,
	Misc = 7,
	Unknown = 8,
	Spine = 9,
	DragonBones = 10
};

enum class EWireObjectType : uint8_t
{
	Image = 0,
	MovieClip = 1,
	Swf = 2,
	Graph = 3,
	Loader = 4,
	Group = 5,
	Text = 6,
	RichText = 7,
	InputText = 8,
	Component = 9,
	List = 10,
	Label = 11,
	Button = 12,
	ComboBox = 13,
	ProgressBar = 14,
	Slider = 15,
	ScrollBar = 16,
	Tree = 17,
	Loader3D = 18
};

// Serialized by GObject::setup_beforeAdd. Keep these values independent from
// Runtime::EBlendMode: several FairyGUI modes need offscreen composition and
// therefore cannot be represented by the first-stage renderer.
enum class EWireBlendMode : uint8_t
{
	Normal = 0,
	None = 1,
	Add = 2,
	Multiply = 3,
	Screen = 4,
	Erase = 5,
	Mask = 6,
	Below = 7,
	Off = 8,
	OneOneMinusSrcAlpha = 9,
	Custom1 = 10,
	Custom2 = 11,
	Custom3 = 12
};
}
