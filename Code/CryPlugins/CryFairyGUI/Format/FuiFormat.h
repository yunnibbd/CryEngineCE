#pragma once

#include <cstddef>
#include <cstdint>

namespace Cry::FairyGUI::Format
{
static constexpr uint32_t kFuiMagic = 0x46475549U;
static constexpr int32_t kMinimumFuiVersion = 1;
static constexpr int32_t kMaximumFuiVersion = 2;
static constexpr uint16_t kNullStringIndex = 65534;
static constexpr uint16_t kEmptyStringIndex = 65533;
static constexpr uint32_t kDefaultMaximumNestedDepth = 128;

struct FFuiLimits
{
	size_t maximumFileBytes = 256U * 1024U * 1024U;
	uint32_t maximumStringBytes = 16U * 1024U * 1024U;
	uint32_t maximumStrings = 1U << 20;
	uint32_t maximumDependencies = 65535;
	uint32_t maximumItems = 1U << 20;
	uint32_t maximumSprites = 1U << 20;
	uint32_t maximumBranches = 255;
	uint32_t maximumNestedDepth = kDefaultMaximumNestedDepth;
};

enum class EUtf8Policy : uint8_t
{
	Strict,
	ReplaceAndWarn
};
}
