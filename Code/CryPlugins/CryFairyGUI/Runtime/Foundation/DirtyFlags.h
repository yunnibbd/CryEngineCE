#pragma once

#include <cstdint>

namespace Cry::FairyGUI
{
enum class EDirtyFlag : uint16_t
{
	None = 0,
	Transform = 1 << 0,
	Layout = 1 << 1,
	Visual = 1 << 2,
	Text = 1 << 3,
	HitTest = 1 << 4,
	Order = 1 << 5,
	All = (1 << 6) - 1
};

inline EDirtyFlag operator|(EDirtyFlag lhs, EDirtyFlag rhs)
{
	return static_cast<EDirtyFlag>(static_cast<uint16_t>(lhs) | static_cast<uint16_t>(rhs));
}

inline EDirtyFlag& operator|=(EDirtyFlag& lhs, EDirtyFlag rhs)
{
	lhs = lhs | rhs;
	return lhs;
}

inline bool HasDirtyFlag(EDirtyFlag value, EDirtyFlag flag)
{
	return (static_cast<uint16_t>(value) & static_cast<uint16_t>(flag)) != 0;
}
}
