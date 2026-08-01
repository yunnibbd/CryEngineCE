#pragma once

#include "Result.h"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace Cry::FairyGUI::Format
{
class CByteBuffer;

class FFuiBlockIndex
{
public:
	static TResult<FFuiBlockIndex> Read(CByteBuffer& buffer, size_t indexOffset);

	bool HasBlock(uint8_t index) const;
	size_t GetBlockOffset(uint8_t index) const;
	size_t GetIndexOffset() const { return m_indexOffset; }

private:
	size_t m_indexOffset = 0;
	std::vector<size_t> m_offsets;
};
}
