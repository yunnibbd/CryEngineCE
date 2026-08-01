#include "OwnedBuffer.h"

#include <cstring>
#include <limits>

namespace Cry::FairyGUI::Format
{
FBufferView::FBufferView(
	std::shared_ptr<const std::vector<uint8_t>> storage,
	size_t offset,
	size_t size)
	: m_storage(std::move(storage))
	, m_offset(offset)
	, m_size(size)
{
}

const uint8_t* FBufferView::Data() const
{
	if (!IsValid() || m_size == 0)
	{
		return nullptr;
	}
	return m_storage->data() + m_offset;
}

bool FBufferView::IsValid() const
{
	return m_storage != nullptr
		&& m_offset <= m_storage->size()
		&& m_size <= m_storage->size() - m_offset;
}

TResult<FBufferView> FBufferView::SubView(size_t relativeOffset, size_t size) const
{
	if (!IsValid() || relativeOffset > m_size || size > m_size - relativeOffset)
	{
		const size_t errorOffset = relativeOffset > std::numeric_limits<size_t>::max() - m_offset
			? std::numeric_limits<size_t>::max() : m_offset + relativeOffset;
		return TResult<FBufferView>::Failure(MakeFuiError(
			EFuiErrorCode::InvalidOffset,
			errorOffset,
			"buffer subview exceeds the owned input"));
	}
	return TResult<FBufferView>::Success(FBufferView(m_storage, m_offset + relativeOffset, size));
}

FOwnedBuffer::FOwnedBuffer()
	: m_storage(std::make_shared<std::vector<uint8_t>>())
{
}

FOwnedBuffer::FOwnedBuffer(std::vector<uint8_t> bytes)
	: m_storage(std::make_shared<std::vector<uint8_t>>(std::move(bytes)))
{
}

TResult<FOwnedBuffer> FOwnedBuffer::Copy(const void* pData, size_t size)
{
	if (size != 0 && pData == nullptr)
	{
		return TResult<FOwnedBuffer>::Failure(MakeFuiError(
			EFuiErrorCode::InvalidLength,
			0,
			"non-empty input has a null data pointer"));
	}

	std::vector<uint8_t> bytes(size);
	if (size != 0)
	{
		std::memcpy(bytes.data(), pData, size);
	}
	return TResult<FOwnedBuffer>::Success(FOwnedBuffer(std::move(bytes)));
}

FBufferView FOwnedBuffer::View() const
{
	return FBufferView(m_storage, 0, Size());
}

size_t FOwnedBuffer::Size() const
{
	return m_storage != nullptr ? m_storage->size() : 0;
}

bool FOwnedBuffer::Empty() const
{
	return Size() == 0;
}
}
