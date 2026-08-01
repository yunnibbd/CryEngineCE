#include "ByteBuffer.h"

#include <cstring>
#include <limits>

namespace Cry::FairyGUI::Format
{
namespace
{
constexpr uint8_t kUtf8Replacement[] = { 0xef, 0xbf, 0xbd };

bool IsContinuation(uint8_t value)
{
	return (value & 0xc0U) == 0x80U;
}

size_t SaturatedOffset(size_t base, size_t relative)
{
	return relative > std::numeric_limits<size_t>::max() - base
		? std::numeric_limits<size_t>::max() : base + relative;
}
}

CByteBuffer::CByteBuffer(FBufferView view, EUtf8Policy utf8Policy,
	std::vector<FFuiError>* pWarnings)
	: m_view(std::move(view))
	, m_utf8Policy(utf8Policy)
	, m_pWarnings(pWarnings)
{
}

TResult<void> CByteBuffer::Require(size_t byteCount) const
{
	if (!m_view.IsValid() || m_position > m_view.Size() || byteCount > m_view.Size() - m_position)
	{
		return TResult<void>::Failure(MakeFuiError(
			EFuiErrorCode::UnexpectedEnd,
			AbsoluteOffset(),
			"read exceeds the available package data"));
	}
	return TResult<void>::Success();
}

TResult<void> CByteBuffer::SetPosition(size_t position)
{
	if (!m_view.IsValid() || position > m_view.Size())
	{
		return TResult<void>::Failure(MakeFuiError(
			EFuiErrorCode::InvalidOffset,
			SaturatedOffset(m_view.Offset(), position),
			"cursor is outside the package buffer"));
	}
	m_position = position;
	return TResult<void>::Success();
}

TResult<void> CByteBuffer::Skip(size_t count)
{
	auto required = Require(count);
	if (!required)
	{
		return required;
	}
	m_position += count;
	return TResult<void>::Success();
}

uint16_t CByteBuffer::DecodeU16(const uint8_t* pBytes) const
{
	if (m_littleEndian)
	{
		return static_cast<uint16_t>(pBytes[0])
			| static_cast<uint16_t>(static_cast<uint16_t>(pBytes[1]) << 8U);
	}
	return static_cast<uint16_t>(static_cast<uint16_t>(pBytes[0]) << 8U)
		| static_cast<uint16_t>(pBytes[1]);
}

uint32_t CByteBuffer::DecodeU32(const uint8_t* pBytes) const
{
	if (m_littleEndian)
	{
		return static_cast<uint32_t>(pBytes[0])
			| (static_cast<uint32_t>(pBytes[1]) << 8U)
			| (static_cast<uint32_t>(pBytes[2]) << 16U)
			| (static_cast<uint32_t>(pBytes[3]) << 24U);
	}
	return (static_cast<uint32_t>(pBytes[0]) << 24U)
		| (static_cast<uint32_t>(pBytes[1]) << 16U)
		| (static_cast<uint32_t>(pBytes[2]) << 8U)
		| static_cast<uint32_t>(pBytes[3]);
}

TResult<uint8_t> CByteBuffer::ReadU8()
{
	auto required = Require(1);
	if (!required)
	{
		return TResult<uint8_t>::Failure(required.Error());
	}
	return TResult<uint8_t>::Success(m_view.Data()[m_position++]);
}

TResult<int8_t> CByteBuffer::ReadI8()
{
	auto value = ReadU8();
	return value ? TResult<int8_t>::Success(static_cast<int8_t>(value.Value()))
		: TResult<int8_t>::Failure(value.Error());
}

TResult<uint16_t> CByteBuffer::ReadU16()
{
	auto required = Require(2);
	if (!required)
	{
		return TResult<uint16_t>::Failure(required.Error());
	}
	const uint16_t value = DecodeU16(m_view.Data() + m_position);
	m_position += 2;
	return TResult<uint16_t>::Success(value);
}

TResult<int16_t> CByteBuffer::ReadI16()
{
	auto value = ReadU16();
	return value ? TResult<int16_t>::Success(static_cast<int16_t>(value.Value()))
		: TResult<int16_t>::Failure(value.Error());
}

TResult<uint32_t> CByteBuffer::ReadU32()
{
	auto required = Require(4);
	if (!required)
	{
		return TResult<uint32_t>::Failure(required.Error());
	}
	const uint32_t value = DecodeU32(m_view.Data() + m_position);
	m_position += 4;
	return TResult<uint32_t>::Success(value);
}

TResult<int32_t> CByteBuffer::ReadI32()
{
	auto value = ReadU32();
	return value ? TResult<int32_t>::Success(static_cast<int32_t>(value.Value()))
		: TResult<int32_t>::Failure(value.Error());
}

TResult<float> CByteBuffer::ReadF32()
{
	const size_t valueOffset = AbsoluteOffset();
	auto bits = ReadU32();
	if (!bits)
	{
		return TResult<float>::Failure(bits.Error());
	}
	float value = 0.0f;
	const uint32_t raw = bits.Value();
	static_assert(sizeof(value) == sizeof(raw), "FairyGUI requires 32-bit IEEE floats");
	std::memcpy(&value, &raw, sizeof(value));
	// Inspect the IEEE-754 exponent bits directly. CryEngine may compile with
	// fast-float assumptions, under which std::isfinite can be folded to true.
	if ((raw & 0x7f800000U) == 0x7f800000U)
	{
		m_position -= sizeof(uint32_t);
		return TResult<float>::Failure(MakeFuiError(
			EFuiErrorCode::MalformedRecord,
			valueOffset,
			"package contains a non-finite floating-point value"));
	}
	return TResult<float>::Success(value);
}

TResult<bool> CByteBuffer::ReadBool()
{
	auto value = ReadU8();
	return value ? TResult<bool>::Success(value.Value() != 0)
		: TResult<bool>::Failure(value.Error());
}

TResult<std::string> CByteBuffer::ValidateUtf8(const uint8_t* pBytes, size_t byteCount) const
{
	std::string output;
	output.reserve(byteCount);

	size_t cursor = 0;
	while (cursor < byteCount)
	{
		const uint8_t first = pBytes[cursor];
		size_t sequenceLength = 0;
		uint32_t codepoint = 0;
		if (first <= 0x7fU)
		{
			sequenceLength = 1;
			codepoint = first;
		}
		else if (first >= 0xc2U && first <= 0xdfU)
		{
			sequenceLength = 2;
			codepoint = first & 0x1fU;
		}
		else if (first >= 0xe0U && first <= 0xefU)
		{
			sequenceLength = 3;
			codepoint = first & 0x0fU;
		}
		else if (first >= 0xf0U && first <= 0xf4U)
		{
			sequenceLength = 4;
			codepoint = first & 0x07U;
		}

		bool valid = sequenceLength != 0 && sequenceLength <= byteCount - cursor;
		for (size_t i = 1; valid && i < sequenceLength; ++i)
		{
			valid = IsContinuation(pBytes[cursor + i]);
			codepoint = (codepoint << 6U) | (pBytes[cursor + i] & 0x3fU);
		}
		if (valid)
		{
			valid = !(sequenceLength == 3 && codepoint >= 0xd800U && codepoint <= 0xdfffU)
				&& !(sequenceLength == 3 && codepoint < 0x800U)
				&& !(sequenceLength == 4 && (codepoint < 0x10000U || codepoint > 0x10ffffU));
		}

		if (!valid)
		{
			if (m_utf8Policy == EUtf8Policy::Strict)
			{
				return TResult<std::string>::Failure(MakeFuiError(
					EFuiErrorCode::InvalidUtf8,
					AbsoluteOffset() + cursor,
					"package string contains invalid UTF-8"));
			}
			if (m_pWarnings != nullptr)
			{
				m_pWarnings->push_back(MakeFuiError(
					EFuiErrorCode::InvalidUtf8,
					AbsoluteOffset() + cursor,
					"invalid UTF-8 was replaced with U+FFFD"));
			}
			output.append(reinterpret_cast<const char*>(kUtf8Replacement), sizeof(kUtf8Replacement));
			++cursor;
			continue;
		}

		output.append(reinterpret_cast<const char*>(pBytes + cursor), sequenceLength);
		cursor += sequenceLength;
	}
	return TResult<std::string>::Success(std::move(output));
}

TResult<std::string> CByteBuffer::ReadUtf8()
{
	auto length = ReadU16();
	if (!length)
	{
		return TResult<std::string>::Failure(length.Error());
	}
	return ReadUtf8(length.Value());
}

TResult<std::string> CByteBuffer::ReadUtf8(size_t byteCount)
{
	auto required = Require(byteCount);
	if (!required)
	{
		return TResult<std::string>::Failure(required.Error());
	}
	auto value = ValidateUtf8(m_view.Data() + m_position, byteCount);
	if (!value)
	{
		return value;
	}
	m_position += byteCount;
	return value;
}

TResult<std::string> CByteBuffer::ReadStringRef()
{
	auto index = ReadU16();
	if (!index)
	{
		return TResult<std::string>::Failure(index.Error());
	}
	if (index.Value() == kNullStringIndex || index.Value() == kEmptyStringIndex)
	{
		return TResult<std::string>::Success({});
	}
	if (m_pStringTable == nullptr || index.Value() >= m_pStringTable->size())
	{
		return TResult<std::string>::Failure(MakeFuiError(
			EFuiErrorCode::InvalidStringIndex,
			AbsoluteOffset() - sizeof(uint16_t),
			"string-table index is out of range"));
	}
	return TResult<std::string>::Success((*m_pStringTable)[index.Value()]);
}

TResult<FBufferView> CByteBuffer::ReadView(size_t byteCount)
{
	auto required = Require(byteCount);
	if (!required)
	{
		return TResult<FBufferView>::Failure(required.Error());
	}
	auto view = m_view.SubView(m_position, byteCount);
	if (!view)
	{
		return view;
	}
	m_position += byteCount;
	return view;
}

TResult<FBufferView> CByteBuffer::ReadBufferView()
{
	auto length = ReadI32();
	if (!length)
	{
		return TResult<FBufferView>::Failure(length.Error());
	}
	if (length.Value() < 0)
	{
		return TResult<FBufferView>::Failure(MakeFuiError(
			EFuiErrorCode::InvalidLength,
			AbsoluteOffset() - sizeof(int32_t),
			"nested buffer has a negative length"));
	}
	return ReadView(static_cast<size_t>(length.Value()));
}

TResult<CByteBuffer> CByteBuffer::ReadBuffer()
{
	auto view = ReadBufferView();
	if (!view)
	{
		return TResult<CByteBuffer>::Failure(view.Error());
	}
	CByteBuffer buffer(view.Value(), m_utf8Policy, m_pWarnings);
	buffer.SetLittleEndian(m_littleEndian);
	buffer.SetVersion(m_version);
	buffer.SetStringTable(m_pStringTable);
	return TResult<CByteBuffer>::Success(std::move(buffer));
}

TResult<CByteBuffer> CByteBuffer::Slice(size_t relativeOffset, size_t byteCount) const
{
	auto view = m_view.SubView(relativeOffset, byteCount);
	if (!view)
	{
		return TResult<CByteBuffer>::Failure(view.Error());
	}
	CByteBuffer buffer(view.Value(), m_utf8Policy, m_pWarnings);
	buffer.SetLittleEndian(m_littleEndian);
	buffer.SetVersion(m_version);
	buffer.SetStringTable(m_pStringTable);
	return TResult<CByteBuffer>::Success(std::move(buffer));
}

TResult<bool> CByteBuffer::SeekBlock(size_t indexTableOffset, uint8_t blockIndex)
{
	const size_t savedPosition = m_position;
	auto seek = SetPosition(indexTableOffset);
	if (!seek)
	{
		m_position = savedPosition;
		return TResult<bool>::Failure(seek.Error());
	}

	auto segmentCount = ReadU8();
	auto usesShortOffsets = ReadBool();
	if (!segmentCount || !usesShortOffsets)
	{
		const FFuiError error = !segmentCount ? segmentCount.Error() : usesShortOffsets.Error();
		m_position = savedPosition;
		return TResult<bool>::Failure(error);
	}
	if (blockIndex >= segmentCount.Value())
	{
		m_position = savedPosition;
		return TResult<bool>::Success(false);
	}

	const size_t entrySize = usesShortOffsets.Value() ? sizeof(uint16_t) : sizeof(uint32_t);
	const size_t entriesOffset = m_position;
	if (blockIndex > (std::numeric_limits<size_t>::max() - entriesOffset) / entrySize)
	{
		m_position = savedPosition;
		return TResult<bool>::Failure(MakeFuiError(
			EFuiErrorCode::InvalidOffset,
			m_view.Offset() + entriesOffset,
			"block table offset overflows size_t"));
	}
	seek = SetPosition(entriesOffset + static_cast<size_t>(blockIndex) * entrySize);
	if (!seek)
	{
		m_position = savedPosition;
		return TResult<bool>::Failure(seek.Error());
	}

	uint32_t relativeOffset = 0;
	if (usesShortOffsets.Value())
	{
		auto value = ReadU16();
		if (!value)
		{
			m_position = savedPosition;
			return TResult<bool>::Failure(value.Error());
		}
		relativeOffset = value.Value();
	}
	else
	{
		auto value = ReadU32();
		if (!value)
		{
			m_position = savedPosition;
			return TResult<bool>::Failure(value.Error());
		}
		relativeOffset = value.Value();
	}
	if (relativeOffset == 0)
	{
		m_position = savedPosition;
		return TResult<bool>::Success(false);
	}
	if (relativeOffset > Size() - indexTableOffset)
	{
		m_position = savedPosition;
		return TResult<bool>::Failure(MakeFuiError(
			EFuiErrorCode::InvalidOffset,
			m_view.Offset() + indexTableOffset,
			"block points outside the package buffer"));
	}
	if (relativeOffset == Size() - indexTableOffset)
	{
		m_position = savedPosition;
		return TResult<bool>::Success(false);
	}
	m_position = indexTableOffset + relativeOffset;
	return TResult<bool>::Success(true);
}
}
