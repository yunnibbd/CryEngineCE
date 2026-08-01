#pragma once

#include "../Foundation/UIMath.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace Cry::FairyGUI
{
struct FUBBStyle
{
	FColor color;
	std::string font;
	float size = 0.0f;
	uint8_t alignment = 0;
	bool bold = false;
	bool italic = false;
	bool underline = false;
};

enum class EUBBRunType : uint8_t
{
	Text,
	Image
};

struct FUBBRun
{
	EUBBRunType type = EUBBRunType::Text;
	std::string text;
	std::string link;
	FUBBStyle style;
};

struct FUBBDocument
{
	std::string plainText;
	std::vector<FUBBRun> runs;
};

class CUBBParser
{
public:
	FUBBDocument Parse(const std::string& source, const FUBBStyle& baseStyle = {}) const;

private:
	static bool ParseColor(const std::string& value, FColor& outColor);
	static std::string Lower(std::string value);
};
}
