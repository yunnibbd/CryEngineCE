#pragma once

#include "Core/UITypes.h"
#include "Core/UIGeometry.h"

#include <ft2build.h>
#include FT_FREETYPE_H

#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace CryUI
{

struct FUITextStyle
{
	std::string fontName;
	float fontSize = 18.0f;
	FColor color = FColor(1.0f, 1.0f, 1.0f, 1.0f);

	bool multiline = true;
	bool wrap = false;

	float charWidthScale = 1.0f;
	bool proportional = true;
};

class CUIFontService
{
public:
	static CUIFontService& Get();

	CUIFontService();
	~CUIFontService();

	CUIFontService(const CUIFontService&) = delete;
	CUIFontService& operator=(const CUIFontService&) = delete;

	bool Initialize();
	void Shutdown();

	// 清空 atlas 和 glyph cache，但保留已注册 font face
	void Reset();

	bool RegisterFontFromFile(const std::string& fontName, const std::string& cryPakPath);
	bool HasFont(const std::string& fontName) const;

	void SetDefaultFontName(const std::string& fontName);
	const std::string& GetDefaultFontName() const;

	FVector2f MeasureText(
		const std::string& text,
		const FUITextStyle& style,
		float wrapWidth = 0.0f);

	std::string WrapText(
		const std::string& text,
		const FUITextStyle& style,
		float wrapWidth);

	void DrawText(
		const FRect& rect,
		const std::string& text,
		const FUITextStyle& style,
		const FRect* pClipRect = nullptr);

	std::string FitTextWithEllipsis(
		const std::string& text,
		const FUITextStyle& style,
		float maxWidth);

private:
	struct SGlyph
	{
		uint32_t codepoint = 0;
		uint32_t pixelSize = 0;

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

	struct SFontFace
	{
		std::string name;
		std::vector<unsigned char> bytes;
		FT_Face face = nullptr;
		bool hasKerning = false;

		std::unordered_map<uint64_t, SGlyph> glyphCache;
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
	SFontFace* ResolveFontFace(const std::string& fontName);
	const SFontFace* ResolveFontFace(const std::string& fontName) const;

	bool LoadFileBytes(const std::string& cryPakPath, std::vector<unsigned char>& outBytes) const;

	void ReleaseAtlasPages();
	void ReleaseFontFaces();

	bool PrepareFaceSize(SFontFace& face, uint32_t pixelSize);
	bool CreateAtlasPage(int minWidth, int minHeight, int& outPageIndex);
	bool AllocateAtlasRegion(int glyphW, int glyphH, int& outPageIndex, int& outX, int& outY);

	SGlyph* GetOrCreateGlyph(SFontFace& face, uint32_t codepoint, uint32_t pixelSize);

	float GetLineAdvance(SFontFace& face, uint32_t pixelSize);
	float GetAscender(SFontFace& face, uint32_t pixelSize);
	float GetKerningAdvance(SFontFace& face, uint32_t pixelSize, uint32_t leftCodepoint, uint32_t rightCodepoint);
	float GetMonospaceAdvance(SFontFace& face, uint32_t pixelSize);
	float GetGlyphAdvanceForLayout(SFontFace& face, SGlyph& glyph, const FUITextStyle& style);
	FVector2f MeasureTextUnwrapped(
		const std::string& text,
		SFontFace& face,
		const FUITextStyle& style,
		uint32_t pixelSize);

public:
	static bool DecodeUtf8(const std::string& text, size_t& ioIndex, uint32_t& outCodepoint);

private:
	static uint32_t ToPixelSize(float fontSize);
	static uint64_t MakeGlyphKey(uint32_t codepoint, uint32_t pixelSize);

	static void AppendUtf8(std::string& out, uint32_t codepoint);

private:
	FT_Library m_ftLibrary = nullptr;
	bool m_initialized = false;

	std::unordered_map<std::string, std::unique_ptr<SFontFace>> m_fonts;
	std::vector<std::unique_ptr<SAtlasPage>> m_atlasPages;

	std::string m_defaultFontName;
	int m_nextAtlasSerial = 1;
};

}