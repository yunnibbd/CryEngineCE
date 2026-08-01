#pragma once

#include <cstdint>

namespace Cry::FairyGUI
{
class CLineBreaker
{
public:
	static bool IsMandatory(uint32_t codepoint);
	static bool IsWhitespace(uint32_t codepoint);
	static bool IsCjk(uint32_t codepoint);
	static bool CanBreakAfter(uint32_t codepoint);
};
}
