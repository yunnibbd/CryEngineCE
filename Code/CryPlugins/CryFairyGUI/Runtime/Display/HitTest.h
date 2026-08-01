#pragma once

#include "../Foundation/UIMath.h"
#include "../../Format/OwnedBuffer.h"
#include "../../Format/Result.h"

#include <cstdint>
#include <vector>

namespace Cry::FairyGUI
{
class FPixelHitTestData
{
public:
	static Format::TResult<FPixelHitTestData> Parse(const Format::FBufferView& data);

	bool Contains(const FVec2& localPoint, const FVec2& objectSize,
		const FVec2& sourceSize, const FVec2& offset) const;
	int32_t PixelWidth() const { return m_pixelWidth; }
	float Scale() const { return m_scale; }
	const std::vector<uint8_t>& Pixels() const { return m_pixels; }

private:
	int32_t m_pixelWidth = 0;
	float m_scale = 1.0f;
	std::vector<uint8_t> m_pixels;
};
}
