#include "TestHarness.h"

#include "Format/PackageDump.h"
#include "Format/PackageParser.h"

#include <cstdint>
#include <string>
#include <vector>

namespace Cry::FairyGUI::Tests
{
using namespace Format;

namespace
{
void WriteU16(std::vector<uint8_t>& output, uint16_t value)
{
	output.push_back(static_cast<uint8_t>(value >> 8U));
	output.push_back(static_cast<uint8_t>(value));
}

void WriteU32(std::vector<uint8_t>& output, uint32_t value)
{
	output.push_back(static_cast<uint8_t>(value >> 24U));
	output.push_back(static_cast<uint8_t>(value >> 16U));
	output.push_back(static_cast<uint8_t>(value >> 8U));
	output.push_back(static_cast<uint8_t>(value));
}

void WriteString(std::vector<uint8_t>& output, const std::string& value)
{
	WriteU16(output, static_cast<uint16_t>(value.size()));
	output.reserve(output.size() + value.size());
	for (const char ch : value)
	{
		output.push_back(static_cast<uint8_t>(ch));
	}
}

std::vector<uint8_t> BuildEmptyPackage(bool compressed = false,
	const std::string& packageId = "PKG00001")
{
	std::vector<uint8_t> output;
	WriteU32(output, kFuiMagic);
	WriteU32(output, 2);
	output.push_back(compressed ? 1 : 0);
	WriteString(output, packageId);
	WriteString(output, "UnitTest");
	output.insert(output.end(), 20, 0);

	const uint16_t tableSize = 2 + 5 * 2;
	output.push_back(5);
	output.push_back(1);
	WriteU16(output, tableSize);
	WriteU16(output, tableSize + 4);
	WriteU16(output, tableSize + 6);
	WriteU16(output, tableSize + 8);
	WriteU16(output, tableSize + 10);

	WriteU16(output, 0); // dependencies
	WriteU16(output, 0); // branches
	WriteU16(output, 0); // items
	WriteU16(output, 0); // sprites
	WriteU16(output, 0); // hit tests
	WriteU32(output, 0); // strings
	return output;
}
}

FGUI_TEST(PackageParserAcceptsMinimalVersionTwoPackage)
{
	FOwnedBuffer buffer(BuildEmptyPackage());
	auto package = CPackageParser::Parse(buffer);
	FGUI_REQUIRE(package);
	FGUI_CHECK(package.Value().header.id == "PKG00001");
	FGUI_CHECK(package.Value().header.name == "UnitTest");
	FGUI_CHECK(package.Value().header.version == 2);
	FGUI_CHECK(package.Value().items.empty());
	FGUI_CHECK(package.Value().sprites.empty());
	const std::string dump = DumpPackageAsJson(package.Value(), false);
	FGUI_CHECK(dump == "{\"id\":\"PKG00001\",\"name\":\"UnitTest\",\"version\":2,"
		"\"dependencies\":[],\"items\":[],\"sprites\":[]}");
}

FGUI_TEST(PackageDumpEscapesControlCharactersWithoutExceptions)
{
	FPackageData package;
	package.header.id = "quote\"slash\\";
	package.header.name = std::string("line\ncontrol") + static_cast<char>(1);
	package.header.version = 2;
	FGUI_CHECK(DumpPackageAsJson(package, false)
		== "{\"id\":\"quote\\\"slash\\\\\",\"name\":\"line\\ncontrol\\u0001\",\"version\":2,"
			"\"dependencies\":[],\"items\":[],\"sprites\":[]}");
}

FGUI_TEST(PackageParserRejectsBadMagic)
{
	std::vector<uint8_t> bytes = BuildEmptyPackage();
	bytes[0] = 0;
	FOwnedBuffer buffer(std::move(bytes));
	auto package = CPackageParser::Parse(buffer);
	FGUI_CHECK(!package);
	FGUI_CHECK(package.Error().code == EFuiErrorCode::InvalidMagic);
}

FGUI_TEST(PackageParserRejectsCompressedPackageExplicitly)
{
	FOwnedBuffer buffer(BuildEmptyPackage(true));
	auto package = CPackageParser::Parse(buffer);
	FGUI_CHECK(!package);
	FGUI_CHECK(package.Error().code == EFuiErrorCode::UnsupportedCompression);
}

FGUI_TEST(PackageParserRejectsEmptyPackageId)
{
	FOwnedBuffer buffer(BuildEmptyPackage(false, {}));
	auto package = CPackageParser::Parse(buffer);
	FGUI_CHECK(!package);
	FGUI_CHECK(package.Error().code == EFuiErrorCode::MalformedRecord);
	FGUI_CHECK(package.Error().offset == sizeof(uint32_t) + sizeof(int32_t) + sizeof(uint8_t));
}

FGUI_TEST(PackageParserReplaceAndWarnReportsHeaderUtf8Offset)
{
	std::vector<uint8_t> bytes = BuildEmptyPackage();
	bytes[21] = 0xff;
	FOwnedBuffer buffer(std::move(bytes));
	std::vector<FFuiError> warnings;
	FPackageParserOptions options;
	options.utf8Policy = EUtf8Policy::ReplaceAndWarn;
	options.pWarnings = &warnings;

	auto package = CPackageParser::Parse(buffer, options);
	FGUI_REQUIRE(package);
	FGUI_REQUIRE(warnings.size() == 1);
	FGUI_CHECK(warnings[0].code == EFuiErrorCode::InvalidUtf8);
	FGUI_CHECK(warnings[0].offset == 21);
	FGUI_CHECK(package.Value().header.name.substr(0, 3) == "\xef\xbf\xbd");
}

FGUI_TEST(PackageParserRejectsTruncatedBlockTable)
{
	std::vector<uint8_t> bytes = BuildEmptyPackage();
	bytes.resize(bytes.size() - 12);
	FOwnedBuffer buffer(std::move(bytes));
	auto package = CPackageParser::Parse(buffer);
	FGUI_CHECK(!package);
}
}
