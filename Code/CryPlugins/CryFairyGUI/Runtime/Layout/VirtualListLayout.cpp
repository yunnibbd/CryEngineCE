#include "VirtualListLayout.h"

#include <algorithm>
#include <cmath>

namespace Cry::FairyGUI
{
FVirtualListRange CVirtualListLayout::Calculate(float scrollOffset, float viewportExtent,
	float itemExtent, float gap, size_t itemCount, size_t overscan)
{
	if (itemCount == 0 || itemExtent <= 0.0f || viewportExtent <= 0.0f) return {};
	const float stride = std::max(0.001f, itemExtent + gap);
	const size_t unclampedFirst = static_cast<size_t>(std::floor(std::max(0.0f, scrollOffset) / stride));
	const size_t first = unclampedFirst > overscan ? unclampedFirst - overscan : 0;
	const size_t visibleCount = static_cast<size_t>(std::ceil(viewportExtent / stride)) + overscan * 2 + 1;
	return { first, std::min(itemCount - first, visibleCount) };
}

float CVirtualListLayout::ContentExtent(float itemExtent, float gap, size_t itemCount)
{
	return itemCount == 0 ? 0.0f
		: itemExtent * static_cast<float>(itemCount) + gap * static_cast<float>(itemCount - 1);
}
}
