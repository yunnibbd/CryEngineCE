#pragma once

#include <cstdint>

namespace Cry::FairyGUI
{
enum class EObjectType : uint8_t
{
	Image,
	MovieClip,
	Graph,
	Loader,
	Group,
	Text,
	RichText,
	InputText,
	Component,
	List,
	Label,
	Button,
	ComboBox,
	ProgressBar,
	Slider,
	ScrollBar,
	Tree,
	Loader3D,
	Unknown = 0xff
};

enum class EBlendMode : uint8_t
{
	NormalPremultiplied,
	Add,
	Multiply,
	Screen,
	Replace
};

enum class EChildrenRenderOrder : uint8_t
{
	Ascent = 0,
	Descent = 1,
	Arch = 2
};

enum class EFillMethod : uint8_t
{
	None = 0,
	Horizontal = 1,
	Vertical = 2,
	Radial90 = 3,
	Radial180 = 4,
	Radial360 = 5
};

enum class ELoaderFillType : uint8_t
{
	None = 0,
	Scale = 1,
	ScaleMatchHeight = 2,
	ScaleMatchWidth = 3,
	ScaleFree = 4,
	ScaleNoBorder = 5
};

enum class ECapability : uint8_t
{
	Supported,
	Unsupported,
	Deferred
};
}
