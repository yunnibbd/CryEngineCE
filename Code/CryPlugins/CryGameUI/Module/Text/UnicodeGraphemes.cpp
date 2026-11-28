#include "StdAfx.h"
#include "UnicodeGraphemes.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <iterator>

namespace Cry::GameUI
{
namespace
{
enum class EBreak : uint8_t
{
	Other, CR, LF, Control, L, V, T, LV, LVT, Extend, ZWJ, SpacingMark, Prepend, Regional_Indicator, ExtendedPictographic
};

enum class EIndic : uint8_t { None, Consonant, Extend, Linker };

template<typename T>
struct SRange
{
	uint32_t first;
	uint32_t last;
	T value;
};

#include "UnicodeGraphemeData.inl"

template<typename T, size_t Count>
T FindCategory(uint32_t codepoint, const SRange<T> (&ranges)[Count])
{
	const auto range = std::lower_bound(std::begin(ranges), std::end(ranges), codepoint,
		[](const SRange<T>& entry, uint32_t value) { return entry.last < value; });
	return range != std::end(ranges) && range->first <= codepoint ? range->value : T{};
}

struct SScalar
{
	size_t offset;
	EBreak category;
	EIndic indic;
	bool pictographic;
};

bool Decode(std::string_view text, size_t& offset, uint32_t& codepoint)
{
	const uint8_t lead = static_cast<uint8_t>(text[offset++]);
	if (lead < 0x80)
	{
		codepoint = lead;
		return true;
	}
	if (lead < 0xc2 || lead > 0xf4)
		return false;
	const size_t remaining = lead < 0xe0 ? 1 : lead < 0xf0 ? 2 : 3;
	if (remaining > text.size() - offset)
		return false;
	codepoint = lead & (0x7f >> (remaining + 1));
	for (size_t i = 0; i < remaining; ++i)
	{
		const uint8_t byte = static_cast<uint8_t>(text[offset++]);
		if ((byte & 0xc0) != 0x80)
			return false;
		codepoint = (codepoint << 6) | (byte & 0x3f);
	}
	constexpr std::array<uint32_t, 4> minimum{ 0, 0x80, 0x800, 0x10000 };
	return codepoint >= minimum[remaining] && codepoint <= 0x10ffff && !(codepoint >= 0xd800 && codepoint <= 0xdfff);
}

bool IsControl(EBreak category)
{
	return category == EBreak::CR || category == EBreak::LF || category == EBreak::Control;
}

// UAX #29 extended grapheme boundaries (GB3–GB999).
bool HasBoundary(const std::vector<SScalar>& scalars, size_t index, size_t regionalRun)
{
	const EBreak left = scalars[index - 1].category;
	const EBreak right = scalars[index].category;
	if (left == EBreak::CR && right == EBreak::LF)
		return false;
	if (IsControl(left) || IsControl(right))
		return true;
	if (left == EBreak::L && (right == EBreak::L || right == EBreak::V || right == EBreak::LV || right == EBreak::LVT))
		return false;
	if ((left == EBreak::LV || left == EBreak::V) && (right == EBreak::V || right == EBreak::T))
		return false;
	if ((left == EBreak::LVT || left == EBreak::T) && right == EBreak::T)
		return false;
	if (right == EBreak::Extend || right == EBreak::ZWJ || right == EBreak::SpacingMark || left == EBreak::Prepend)
		return false;
	if (scalars[index].indic == EIndic::Consonant)
	{
		bool linker = false;
		size_t previous = index;
		while (previous && (scalars[previous - 1].indic == EIndic::Extend || scalars[previous - 1].indic == EIndic::Linker))
		{
			--previous;
			linker |= scalars[previous].indic == EIndic::Linker;
		}
		if (linker && previous && scalars[previous - 1].indic == EIndic::Consonant)
			return false;
	}
	if (left == EBreak::ZWJ && scalars[index].pictographic)
	{
		size_t previous = index - 1;
		while (previous && scalars[previous - 1].category == EBreak::Extend)
			--previous;
		if (previous && scalars[previous - 1].pictographic)
			return false;
	}
	return !(right == EBreak::Regional_Indicator && regionalRun % 2 != 0);
}
}

bool GetGraphemeBoundaries(std::string_view text, std::vector<size_t>& offsets)
{
	offsets.clear();
	std::vector<SScalar> scalars;
	scalars.reserve(text.size());
	for (size_t offset = 0; offset < text.size();)
	{
		const size_t start = offset;
		uint32_t codepoint;
		if (!Decode(text, offset, codepoint))
			return false;
		const EBreak category = codepoint >= 0xac00 && codepoint <= 0xd7a3
			? (codepoint - 0xac00) % 28 == 0 ? EBreak::LV : EBreak::LVT
			: FindCategory(codepoint, GraphemeRanges);
		scalars.push_back({ start, category, FindCategory(codepoint, IndicRanges),
			FindCategory(codepoint, PictographicRanges) == EBreak::ExtendedPictographic });
	}
	offsets.push_back(0);
	size_t regionalRun = 0;
	for (size_t i = 1; i < scalars.size(); ++i)
	{
		regionalRun = scalars[i - 1].category == EBreak::Regional_Indicator ? regionalRun + 1 : 0;
		if (HasBoundary(scalars, i, regionalRun))
			offsets.push_back(scalars[i].offset);
	}
	if (!text.empty())
		offsets.push_back(text.size());
	return true;
}
}
