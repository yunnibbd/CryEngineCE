// Per-skin morph selection. The index is local to a skin, not its skeleton.
#pragma once

#include <cmath>
#include <cstddef>
#include <vector>

namespace VertexAnimation
{
inline bool IsActive(float weight, bool culled, bool debugCulling)
{
	return std::isfinite(weight) && ((weight != 0.f && !culled) || debugCulling);
}

// Validate oversized requests before modifying the last valid selection.
// A large catalogue with only a few non-zero weights is legal.
template<class TFrame, class TActive, class TEnabled>
bool SelectMorphs(const TFrame* frames, std::size_t count, TEnabled enabled, float scale,
                  std::size_t capacity, std::vector<TActive>& selection)
{
	if (count > capacity)
	{
		std::size_t active = 0;
		for (std::size_t i = 0; i < count; ++i)
		{
			if (enabled(frames[i]) && ++active > capacity)
				return false;
		}
	}

	selection.clear();
	for (std::size_t i = 0; i < count; ++i)
	{
		const auto& frame = frames[i];
		if (enabled(frame))
			selection.push_back({ frame.frameIndex, frame.weight * scale });
	}
	return true;
}
}
