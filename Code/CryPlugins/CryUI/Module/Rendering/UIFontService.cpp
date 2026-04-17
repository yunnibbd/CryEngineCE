#include "StdAfx.h"
#include "UIFontService.h"

#include <CryRenderer/IRenderer.h>
#include <CryRenderer/IRenderAuxGeom.h>
#include <CryRenderer/ITexture.h>
#include <CrySystem/File/ICryPak.h>

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace CryUI
{

static bool IntersectRects(const FRect& a, const FRect& b, FRect& out)
{
	const float x0 = std::max(a.x, b.x);
	const float y0 = std::max(a.y, b.y);
	const float x1 = std::min(a.x + a.w, b.x + b.w);
	const float y1 = std::min(a.y + a.h, b.y + b.h);

	if (x1 <= x0 || y1 <= y0)
	{
		out = FRect(0, 0, 0, 0);
		return false;
	}

	out = FRect(x0, y0, x1 - x0, y1 - y0);
	return true;
}

static bool ClipRectAndUv(
	const FRect& srcRect,
	float inU0, float inV0, float inU1, float inV1,
	const FRect& clipRect,
	FRect& outRect,
	float& outU0, float& outV0, float& outU1, float& outV1)
{
	if (!IntersectRects(srcRect, clipRect, outRect))
	{
		return false;
	}

	if (srcRect.w <= 0.0f || srcRect.h <= 0.0f)
	{
		return false;
	}

	const float du = inU1 - inU0;
	const float dv = inV1 - inV0;

	const float leftT = (outRect.x - srcRect.x) / srcRect.w;
	const float rightT = (outRect.x + outRect.w - srcRect.x) / srcRect.w;
	const float topT = (outRect.y - srcRect.y) / srcRect.h;
	const float bottomT = (outRect.y + outRect.h - srcRect.y) / srcRect.h;

	outU0 = inU0 + du * leftT;
	outU1 = inU0 + du * rightT;
	outV0 = inV0 + dv * topT;
	outV1 = inV0 + dv * bottomT;

	return true;
}

static uint32 PackColorABGR(const FColor& color)
{
	const uint8 a = static_cast<uint8>(std::max(0.0f, std::min(color.a, 1.0f)) * 255.0f);
	const uint8 r = static_cast<uint8>(std::max(0.0f, std::min(color.r, 1.0f)) * 255.0f);
	const uint8 g = static_cast<uint8>(std::max(0.0f, std::min(color.g, 1.0f)) * 255.0f);
	const uint8 b = static_cast<uint8>(std::max(0.0f, std::min(color.b, 1.0f)) * 255.0f);

	return ColorB(r, g, b, a).pack_abgr8888();
}

static void EmitTexturedQuad(
	SVF_P3F_C4B_T2F* pVertex,
	const FRect& rect,
	float u0, float v0, float u1, float v1,
	uint32 packedColor)
{
	const Vec3 p0(rect.x, rect.y, 1.0f);
	const Vec3 p2(rect.x + rect.w, rect.y + rect.h, 1.0f);
	const Vec3 p1(p2.x, p0.y, p0.z);
	const Vec3 p3(p0.x, p2.y, p0.z);

	pVertex[0].xyz = p0;
	pVertex[0].color.dcolor = packedColor;
	pVertex[0].st = Vec2(u0, v0);

	pVertex[1].xyz = p1;
	pVertex[1].color.dcolor = packedColor;
	pVertex[1].st = Vec2(u1, v0);

	pVertex[2].xyz = p2;
	pVertex[2].color.dcolor = packedColor;
	pVertex[2].st = Vec2(u1, v1);

	pVertex[3].xyz = p2;
	pVertex[3].color.dcolor = packedColor;
	pVertex[3].st = Vec2(u1, v1);

	pVertex[4].xyz = p3;
	pVertex[4].color.dcolor = packedColor;
	pVertex[4].st = Vec2(u0, v1);

	pVertex[5].xyz = p0;
	pVertex[5].color.dcolor = packedColor;
	pVertex[5].st = Vec2(u0, v0);
}

CUIFontService& CUIFontService::Get()
{
	static CUIFontService s_instance;
	return s_instance;
}

CUIFontService::CUIFontService() = default;

CUIFontService::~CUIFontService()
{
	Shutdown();
}

bool CUIFontService::Initialize()
{
	if (m_initialized)
	{
		return true;
	}

	if (FT_Init_FreeType(&m_ftLibrary) != 0)
	{
		CryLogAlways("[CryUI] FreeType init failed");
		return false;
	}

	m_initialized = true;
	return true;
}

void CUIFontService::Shutdown()
{
	ReleaseAtlasPages();
	ReleaseFontFaces();

	if (m_ftLibrary)
	{
		FT_Done_FreeType(m_ftLibrary);
		m_ftLibrary = nullptr;
	}

	m_initialized = false;
	m_defaultFontName.clear();
	m_nextAtlasSerial = 1;
}

void CUIFontService::Reset()
{
	ReleaseAtlasPages();

	for (auto& it : m_fonts)
	{
		if (it.second)
		{
			it.second->glyphCache.clear();
		}
	}
}

void CUIFontService::ReleaseAtlasPages()
{
	if (gEnv && gEnv->pRenderer)
	{
		for (auto& page : m_atlasPages)
		{
			if (page && page->textureId > 0)
			{
				gEnv->pRenderer->RemoveTexture(static_cast<unsigned int>(page->textureId));
			}
		}
	}

	m_atlasPages.clear();
	m_nextAtlasSerial = 1;
}

void CUIFontService::ReleaseFontFaces()
{
	for (auto& it : m_fonts)
	{
		if (it.second && it.second->face)
		{
			FT_Done_Face(it.second->face);
			it.second->face = nullptr;
		}
	}

	m_fonts.clear();
}

bool CUIFontService::LoadFileBytes(const std::string& cryPakPath, std::vector<unsigned char>& outBytes) const
{
	outBytes.clear();

	if (!gEnv || !gEnv->pCryPak || cryPakPath.empty())
	{
		return false;
	}

	FILE* pFile = gEnv->pCryPak->FOpen(cryPakPath.c_str(), "rb");
	if (!pFile)
	{
		CryLogAlways("[CryUI] Failed to open font file via CryPak: %s", cryPakPath.c_str());
		return false;
	}

	const size_t fileSize = gEnv->pCryPak->FGetSize(pFile);
	if (fileSize == 0)
	{
		gEnv->pCryPak->FClose(pFile);
		CryLogAlways("[CryUI] Empty font file: %s", cryPakPath.c_str());
		return false;
	}

	outBytes.resize(fileSize);

	const size_t readSize = gEnv->pCryPak->FReadRaw(outBytes.data(), 1, fileSize, pFile);
	gEnv->pCryPak->FClose(pFile);

	if (readSize != fileSize)
	{
		outBytes.clear();
		CryLogAlways("[CryUI] Failed to read full font file: %s", cryPakPath.c_str());
		return false;
	}

	return true;
}

bool CUIFontService::RegisterFontFromFile(const std::string& fontName, const std::string& cryPakPath)
{
	if (fontName.empty() || cryPakPath.empty())
	{
		return false;
	}

	if (!Initialize())
	{
		return false;
	}

	std::vector<unsigned char> bytes;
	if (!LoadFileBytes(cryPakPath, bytes))
	{
		return false;
	}

	std::unique_ptr<SFontFace> fontFace(new SFontFace());
	fontFace->name = fontName;
	fontFace->bytes = std::move(bytes);

	if (FT_New_Memory_Face(
		m_ftLibrary,
		reinterpret_cast<const FT_Byte*>(fontFace->bytes.data()),
		static_cast<FT_Long>(fontFace->bytes.size()),
		0,
		&fontFace->face) != 0)
	{
		CryLogAlways("[CryUI] FT_New_Memory_Face failed: %s", cryPakPath.c_str());
		return false;
	}

	fontFace->hasKerning = FT_HAS_KERNING(fontFace->face) != 0;

	auto existing = m_fonts.find(fontName);
	if (existing != m_fonts.end())
	{
		if (existing->second && existing->second->face)
		{
			FT_Done_Face(existing->second->face);
			existing->second->face = nullptr;
		}
		m_fonts.erase(existing);
	}

	m_fonts[fontName] = std::move(fontFace);

	if (m_defaultFontName.empty())
	{
		m_defaultFontName = fontName;
	}

	// face 变化后把 atlas/glyph cache 也重置，避免旧字形继续引用旧纹理页
	Reset();

	CryLogAlways("[CryUI] Registered FreeType font: %s <- %s", fontName.c_str(), cryPakPath.c_str());
	return true;
}

bool CUIFontService::HasFont(const std::string& fontName) const
{
	return m_fonts.find(fontName) != m_fonts.end();
}

void CUIFontService::SetDefaultFontName(const std::string& fontName)
{
	if (!fontName.empty())
	{
		m_defaultFontName = fontName;
	}
}

const std::string& CUIFontService::GetDefaultFontName() const
{
	return m_defaultFontName;
}

CUIFontService::SFontFace* CUIFontService::ResolveFontFace(const std::string& fontName)
{
	const std::string key = !fontName.empty() ? fontName : m_defaultFontName;

	auto it = m_fonts.find(key);
	if (it != m_fonts.end())
	{
		return it->second.get();
	}

	if (!m_fonts.empty())
	{
		return m_fonts.begin()->second.get();
	}

	return nullptr;
}

const CUIFontService::SFontFace* CUIFontService::ResolveFontFace(const std::string& fontName) const
{
	const std::string key = !fontName.empty() ? fontName : m_defaultFontName;

	auto it = m_fonts.find(key);
	if (it != m_fonts.end())
	{
		return it->second.get();
	}

	if (!m_fonts.empty())
	{
		return m_fonts.begin()->second.get();
	}

	return nullptr;
}

uint32_t CUIFontService::ToPixelSize(float fontSize)
{
	return static_cast<uint32_t>(std::max(1.0f, std::round(fontSize)));
}

uint64_t CUIFontService::MakeGlyphKey(uint32_t codepoint, uint32_t pixelSize)
{
	return (static_cast<uint64_t>(pixelSize) << 32) | static_cast<uint64_t>(codepoint);
}

bool CUIFontService::PrepareFaceSize(SFontFace& face, uint32_t pixelSize)
{
	if (!face.face)
	{
		return false;
	}

	return FT_Set_Pixel_Sizes(face.face, 0, pixelSize) == 0;
}

bool CUIFontService::CreateAtlasPage(int minWidth, int minHeight, int& outPageIndex)
{
	outPageIndex = -1;

	if (!gEnv || !gEnv->pRenderer)
	{
		return false;
	}

	const int pageWidth = std::max(1024, minWidth + 4);
	const int pageHeight = std::max(1024, minHeight + 4);

	std::vector<unsigned char> zeroData(static_cast<size_t>(pageWidth) * static_cast<size_t>(pageHeight), 0);

	const int textureId = gEnv->pRenderer->FontCreateTexture(
		pageWidth,
		pageHeight,
		zeroData.data(),
		eTF_A8,
		false);

	if (textureId <= 0)
	{
		CryLogAlways("[CryUI] FontCreateTexture failed");
		return false;
	}

	std::unique_ptr<SAtlasPage> page(new SAtlasPage());
	page->textureId = textureId;
	page->width = pageWidth;
	page->height = pageHeight;
	page->penX = 1;
	page->penY = 1;
	page->rowHeight = 0;

	m_atlasPages.push_back(std::move(page));
	outPageIndex = static_cast<int>(m_atlasPages.size()) - 1;
	return true;
}

bool CUIFontService::AllocateAtlasRegion(int glyphW, int glyphH, int& outPageIndex, int& outX, int& outY)
{
	outPageIndex = -1;
	outX = 0;
	outY = 0;

	const int allocW = std::max(1, glyphW) + 2;
	const int allocH = std::max(1, glyphH) + 2;

	for (size_t i = 0; i < m_atlasPages.size(); ++i)
	{
		SAtlasPage& page = *m_atlasPages[i];

		int penX = page.penX;
		int penY = page.penY;
		int rowHeight = page.rowHeight;

		if (penX + allocW > page.width)
		{
			penX = 1;
			penY += rowHeight;
			rowHeight = 0;
		}

		if (penY + allocH > page.height)
		{
			continue;
		}

		outPageIndex = static_cast<int>(i);
		outX = penX + 1;
		outY = penY + 1;

		page.penX = penX + allocW;
		page.penY = penY;
		page.rowHeight = std::max(rowHeight, allocH);

		return true;
	}

	if (!CreateAtlasPage(allocW, allocH, outPageIndex))
	{
		return false;
	}

	SAtlasPage& page = *m_atlasPages[outPageIndex];
	outX = 2;
	outY = 2;
	page.penX = 1 + allocW;
	page.penY = 1;
	page.rowHeight = allocH;

	return true;
}

CUIFontService::SGlyph* CUIFontService::GetOrCreateGlyph(SFontFace& face, uint32_t codepoint, uint32_t pixelSize)
{
	const uint64_t key = MakeGlyphKey(codepoint, pixelSize);

	auto cached = face.glyphCache.find(key);
	if (cached != face.glyphCache.end())
	{
		return &cached->second;
	}

	SGlyph glyph;
	glyph.codepoint = codepoint;
	glyph.pixelSize = pixelSize;

	if (!PrepareFaceSize(face, pixelSize))
	{
		face.glyphCache[key] = glyph;
		return &face.glyphCache[key];
	}

	FT_UInt glyphIndex = FT_Get_Char_Index(face.face, static_cast<FT_ULong>(codepoint));
	if (glyphIndex == 0 && codepoint != static_cast<uint32_t>('?'))
	{
		glyphIndex = FT_Get_Char_Index(face.face, static_cast<FT_ULong>('?'));
	}

	if (glyphIndex == 0)
	{
		face.glyphCache[key] = glyph;
		return &face.glyphCache[key];
	}

	if (FT_Load_Glyph(face.face, glyphIndex, FT_LOAD_DEFAULT) != 0)
	{
		face.glyphCache[key] = glyph;
		return &face.glyphCache[key];
	}

	FT_GlyphSlot slot = face.face->glyph;

	glyph.advanceX = static_cast<float>(slot->advance.x >> 6);

	if (slot->format != FT_GLYPH_FORMAT_BITMAP)
	{
		if (FT_Render_Glyph(slot, FT_RENDER_MODE_NORMAL) != 0)
		{
			face.glyphCache[key] = glyph;
			return &face.glyphCache[key];
		}
	}

	const FT_Bitmap& bitmap = slot->bitmap;

	glyph.width = static_cast<int>(bitmap.width);
	glyph.height = static_cast<int>(bitmap.rows);
	glyph.bearingX = slot->bitmap_left;
	glyph.bearingY = slot->bitmap_top;

	if (glyph.width > 0 && glyph.height > 0)
	{
		int pageIndex = -1;
		int dstX = 0;
		int dstY = 0;

		if (!AllocateAtlasRegion(glyph.width, glyph.height, pageIndex, dstX, dstY))
		{
			face.glyphCache[key] = glyph;
			return &face.glyphCache[key];
		}

		std::vector<unsigned char> alphaData(static_cast<size_t>(glyph.width) * static_cast<size_t>(glyph.height), 0);

		const int srcPitchAbs = std::abs(bitmap.pitch);

		for (int row = 0; row < glyph.height; ++row)
		{
			const unsigned char* srcRow = nullptr;

			if (bitmap.pitch >= 0)
			{
				srcRow = bitmap.buffer + row * srcPitchAbs;
			}
			else
			{
				srcRow = bitmap.buffer + (glyph.height - 1 - row) * srcPitchAbs;
			}

			unsigned char* dstRow = alphaData.data() + static_cast<size_t>(row) * static_cast<size_t>(glyph.width);
			std::memcpy(dstRow, srcRow, static_cast<size_t>(glyph.width));
		}

		SAtlasPage& page = *m_atlasPages[pageIndex];
		const bool updated = gEnv->pRenderer->FontUpdateTexture(
			page.textureId,
			dstX,
			dstY,
			glyph.width,
			glyph.height,
			alphaData.data());

		if (!updated)
		{
			CryLogAlways("[CryUI] FontUpdateTexture failed");
		}

		glyph.atlasPageIndex = pageIndex;

		glyph.u0 = static_cast<float>(dstX) / static_cast<float>(page.width);
		glyph.v0 = static_cast<float>(dstY) / static_cast<float>(page.height);
		glyph.u1 = static_cast<float>(dstX + glyph.width) / static_cast<float>(page.width);
		glyph.v1 = static_cast<float>(dstY + glyph.height) / static_cast<float>(page.height);
	}

	face.glyphCache[key] = glyph;
	return &face.glyphCache[key];
}

float CUIFontService::GetLineAdvance(SFontFace& face, uint32_t pixelSize)
{
	if (!PrepareFaceSize(face, pixelSize))
	{
		return static_cast<float>(pixelSize);
	}

	const float h = static_cast<float>(face.face->size->metrics.height >> 6);
	return std::max(h, static_cast<float>(pixelSize));
}

float CUIFontService::GetAscender(SFontFace& face, uint32_t pixelSize)
{
	if (!PrepareFaceSize(face, pixelSize))
	{
		return static_cast<float>(pixelSize);
	}

	return static_cast<float>(face.face->size->metrics.ascender >> 6);
}

float CUIFontService::GetKerningAdvance(SFontFace& face, uint32_t pixelSize, uint32_t leftCodepoint, uint32_t rightCodepoint)
{
	if (!face.hasKerning || leftCodepoint == 0 || rightCodepoint == 0)
	{
		return 0.0f;
	}

	if (!PrepareFaceSize(face, pixelSize))
	{
		return 0.0f;
	}

	const FT_UInt leftIndex = FT_Get_Char_Index(face.face, static_cast<FT_ULong>(leftCodepoint));
	const FT_UInt rightIndex = FT_Get_Char_Index(face.face, static_cast<FT_ULong>(rightCodepoint));

	if (leftIndex == 0 || rightIndex == 0)
	{
		return 0.0f;
	}

	FT_Vector kerning;
	kerning.x = 0;
	kerning.y = 0;

	if (FT_Get_Kerning(face.face, leftIndex, rightIndex, FT_KERNING_DEFAULT, &kerning) != 0)
	{
		return 0.0f;
	}

	return static_cast<float>(kerning.x >> 6);
}

float CUIFontService::GetMonospaceAdvance(SFontFace& face, uint32_t pixelSize)
{
	SGlyph* pGlyph = GetOrCreateGlyph(face, static_cast<uint32_t>('M'), pixelSize);
	if (pGlyph && pGlyph->advanceX > 0.0f)
	{
		return pGlyph->advanceX;
	}

	return static_cast<float>(pixelSize) * 0.6f;
}

float CUIFontService::GetGlyphAdvanceForLayout(SFontFace& face, SGlyph& glyph, const FUITextStyle& style)
{
	float adv = glyph.advanceX;

	if (!style.proportional)
	{
		adv = GetMonospaceAdvance(face, glyph.pixelSize);
	}

	adv *= std::max(0.1f, style.charWidthScale);
	return adv;
}

bool CUIFontService::DecodeUtf8(const std::string& text, size_t& ioIndex, uint32_t& outCodepoint)
{
	outCodepoint = 0;

	if (ioIndex >= text.size())
	{
		return false;
	}

	const unsigned char c0 = static_cast<unsigned char>(text[ioIndex]);

	if (c0 < 0x80)
	{
		outCodepoint = c0;
		++ioIndex;
		return true;
	}

	if ((c0 & 0xE0) == 0xC0 && ioIndex + 1 < text.size())
	{
		const unsigned char c1 = static_cast<unsigned char>(text[ioIndex + 1]);
		outCodepoint = ((c0 & 0x1F) << 6) | (c1 & 0x3F);
		ioIndex += 2;
		return true;
	}

	if ((c0 & 0xF0) == 0xE0 && ioIndex + 2 < text.size())
	{
		const unsigned char c1 = static_cast<unsigned char>(text[ioIndex + 1]);
		const unsigned char c2 = static_cast<unsigned char>(text[ioIndex + 2]);
		outCodepoint = ((c0 & 0x0F) << 12) | ((c1 & 0x3F) << 6) | (c2 & 0x3F);
		ioIndex += 3;
		return true;
	}

	if ((c0 & 0xF8) == 0xF0 && ioIndex + 3 < text.size())
	{
		const unsigned char c1 = static_cast<unsigned char>(text[ioIndex + 1]);
		const unsigned char c2 = static_cast<unsigned char>(text[ioIndex + 2]);
		const unsigned char c3 = static_cast<unsigned char>(text[ioIndex + 3]);
		outCodepoint = ((c0 & 0x07) << 18) | ((c1 & 0x3F) << 12) | ((c2 & 0x3F) << 6) | (c3 & 0x3F);
		ioIndex += 4;
		return true;
	}

	outCodepoint = static_cast<uint32_t>('?');
	++ioIndex;
	return true;
}

void CUIFontService::AppendUtf8(std::string& out, uint32_t codepoint)
{
	if (codepoint <= 0x7F)
	{
		out.push_back(static_cast<char>(codepoint));
	}
	else if (codepoint <= 0x7FF)
	{
		out.push_back(static_cast<char>(0xC0 | ((codepoint >> 6) & 0x1F)));
		out.push_back(static_cast<char>(0x80 | (codepoint & 0x3F)));
	}
	else if (codepoint <= 0xFFFF)
	{
		out.push_back(static_cast<char>(0xE0 | ((codepoint >> 12) & 0x0F)));
		out.push_back(static_cast<char>(0x80 | ((codepoint >> 6) & 0x3F)));
		out.push_back(static_cast<char>(0x80 | (codepoint & 0x3F)));
	}
	else
	{
		out.push_back(static_cast<char>(0xF0 | ((codepoint >> 18) & 0x07)));
		out.push_back(static_cast<char>(0x80 | ((codepoint >> 12) & 0x3F)));
		out.push_back(static_cast<char>(0x80 | ((codepoint >> 6) & 0x3F)));
		out.push_back(static_cast<char>(0x80 | (codepoint & 0x3F)));
	}
}

std::string CUIFontService::WrapText(
	const std::string& text,
	const FUITextStyle& style,
	float wrapWidth)
{
	if (text.empty() || !style.wrap || wrapWidth <= 0.0f)
	{
		return text;
	}

	SFontFace* pFace = ResolveFontFace(style.fontName);
	if (!pFace)
	{
		return text;
	}

	const uint32_t pixelSize = ToPixelSize(style.fontSize);

	std::string wrapped;
	wrapped.reserve(text.size() + 16);

	float lineWidth = 0.0f;
	uint32_t prevCodepoint = 0;
	size_t index = 0;

	while (index < text.size())
	{
		uint32_t cp = 0;
		if (!DecodeUtf8(text, index, cp))
		{
			break;
		}

		if (cp == '\r')
		{
			continue;
		}

		if (cp == '\n')
		{
			wrapped.push_back('\n');
			lineWidth = 0.0f;
			prevCodepoint = 0;
			continue;
		}

		SGlyph* pGlyph = GetOrCreateGlyph(*pFace, cp, pixelSize);
		if (!pGlyph)
		{
			continue;
		}

		float kern = 0.0f;
		if (prevCodepoint != 0)
		{
			kern = GetKerningAdvance(*pFace, pixelSize, prevCodepoint, cp) * std::max(0.1f, style.charWidthScale);
		}

		const float adv = GetGlyphAdvanceForLayout(*pFace, *pGlyph, style);
		const float candidateWidth = lineWidth + kern + adv;

		if (lineWidth > 0.0f && candidateWidth > wrapWidth)
		{
			wrapped.push_back('\n');
			lineWidth = 0.0f;
			prevCodepoint = 0;
			kern = 0.0f;
		}

		AppendUtf8(wrapped, cp);
		lineWidth += kern + adv;
		prevCodepoint = cp;
	}

	return wrapped;
}

FVector2f CUIFontService::MeasureTextUnwrapped(
	const std::string& text,
	SFontFace& face,
	const FUITextStyle& style,
	uint32_t pixelSize)
{
	if (text.empty())
	{
		return FVector2f(0.0f, std::max(1.0f, style.fontSize));
	}

	const float lineAdvance = GetLineAdvance(face, pixelSize);

	float penX = 0.0f;
	float maxX = 0.0f;
	float totalHeight = lineAdvance;

	uint32_t prevCodepoint = 0;
	size_t index = 0;

	while (index < text.size())
	{
		uint32_t cp = 0;
		if (!DecodeUtf8(text, index, cp))
		{
			break;
		}

		if (cp == '\r')
		{
			continue;
		}

		if (cp == '\n')
		{
			maxX = std::max(maxX, penX);
			penX = 0.0f;
			totalHeight += lineAdvance;
			prevCodepoint = 0;
			continue;
		}

		SGlyph* pGlyph = GetOrCreateGlyph(face, cp, pixelSize);
		if (!pGlyph)
		{
			continue;
		}

		if (prevCodepoint != 0)
		{
			penX += GetKerningAdvance(face, pixelSize, prevCodepoint, cp) * std::max(0.1f, style.charWidthScale);
		}

		penX += GetGlyphAdvanceForLayout(face, *pGlyph, style);
		maxX = std::max(maxX, penX);
		prevCodepoint = cp;
	}

	return FVector2f(maxX, std::max(totalHeight, lineAdvance));
}

FVector2f CUIFontService::MeasureText(
	const std::string& text,
	const FUITextStyle& style,
	float wrapWidth)
{
	SFontFace* pFace = ResolveFontFace(style.fontName);
	if (!pFace)
	{
		const float width = static_cast<float>(text.length()) * (style.fontSize * 0.55f) * std::max(0.1f, style.charWidthScale);
		const float height = std::max(style.fontSize, 1.0f);
		return FVector2f(width, height);
	}

	const uint32_t pixelSize = ToPixelSize(style.fontSize);

	if (style.wrap && wrapWidth > 0.0f)
	{
		const std::string wrapped = WrapText(text, style, wrapWidth);
		return MeasureTextUnwrapped(wrapped, *pFace, style, pixelSize);
	}

	return MeasureTextUnwrapped(text, *pFace, style, pixelSize);
}

void CUIFontService::DrawText(
	const FRect& rect,
	const std::string& text,
	const FUITextStyle& style,
	const FRect* pClipRect)
{
	if (text.empty() || !gEnv || !gEnv->pRenderer)
	{
		return;
	}

	SFontFace* pFace = ResolveFontFace(style.fontName);
	if (!pFace)
	{
		return;
	}

	IRenderAuxGeom* pAux = IRenderAuxGeom::GetAux();
	if (!pAux)
	{
		return;
	}

	const uint32_t pixelSize = ToPixelSize(style.fontSize);
	const std::string finalText = (style.wrap && rect.w > 0.0f)
		? WrapText(text, style, rect.w)
		: text;

	const float ascender = GetAscender(*pFace, pixelSize);
	const float lineAdvance = GetLineAdvance(*pFace, pixelSize);

	float penX = rect.x;
	float baselineY = rect.y + ascender;

	uint32_t prevCodepoint = 0;
	const uint32 packedColor = PackColorABGR(style.color);

	SAuxGeomRenderFlags oldFlags = pAux->GetRenderFlags();
	SAuxGeomRenderFlags newFlags(e_Def2DImageRenderflags);
	newFlags.SetAlphaBlendMode(e_AlphaBlended);
	newFlags.SetCullMode(e_CullModeNone);
	newFlags.SetDepthTestFlag(e_DepthTestOff);
	newFlags.SetDepthWriteFlag(e_DepthWriteOff);
	pAux->SetRenderFlags(newFlags);

	size_t index = 0;
	while (index < finalText.size())
	{
		uint32_t cp = 0;
		if (!DecodeUtf8(finalText, index, cp))
		{
			break;
		}

		if (cp == '\r')
		{
			continue;
		}

		if (cp == '\n')
		{
			penX = rect.x;
			baselineY += lineAdvance;
			prevCodepoint = 0;
			continue;
		}

		SGlyph* pGlyph = GetOrCreateGlyph(*pFace, cp, pixelSize);
		if (!pGlyph)
		{
			continue;
		}

		if (prevCodepoint != 0)
		{
			penX += GetKerningAdvance(*pFace, pixelSize, prevCodepoint, cp) * std::max(0.1f, style.charWidthScale);
		}

		if (pGlyph->atlasPageIndex >= 0 && pGlyph->width > 0 && pGlyph->height > 0)
		{
			const SAtlasPage& page = *m_atlasPages[pGlyph->atlasPageIndex];

			const FRect glyphRect(
				penX + static_cast<float>(pGlyph->bearingX),
				baselineY - static_cast<float>(pGlyph->bearingY),
				static_cast<float>(pGlyph->width),
				static_cast<float>(pGlyph->height));

			float u0 = pGlyph->u0;
			float v0 = pGlyph->v0;
			float u1 = pGlyph->u1;
			float v1 = pGlyph->v1;
			FRect drawRect = glyphRect;

			if (pClipRect)
			{
				if (!ClipRectAndUv(glyphRect, u0, v0, u1, v1, *pClipRect, drawRect, u0, v0, u1, v1))
				{
					penX += GetGlyphAdvanceForLayout(*pFace, *pGlyph, style);
					prevCodepoint = cp;
					continue;
				}
			}

			pAux->SetTexture(page.textureId);

			SVF_P3F_C4B_T2F* pVertex = pAux->BeginDrawBuffer(6, true);
			if (pVertex)
			{
				EmitTexturedQuad(
					pVertex,
					drawRect,
					u0, v0, u1, v1,
					packedColor);

				pAux->EndDrawBuffer(6);
			}
		}

		penX += GetGlyphAdvanceForLayout(*pFace, *pGlyph, style);
		prevCodepoint = cp;
	}

	pAux->SetTexture(-1);
	pAux->SetRenderFlags(oldFlags);
}

}