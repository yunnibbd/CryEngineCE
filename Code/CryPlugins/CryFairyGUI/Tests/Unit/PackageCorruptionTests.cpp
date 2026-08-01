#include "TestAssets.h"
#include "TestHarness.h"

#include "Format/PackageParser.h"

#include <cstdint>
#include <vector>

namespace Cry::FairyGUI::Tests
{
using namespace Format;

namespace
{
bool HasValidIndexes(const FPackageData& package)
{
	for (const auto& pair : package.itemById)
	{
		if (pair.second >= package.items.size()) return false;
	}
	for (const auto& pair : package.itemByName)
	{
		if (pair.second >= package.items.size()) return false;
	}
	return true;
}
}

FGUI_TEST(PinnedJoystickFixtureMatchesExportContract)
{
	const std::vector<uint8_t> bytes = LoadBase64Fixture("joystick.fui.b64");
	FGUI_REQUIRE(bytes.size() == 1214u);
	FGUI_CHECK(Sha256Hex(bytes) == "ec241eb647c17356efe745a8d1c5e4fc99759ead20faef298cfe1ef83fd6fc50");
	const auto package = CPackageParser::Parse(FOwnedBuffer(bytes), { {}, EUtf8Policy::Strict, "fixture://joystick.fui" });
	FGUI_REQUIRE(package);
	FGUI_CHECK(package.Value().header.version == 2);
	FGUI_CHECK(!package.Value().header.compressed);
	FGUI_CHECK(package.Value().header.name == "Joystick");
	FGUI_CHECK(package.Value().FindItemById("iitt1") != nullptr);
	FGUI_CHECK(package.Value().itemByName.find("Main") != package.Value().itemByName.end());
	FGUI_CHECK(HasValidIndexes(package.Value()));
}

FGUI_TEST(PackageParserRejectsUnknownFixtureVersion)
{
	std::vector<uint8_t> bytes = LoadBase64Fixture("joystick.fui.b64");
	FGUI_REQUIRE(bytes.size() > 8u);
	bytes[4] = 0x7fu;
	bytes[5] = 0xffu;
	bytes[6] = 0xffu;
	bytes[7] = 0xffu;
	const auto package = CPackageParser::Parse(FOwnedBuffer(std::move(bytes)));
	FGUI_CHECK(!package);
	FGUI_CHECK(package.Error().code == EFuiErrorCode::UnsupportedVersion);
}

FGUI_TEST(PackageParserRejectsInvalidUtf8InFixtureHeader)
{
	std::vector<uint8_t> bytes = LoadBase64Fixture("joystick.fui.b64");
	FGUI_REQUIRE(bytes.size() > 21u);
	bytes[21] = 0xc0u;
	const auto package = CPackageParser::Parse(FOwnedBuffer(std::move(bytes)));
	FGUI_CHECK(!package);
	FGUI_CHECK(package.Error().code == EFuiErrorCode::InvalidUtf8);
}

FGUI_TEST(PackageParserSurvivesEveryFixtureTruncation)
{
	const std::vector<uint8_t> bytes = LoadBase64Fixture("joystick.fui.b64");
	FGUI_REQUIRE(!bytes.empty());
	for (size_t size = 0; size < bytes.size(); ++size)
	{
		std::vector<uint8_t> truncated(bytes.begin(), bytes.begin() + size);
		const auto package = CPackageParser::Parse(FOwnedBuffer(std::move(truncated)));
		if (package)
		{
			FGUI_CHECK(HasValidIndexes(package.Value()));
		}
	}
}

FGUI_TEST(PackageParserSurvivesDeterministicMutationCorpus)
{
	const std::vector<uint8_t> original = LoadBase64Fixture("joystick.fui.b64");
	FGUI_REQUIRE(!original.empty());
	uint32_t state = 0x4f1bbc15u;
	for (uint32_t iteration = 0; iteration < 4096u; ++iteration)
	{
		std::vector<uint8_t> mutated = original;
		const uint32_t mutationCount = 1u + (iteration & 3u);
		for (uint32_t mutation = 0; mutation < mutationCount; ++mutation)
		{
			state = state * 1664525u + 1013904223u;
			const size_t offset = static_cast<size_t>(state) % mutated.size();
			state = state * 1664525u + 1013904223u;
			mutated[offset] ^= static_cast<uint8_t>(1u << (state & 7u));
		}
		const auto package = CPackageParser::Parse(FOwnedBuffer(std::move(mutated)));
		if (package)
		{
			FGUI_CHECK(HasValidIndexes(package.Value()));
		}
	}
}
}
