#include "HitTest.h"

#include "../../Format/ByteBuffer.h"

#include <cmath>
#include <cstring>

namespace Cry::FairyGUI
{
Format::TResult<FPixelHitTestData> FPixelHitTestData::Parse(const Format::FBufferView& data)
{
	Format::CByteBuffer buffer(data);
	auto deprecated = buffer.ReadI32();
	auto pixelWidth = buffer.ReadI32();
	auto scaleDivisor = buffer.ReadU8();
	auto pixelByteCount = buffer.ReadI32();
	if (!deprecated || !pixelWidth || !scaleDivisor || !pixelByteCount)
	{
		return Format::TResult<FPixelHitTestData>::Failure(!deprecated ? deprecated.Error()
			: !pixelWidth ? pixelWidth.Error()
			: !scaleDivisor ? scaleDivisor.Error() : pixelByteCount.Error());
	}
	if (pixelWidth.Value() <= 0 || scaleDivisor.Value() == 0 || pixelByteCount.Value() <= 0)
	{
		return Format::TResult<FPixelHitTestData>::Failure(Format::MakeFuiError(
			Format::EFuiErrorCode::MalformedRecord, data.Offset(),
			"pixel hit-test dimensions, scale, or storage length are invalid"));
	}
	const size_t byteCount = static_cast<size_t>(pixelByteCount.Value());
	if (byteCount > buffer.Remaining())
	{
		return Format::TResult<FPixelHitTestData>::Failure(Format::MakeFuiError(
			Format::EFuiErrorCode::UnexpectedEnd, buffer.AbsoluteOffset(),
			"pixel hit-test bitmap exceeds its record"));
	}
	auto bytes = buffer.ReadView(byteCount);
	if (!bytes) return Format::TResult<FPixelHitTestData>::Failure(bytes.Error());

	FPixelHitTestData result;
	result.m_pixelWidth = pixelWidth.Value();
	result.m_scale = 1.0f / static_cast<float>(scaleDivisor.Value());
	result.m_pixels.resize(byteCount);
	std::memcpy(result.m_pixels.data(), bytes.Value().Data(), byteCount);
	return Format::TResult<FPixelHitTestData>::Success(std::move(result));
}

bool FPixelHitTestData::Contains(const FVec2& localPoint, const FVec2& objectSize,
	const FVec2& sourceSize, const FVec2& offset) const
{
	if (m_pixelWidth <= 0 || !(m_scale > 0.0f) || !std::isfinite(m_scale)
		|| m_pixels.empty() || !std::isfinite(localPoint.x) || !std::isfinite(localPoint.y))
	{
		return false;
	}
	const float scaleX = sourceSize.x > 0.0f ? objectSize.x / sourceSize.x : 1.0f;
	const float scaleY = sourceSize.y > 0.0f ? objectSize.y / sourceSize.y : 1.0f;
	if (!(scaleX > 0.0f) || !(scaleY > 0.0f)
		|| !std::isfinite(scaleX) || !std::isfinite(scaleY))
	{
		return false;
	}
	const float sampledX = (localPoint.x / scaleX - offset.x) * m_scale;
	const float sampledY = (localPoint.y / scaleY - offset.y) * m_scale;
	if (!std::isfinite(sampledX) || !std::isfinite(sampledY)) return false;
	const int64_t x = static_cast<int64_t>(std::floor(sampledX));
	const int64_t y = static_cast<int64_t>(std::floor(sampledY));
	if (x < 0 || y < 0 || x >= m_pixelWidth) return false;
	const uint64_t bitIndex = static_cast<uint64_t>(y) * static_cast<uint64_t>(m_pixelWidth)
		+ static_cast<uint64_t>(x);
	const uint64_t byteIndex = bitIndex / 8u;
	if (byteIndex >= m_pixels.size()) return false;
	return ((m_pixels[static_cast<size_t>(byteIndex)] >> (bitIndex % 8u)) & 1u) != 0;
}
}
