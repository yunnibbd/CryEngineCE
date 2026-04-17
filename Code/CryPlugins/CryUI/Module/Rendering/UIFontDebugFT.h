#pragma once

#include "Core/UITypes.h"
#include "Core/UIGeometry.h"

#include <ft2build.h>
#include FT_FREETYPE_H

#include <string>
#include <unordered_map>
#include <vector>
#include <stdint.h>

namespace CryUI
{

class CUIFontDebugFT
{
public:
	CUIFontDebugFT();
	~CUIFontDebugFT();

	CUIFontDebugFT(const CUIFontDebugFT&) = delete;
	CUIFontDebugFT& operator=(const CUIFontDebugFT&) = delete;

	bool Initialize(const char* cryPakFontPath);
	void Shutdown();

	bool IsReady() const;
	const std::string& GetLoadedFontPath() const;

	bool DrawText(
		float x,
		float y,
		const char* utf8Text,
		float pixelSize,
		const FColor& color,
		const FRect* pClipRect = nullptr);

private:
	struct SGlyph
	{
		uint32_t codepoint = 0;
		uint32_t pixelSize = 0;

		FT_UInt glyphIndex = 0;

		int atlasPageIndex = -1;

		int width = 0;
		int height = 0;

		int bearingX = 0;
		int bearingY = 0;

		float advanceX = 0.0f;

		float u0 = 0.0f;
		float v0 = 0.0f;
		float u1 = 0.0f;
		float v1 = 0.0f;
	};

	struct SAtlasPage
	{
		int textureId = 0;

		int width = 0;
		int height = 0;

		int penX = 1;
		int penY = 1;
		int rowHeight = 0;
	};

private:
	bool LoadFileBytes(const char* cryPakFontPath, std::vector<unsigned char>& outBytes) const;

	void ReleaseAtlasPages();
	void ResetGlyphCache();

	bool PrepareFaceSize(uint32_t pixelSize);
	bool CreateAtlasPage(int minWidth, int minHeight, int& outPageIndex);
	bool AllocateAtlasRegion(int glyphW, int glyphH, int& outPageIndex, int& outX, int& outY);

	SGlyph* GetOrCreateGlyph(uint32_t codepoint, uint32_t pixelSize);

	float GetAscender(uint32_t pixelSize);
	float GetLineAdvance(uint32_t pixelSize);
	float GetKerningAdvance(uint32_t pixelSize, FT_UInt leftGlyphIndex, FT_UInt rightGlyphIndex);

	static uint32_t ToPixelSize(float pixelSize);
	static uint64_t MakeGlyphKey(uint32_t codepoint, uint32_t pixelSize);

	static bool DecodeUtf8(const std::string& text, size_t& ioIndex, uint32_t& outCodepoint);
	static bool IntersectRects(const FRect& a, const FRect& b, FRect& out);
	static bool ClipRectAndUv(
		const FRect& srcRect,
		float inU0, float inV0, float inU1, float inV1,
		const FRect& clipRect,
		FRect& outRect,
		float& outU0, float& outV0, float& outU1, float& outV1);

private:
	FT_Library m_ftLibrary = nullptr;
	FT_Face m_face = nullptr;
	bool m_hasKerning = false;

	std::string m_loadedFontPath;
	std::vector<unsigned char> m_fontBytes;

	std::unordered_map<uint64_t, SGlyph> m_glyphCache;
	std::vector<SAtlasPage> m_atlasPages;
	int m_nextAtlasSerial = 1;
};

}