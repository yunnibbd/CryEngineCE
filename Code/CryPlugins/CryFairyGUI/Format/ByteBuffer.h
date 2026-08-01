#pragma once

#include "FuiFormat.h"
#include "OwnedBuffer.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace Cry::FairyGUI::Format
{
class CByteBuffer
{
public:
	CByteBuffer() = default;
	explicit CByteBuffer(FBufferView view, EUtf8Policy utf8Policy = EUtf8Policy::Strict,
		std::vector<FFuiError>* pWarnings = nullptr);

	size_t Position() const { return m_position; }
	size_t Size() const { return m_view.Size(); }
	size_t Remaining() const { return m_position <= Size() ? Size() - m_position : 0; }
	size_t AbsoluteOffset() const { return m_view.Offset() + m_position; }
	const FBufferView& View() const { return m_view; }

	void SetLittleEndian(bool value) { m_littleEndian = value; }
	void SetVersion(int32_t version) { m_version = version; }
	int32_t Version() const { return m_version; }
	void SetStringTable(const std::vector<std::string>* pStringTable) { m_pStringTable = pStringTable; }

	TResult<void> SetPosition(size_t position);
	TResult<void> Skip(size_t count);
	TResult<uint8_t> ReadU8();
	TResult<int8_t> ReadI8();
	TResult<uint16_t> ReadU16();
	TResult<int16_t> ReadI16();
	TResult<uint32_t> ReadU32();
	TResult<int32_t> ReadI32();
	TResult<float> ReadF32();
	TResult<bool> ReadBool();
	TResult<std::string> ReadUtf8();
	TResult<std::string> ReadUtf8(size_t byteCount);
	TResult<std::string> ReadStringRef();
	TResult<FBufferView> ReadBufferView();
	TResult<FBufferView> ReadView(size_t byteCount);
	TResult<CByteBuffer> ReadBuffer();

	TResult<bool> SeekBlock(size_t indexTableOffset, uint8_t blockIndex);
	TResult<CByteBuffer> Slice(size_t relativeOffset, size_t byteCount) const;

private:
	TResult<void> Require(size_t byteCount) const;
	TResult<std::string> ValidateUtf8(const uint8_t* pBytes, size_t byteCount) const;
	uint16_t DecodeU16(const uint8_t* pBytes) const;
	uint32_t DecodeU32(const uint8_t* pBytes) const;

	FBufferView m_view;
	size_t m_position = 0;
	bool m_littleEndian = false;
	int32_t m_version = 0;
	EUtf8Policy m_utf8Policy = EUtf8Policy::Strict;
	std::vector<FFuiError>* m_pWarnings = nullptr;
	const std::vector<std::string>* m_pStringTable = nullptr;
};
}
