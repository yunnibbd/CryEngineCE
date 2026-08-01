#include "Utf8.h"

namespace Cry::FairyGUI
{
uint32_t CUtf8::DecodeNext(const std::string& text, size_t& offset)
{
	if (offset >= text.size()) return 0;
	const uint8_t first = static_cast<uint8_t>(text[offset++]);
	if (first < 0x80) return first;
	uint32_t value = 0;
	size_t extra = 0;
	uint32_t minimum = 0;
	if ((first & 0xe0) == 0xc0) { value = first & 0x1f; extra = 1; minimum = 0x80; }
	else if ((first & 0xf0) == 0xe0) { value = first & 0x0f; extra = 2; minimum = 0x800; }
	else if ((first & 0xf8) == 0xf0) { value = first & 0x07; extra = 3; minimum = 0x10000; }
	else return 0xfffd;
	if (offset + extra > text.size()) { offset = text.size(); return 0xfffd; }
	for (size_t index = 0; index < extra; ++index)
	{
		const uint8_t next = static_cast<uint8_t>(text[offset]);
		if ((next & 0xc0) != 0x80) return 0xfffd;
		++offset;
		value = (value << 6) | (next & 0x3f);
	}
	if (value < minimum || value > 0x10ffff || (value >= 0xd800 && value <= 0xdfff))
		return 0xfffd;
	return value;
}

void CUtf8::Append(uint32_t codepoint, std::string& output)
{
	if (codepoint <= 0x7f) output.push_back(static_cast<char>(codepoint));
	else if (codepoint <= 0x7ff)
	{
		output.push_back(static_cast<char>(0xc0 | (codepoint >> 6)));
		output.push_back(static_cast<char>(0x80 | (codepoint & 0x3f)));
	}
	else if (codepoint <= 0xffff && !(codepoint >= 0xd800 && codepoint <= 0xdfff))
	{
		output.push_back(static_cast<char>(0xe0 | (codepoint >> 12)));
		output.push_back(static_cast<char>(0x80 | ((codepoint >> 6) & 0x3f)));
		output.push_back(static_cast<char>(0x80 | (codepoint & 0x3f)));
	}
	else if (codepoint <= 0x10ffff)
	{
		output.push_back(static_cast<char>(0xf0 | (codepoint >> 18)));
		output.push_back(static_cast<char>(0x80 | ((codepoint >> 12) & 0x3f)));
		output.push_back(static_cast<char>(0x80 | ((codepoint >> 6) & 0x3f)));
		output.push_back(static_cast<char>(0x80 | (codepoint & 0x3f)));
	}
	else Append(0xfffd, output);
}

bool CUtf8::IsValid(std::string_view text)
{
	for (size_t offset = 0; offset < text.size();)
	{
		const uint8_t first = static_cast<uint8_t>(text[offset++]);
		if (first < 0x80u) continue;
		uint32_t value = 0;
		size_t extra = 0;
		uint32_t minimum = 0;
		if ((first & 0xe0u) == 0xc0u) { value = first & 0x1fu; extra = 1; minimum = 0x80u; }
		else if ((first & 0xf0u) == 0xe0u) { value = first & 0x0fu; extra = 2; minimum = 0x800u; }
		else if ((first & 0xf8u) == 0xf0u) { value = first & 0x07u; extra = 3; minimum = 0x10000u; }
		else return false;
		if (offset + extra > text.size()) return false;
		for (size_t index = 0; index < extra; ++index)
		{
			const uint8_t next = static_cast<uint8_t>(text[offset++]);
			if ((next & 0xc0u) != 0x80u) return false;
			value = (value << 6u) | (next & 0x3fu);
		}
		if (value < minimum || value > 0x10ffffu || (value >= 0xd800u && value <= 0xdfffu))
			return false;
	}
	return true;
}
}
