#pragma once

#include "../Runtime/Foundation/PlatformServices.h"

#include <memory>

struct IUIRenderer;

namespace Cry::FairyGUI
{
class CCryFontBackend final : public IFontBackend
{
public:
	CCryFontBackend();
	~CCryFontBackend() override;
	bool Initialize(IFileSystem& fileSystem, IUIRenderer* pRenderer);
	void Shutdown();
	bool HasGlyph(const char* family, uint32_t codepoint) const override;
	bool GetGlyph(const char* family, float pixelSize, uint32_t codepoint,
		FGlyph& outGlyph) override;
	bool GetStyledGlyph(const char* family, float pixelSize, uint32_t codepoint,
		bool bold, bool italic, FGlyph& outGlyph) override;
	bool ShapeText(const char* family, float pixelSize, std::string_view text,
		ETextDirection direction, std::vector<FShapedGlyph>& outGlyphs) override;
	bool GetGlyphByIndex(FFontFaceHandle face, const char* family, float pixelSize,
		uint32_t glyphIndex, FGlyph& outGlyph) override;
	bool GetStyledGlyphByIndex(FFontFaceHandle face, const char* family, float pixelSize,
		uint32_t glyphIndex, bool bold, bool italic, FGlyph& outGlyph) override;
	float GetAscent(const char* family, float pixelSize) override;
	float GetLineHeight(const char* family, float pixelSize) override;

private:
	struct SImpl;
	std::unique_ptr<SImpl> m_pImpl;
};
}
