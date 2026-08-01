#pragma once

#include "../Foundation/PlatformServices.h"

#include <cstddef>
#include <string>
#include <vector>

namespace Cry::FairyGUI
{
struct FTextLayoutStyle
{
	std::string fontFamily;
	float fontSize = 16.0f;
	FColor color;
	bool bold = false;
	bool italic = false;
	bool underline = false;
};

struct FTextLayoutRun
{
	std::string text;
	FTextLayoutStyle style;
	FTextureHandle inlineTexture = 0;
	FRect inlineUv = { 0.0f, 0.0f, 1.0f, 1.0f };
	FVec2 inlineSize;
	bool inlineDisplayObject = false;
};

struct FPlacedTextGlyph
{
	IFontBackend::FGlyph glyph;
	FTextLayoutStyle style;
	uint32_t codepoint = 0;
	size_t textIndex = 0;
	size_t textLength = 1;
	float x = 0.0f;
	float y = 0.0f;
	float baseline = 0.0f;
	FVec2 shapingOffset;
	float advance = 0.0f;
	size_t line = 0;
	bool inlineImage = false;
	bool rightToLeft = false;
	size_t inlineRunIndex = static_cast<size_t>(-1);
	bool inlineDisplayObject = false;
};

struct FTextLayoutLine
{
	float width = 0.0f;
	float height = 0.0f;
	float baseline = 0.0f;
	float visualTop = 0.0f;
	float visualBottom = 0.0f;
	bool hasVisualBounds = false;
};

struct FTextLayoutResult
{
	std::vector<FPlacedTextGlyph> glyphs;
	std::vector<FTextLayoutLine> lines;
	float height = 0.0f;
};

class CTextLayout
{
public:
	static bool Build(const std::vector<FTextLayoutRun>& runs, IFontBackend& backend,
		float maximumWidth, bool singleLine, float letterSpacing, float lineSpacing,
		FTextLayoutResult& output);
};
}
