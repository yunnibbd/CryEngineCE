#include "TestHarness.h"

#include "Format/ByteBuffer.h"
#include "Format/FuiBlockIndex.h"

#include <cmath>
#include <limits>

namespace Cry::FairyGUI::Tests
{
using namespace Format;

FGUI_TEST(ByteBufferReadsBigEndianPrimitives)
{
	const uint8_t bytes[] = {
		0x7f,
		0x12, 0x34,
		0x01, 0x02, 0x03, 0x04,
		0x3f, 0x80, 0x00, 0x00,
		0x01
	};
	auto owned = FOwnedBuffer::Copy(bytes, sizeof(bytes));
	FGUI_REQUIRE(owned);
	CByteBuffer buffer(owned.Value().View());
	auto u8 = buffer.ReadU8();
	auto u16 = buffer.ReadU16();
	auto u32 = buffer.ReadU32();
	auto f32 = buffer.ReadF32();
	auto boolean = buffer.ReadBool();
	FGUI_REQUIRE(u8 && u16 && u32 && f32 && boolean);
	FGUI_CHECK(u8.Value() == 0x7f);
	FGUI_CHECK(u16.Value() == 0x1234);
	FGUI_CHECK(u32.Value() == 0x01020304);
	FGUI_CHECK(std::fabs(f32.Value() - 1.0f) < 0.0001f);
	FGUI_CHECK(boolean.Value());
}

FGUI_TEST(ByteBufferRejectsTruncatedReadsWithoutMovingCursor)
{
	const uint8_t bytes[] = { 0x01, 0x02, 0x03 };
	auto owned = FOwnedBuffer::Copy(bytes, sizeof(bytes));
	FGUI_REQUIRE(owned);
	CByteBuffer buffer(owned.Value().View());
	auto value = buffer.ReadU32();
	FGUI_CHECK(!value);
	FGUI_CHECK(value.Error().code == EFuiErrorCode::UnexpectedEnd);
	FGUI_CHECK(buffer.Position() == 0);
}

FGUI_TEST(BufferSubviewRejectsOffsetWrapWithSaturatedDiagnosticOffset)
{
	const uint8_t bytes[] = { 0, 1, 2 };
	auto owned = FOwnedBuffer::Copy(bytes, sizeof(bytes));
	FGUI_REQUIRE(owned);
	auto nested = owned.Value().View().SubView(1, 2);
	FGUI_REQUIRE(nested);
	auto wrapped = nested.Value().SubView(std::numeric_limits<size_t>::max(), 1);
	FGUI_CHECK(!wrapped);
	FGUI_CHECK(wrapped.Error().code == EFuiErrorCode::InvalidOffset);
	FGUI_CHECK(wrapped.Error().offset == std::numeric_limits<size_t>::max());
	CByteBuffer buffer(nested.Value());
	auto positioned = buffer.SetPosition(std::numeric_limits<size_t>::max());
	FGUI_CHECK(!positioned);
	FGUI_CHECK(positioned.Error().offset == std::numeric_limits<size_t>::max());
	FGUI_CHECK(buffer.Position() == 0);
}

FGUI_TEST(ByteBufferRejectsNonFiniteFloatsWithoutMovingCursor)
{
	const uint8_t bytes[] = {
		0x7f, 0xc0, 0x00, 0x00,
		0x7f, 0x80, 0x00, 0x00
	};
	auto owned = FOwnedBuffer::Copy(bytes, sizeof(bytes));
	FGUI_REQUIRE(owned);
	CByteBuffer buffer(owned.Value().View());
	auto nan = buffer.ReadF32();
	FGUI_CHECK(!nan);
	FGUI_CHECK(nan.Error().code == EFuiErrorCode::MalformedRecord);
	FGUI_CHECK(nan.Error().offset == 0);
	FGUI_CHECK(buffer.Position() == 0);
	FGUI_REQUIRE(buffer.SetPosition(sizeof(float)));
	auto infinity = buffer.ReadF32();
	FGUI_CHECK(!infinity);
	FGUI_CHECK(infinity.Error().code == EFuiErrorCode::MalformedRecord);
	FGUI_CHECK(infinity.Error().offset == sizeof(float));
	FGUI_CHECK(buffer.Position() == sizeof(float));
}

FGUI_TEST(ByteBufferSeekBlockRestoresCursorWhenBlockIsMissing)
{
	const uint8_t bytes[] = {
		0xff,
		0x02, 0x01,
		0x00, 0x06,
		0x00, 0x00,
		0x42
	};
	auto owned = FOwnedBuffer::Copy(bytes, sizeof(bytes));
	FGUI_REQUIRE(owned);
	CByteBuffer buffer(owned.Value().View());
	FGUI_REQUIRE(buffer.SetPosition(1));
	auto found = buffer.SeekBlock(1, 1);
	FGUI_REQUIRE(found);
	FGUI_CHECK(!found.Value());
	FGUI_CHECK(buffer.Position() == 1);
	found = buffer.SeekBlock(1, 0);
	FGUI_REQUIRE(found && found.Value());
	FGUI_CHECK(buffer.Position() == 7);
}

FGUI_TEST(ByteBufferTreatsEndOffsetAsEmptyBlock)
{
	const uint8_t bytes[] = {
		0x01, 0x01,
		0x00, 0x04
	};
	auto owned = FOwnedBuffer::Copy(bytes, sizeof(bytes));
	FGUI_REQUIRE(owned);
	CByteBuffer buffer(owned.Value().View());
	auto found = buffer.SeekBlock(0, 0);
	FGUI_REQUIRE(found);
	FGUI_CHECK(!found.Value());
	FGUI_CHECK(buffer.Position() == 0);
}

FGUI_TEST(ByteBufferRejectsInvalidUtf8)
{
	const uint8_t bytes[] = { 0x00, 0x02, 0xc0, 0xaf };
	auto owned = FOwnedBuffer::Copy(bytes, sizeof(bytes));
	FGUI_REQUIRE(owned);
	CByteBuffer buffer(owned.Value().View(), EUtf8Policy::Strict);
	auto value = buffer.ReadUtf8();
	FGUI_CHECK(!value);
	FGUI_CHECK(value.Error().code == EFuiErrorCode::InvalidUtf8);
}

FGUI_TEST(ByteBufferReplaceAndWarnReportsEveryReplacementOffset)
{
	const uint8_t bytes[] = { 0x00, 0x02, 0xff, 'A' };
	auto owned = FOwnedBuffer::Copy(bytes, sizeof(bytes));
	FGUI_REQUIRE(owned);
	std::vector<FFuiError> warnings;
	CByteBuffer buffer(owned.Value().View(), EUtf8Policy::ReplaceAndWarn, &warnings);
	auto value = buffer.ReadUtf8();
	FGUI_REQUIRE(value);
	FGUI_CHECK(value.Value() == "\xef\xbf\xbd" "A");
	FGUI_REQUIRE(warnings.size() == 1);
	FGUI_CHECK(warnings[0].code == EFuiErrorCode::InvalidUtf8);
	FGUI_CHECK(warnings[0].offset == sizeof(uint16_t));
	FGUI_CHECK(warnings[0].message.find("U+FFFD") != std::string::npos);
}

FGUI_TEST(BlockIndexAcceptsSharedAndNonMonotonicOffsetsButRejectsTableOverlap)
{
	const uint8_t shared[] = { 2, 1, 0, 6, 0, 6, 0 };
	auto sharedOwned = FOwnedBuffer::Copy(shared, sizeof(shared));
	FGUI_REQUIRE(sharedOwned);
	CByteBuffer sharedBuffer(sharedOwned.Value().View());
	auto sharedIndex = FFuiBlockIndex::Read(sharedBuffer, 0);
	FGUI_REQUIRE(sharedIndex);
	FGUI_CHECK(sharedIndex.Value().GetBlockOffset(0) == 6);
	FGUI_CHECK(sharedIndex.Value().GetBlockOffset(1) == 6);

	const uint8_t nonMonotonic[] = { 2, 1, 0, 8, 0, 7, 0, 0, 0 };
	auto nonMonotonicOwned = FOwnedBuffer::Copy(nonMonotonic, sizeof(nonMonotonic));
	FGUI_REQUIRE(nonMonotonicOwned);
	CByteBuffer nonMonotonicBuffer(nonMonotonicOwned.Value().View());
	auto nonMonotonicIndex = FFuiBlockIndex::Read(nonMonotonicBuffer, 0);
	FGUI_REQUIRE(nonMonotonicIndex);
	FGUI_CHECK(nonMonotonicIndex.Value().GetBlockOffset(0) == 8);
	FGUI_CHECK(nonMonotonicIndex.Value().GetBlockOffset(1) == 7);

	const uint8_t malformed[] = { 1, 1, 0, 2, 0 };
	auto malformedOwned = FOwnedBuffer::Copy(malformed, sizeof(malformed));
	FGUI_REQUIRE(malformedOwned);
	CByteBuffer malformedBuffer(malformedOwned.Value().View());
	auto malformedIndex = FFuiBlockIndex::Read(malformedBuffer, 0);
	FGUI_CHECK(!malformedIndex);
	FGUI_CHECK(malformedIndex.Error().code == EFuiErrorCode::InvalidOffset);
	FGUI_CHECK(malformedBuffer.Position() == 0);
}

FGUI_TEST(BlockIndexTreatsExactEndOffsetAsAnEmptyTrailingBlock)
{
	const uint8_t bytes[] = { 1, 1, 0, 4 };
	auto owned = FOwnedBuffer::Copy(bytes, sizeof(bytes));
	FGUI_REQUIRE(owned);
	CByteBuffer buffer(owned.Value().View());
	auto index = FFuiBlockIndex::Read(buffer, 0);
	FGUI_REQUIRE(index);
	FGUI_CHECK(!index.Value().HasBlock(0));
	FGUI_CHECK(buffer.Position() == 0);
}
}
