#pragma once

#include <cstddef>

namespace Cry::FairyGUI
{
struct FVirtualListRange
{
	size_t first = 0;
	size_t count = 0;
};

class CVirtualListLayout
{
public:
	static FVirtualListRange Calculate(float scrollOffset, float viewportExtent,
		float itemExtent, float gap, size_t itemCount, size_t overscan = 1);
	static float ContentExtent(float itemExtent, float gap, size_t itemCount);
};
}
