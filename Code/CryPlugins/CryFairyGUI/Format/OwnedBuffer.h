#pragma once

#include "Result.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

namespace Cry::FairyGUI::Format
{
class FBufferView
{
public:
	FBufferView() = default;
	FBufferView(std::shared_ptr<const std::vector<uint8_t>> storage, size_t offset, size_t size);

	const uint8_t* Data() const;
	size_t Size() const { return m_size; }
	size_t Offset() const { return m_offset; }
	bool Empty() const { return m_size == 0; }
	bool IsValid() const;

	TResult<FBufferView> SubView(size_t relativeOffset, size_t size) const;

private:
	std::shared_ptr<const std::vector<uint8_t>> m_storage;
	size_t m_offset = 0;
	size_t m_size = 0;
};

class FOwnedBuffer
{
public:
	FOwnedBuffer();
	explicit FOwnedBuffer(std::vector<uint8_t> bytes);

	static TResult<FOwnedBuffer> Copy(const void* pData, size_t size);

	FBufferView View() const;
	size_t Size() const;
	bool Empty() const;

private:
	std::shared_ptr<std::vector<uint8_t>> m_storage;
};
}
