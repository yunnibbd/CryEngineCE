#pragma once

#include <CryMath/Cry_Math.h>

namespace Cry::GameUI
{
struct SCanvasResizeHandle
{
	int x;
	int y;

	bool IsAvailable(bool freelyPositioned) const { return freelyPositioned || (x == 1 && y == 1); }
	Vec2 Center(const Vec2& position, const Vec2& size) const
	{
		return position + Vec2(size.x * (x + 1), size.y * (y + 1)) * 0.5f;
	}
};

inline constexpr SCanvasResizeHandle CanvasResizeHandles[] = {
	{ -1, -1 }, { 0, -1 }, { 1, -1 },
	{ -1,  0 },            { 1,  0 },
	{ -1,  1 }, { 0,  1 }, { 1,  1 },
};
}
