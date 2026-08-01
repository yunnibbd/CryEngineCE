#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

namespace Cry::FairyGUI
{
class CUtf8
{
public:
	static uint32_t DecodeNext(const std::string& text, size_t& offset);
	static void Append(uint32_t codepoint, std::string& output);
	static bool IsValid(std::string_view text);
};
}
