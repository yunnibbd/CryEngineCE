#include "Format/OwnedBuffer.h"
#include "Format/PackageParser.h"

#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* pData, size_t size)
{
	// Keep individual inputs bounded so a malformed count cannot turn a CI fuzz
	// worker into an unhelpful memory-pressure test.
	constexpr size_t MaxInputBytes = 16u * 1024u * 1024u;
	if (pData == nullptr || size > MaxInputBytes)
	{
		return 0;
	}

	std::vector<uint8_t> bytes(pData, pData + size);
	(void)Cry::FairyGUI::Format::CPackageParser::Parse(
		Cry::FairyGUI::Format::FOwnedBuffer(std::move(bytes)));
	return 0;
}
