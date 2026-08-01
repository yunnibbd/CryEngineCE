#include "FuiBlockIndex.h"

#include "ByteBuffer.h"

namespace Cry::FairyGUI::Format
{
TResult<FFuiBlockIndex> FFuiBlockIndex::Read(CByteBuffer& buffer, size_t indexOffset)
{
	const size_t savedPosition = buffer.Position();
	auto positioned = buffer.SetPosition(indexOffset);
	if (!positioned)
	{
		return TResult<FFuiBlockIndex>::Failure(positioned.Error());
	}

	auto count = buffer.ReadU8();
	auto useShort = buffer.ReadBool();
	if (!count || !useShort)
	{
		buffer.SetPosition(savedPosition);
		return TResult<FFuiBlockIndex>::Failure(!count ? count.Error() : useShort.Error());
	}

	FFuiBlockIndex result;
	result.m_indexOffset = indexOffset;
	result.m_offsets.resize(count.Value(), 0);
	const size_t entrySize = useShort.Value() ? sizeof(uint16_t) : sizeof(uint32_t);
	const size_t tableEnd = indexOffset + sizeof(uint8_t) * 2
		+ result.m_offsets.size() * entrySize;
	for (size_t i = 0; i < result.m_offsets.size(); ++i)
	{
		uint32_t relativeOffset = 0;
		if (useShort.Value())
		{
			auto value = buffer.ReadU16();
			if (!value)
			{
				buffer.SetPosition(savedPosition);
				return TResult<FFuiBlockIndex>::Failure(value.Error());
			}
			relativeOffset = value.Value();
		}
		else
		{
			auto value = buffer.ReadU32();
			if (!value)
			{
				buffer.SetPosition(savedPosition);
				return TResult<FFuiBlockIndex>::Failure(value.Error());
			}
			relativeOffset = value.Value();
		}

		if (relativeOffset != 0)
		{
			if (indexOffset > buffer.Size() || relativeOffset > buffer.Size() - indexOffset)
			{
				buffer.SetPosition(savedPosition);
				return TResult<FFuiBlockIndex>::Failure(MakeFuiError(
					EFuiErrorCode::InvalidOffset,
					buffer.View().Offset() + indexOffset,
					"block table contains an out-of-range offset"));
			}
			// FairyGUI exporters use an exact EOF offset to represent an empty
			// trailing block. Match CByteBuffer::SeekBlock and expose it as absent.
			if (relativeOffset == buffer.Size() - indexOffset)
			{
				continue;
			}
			const size_t absoluteOffset = indexOffset + relativeOffset;
			// FairyGUI's exporter can point multiple logical blocks at the same
			// payload and does not require entries to be sorted.  The upstream
			// ByteBuffer::seek implementation treats every entry independently.
			// Keep the hard range/table boundary checks, while accepting the
			// shared and non-monotonic offsets emitted by official packages.
			if (absoluteOffset < tableEnd)
			{
				buffer.SetPosition(savedPosition);
				return TResult<FFuiBlockIndex>::Failure(MakeFuiError(
					EFuiErrorCode::InvalidOffset,
					buffer.View().Offset() + indexOffset,
					"block table offset enters the index table"));
			}
			result.m_offsets[i] = absoluteOffset;
		}
	}
	buffer.SetPosition(savedPosition);
	return TResult<FFuiBlockIndex>::Success(std::move(result));
}

bool FFuiBlockIndex::HasBlock(uint8_t index) const
{
	return index < m_offsets.size() && m_offsets[index] != 0;
}

size_t FFuiBlockIndex::GetBlockOffset(uint8_t index) const
{
	return HasBlock(index) ? m_offsets[index] : 0;
}
}
