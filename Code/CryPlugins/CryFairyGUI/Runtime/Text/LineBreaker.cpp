#include "LineBreaker.h"

namespace Cry::FairyGUI
{
bool CLineBreaker::IsMandatory(uint32_t codepoint)
{
	return codepoint == '\n' || codepoint == '\r';
}

bool CLineBreaker::IsWhitespace(uint32_t codepoint)
{
	return codepoint == ' ' || codepoint == '\t' || codepoint == 0x3000;
}

bool CLineBreaker::IsCjk(uint32_t codepoint)
{
	return (codepoint >= 0x2e80 && codepoint <= 0x9fff)
		|| (codepoint >= 0xac00 && codepoint <= 0xd7af)
		|| (codepoint >= 0xf900 && codepoint <= 0xfaff)
		|| (codepoint >= 0x20000 && codepoint <= 0x2fa1f);
}

bool CLineBreaker::CanBreakAfter(uint32_t codepoint)
{
	return IsWhitespace(codepoint) || IsCjk(codepoint) || codepoint == '-'
		|| codepoint == '/' || codepoint == 0x2010 || codepoint == 0x2013;
}
}
