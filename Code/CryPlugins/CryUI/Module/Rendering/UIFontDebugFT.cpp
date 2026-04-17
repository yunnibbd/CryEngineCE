#include "StdAfx.h"
#include "UIFontDebugFT.h"

#include <CryRenderer/IRenderer.h>
#include <CryRenderer/IRenderAuxGeom.h>
#include <CrySystem/File/ICryPak.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace CryUI
{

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

CUIFontDebugFT::CUIFontDebugFT() = default;

CUIFontDebugFT::~CUIFontDebugFT()
{
	Shutdown();
}

bool CUIFontDebugFT::LoadFileBytes(const char* cryPakFontPath, std::vector<unsigned char>& outBytes) const
{
	outBytes.clear();

	if (!gEnv || !gEnv->pCryPak || !cryPakFontPath || !cryPakFontPath[0])
	{
		return false;
	}

	FILE* pFile = gEnv->pCryPak->FOpen(cryPakFontPath, "rb");
	if (!pFile)
	{
		CryLogAlways("[CryUI][FTSmoke] Failed to open font file: %s", cryPakFontPath);
		return false;
	}

	const size_t fileSize = gEnv->pCryPak->FGetSize(pFile);
	if (fileSize == 0)
	{
		gEnv->pCryPak->FClose(pFile);
		CryLogAlways("[CryUI][FTSmoke] Empty font file: %s", cryPakFontPath);
		return false;
	}

	outBytes.resize(fileSize);

	const size_t readSize = gEnv->pCryPak->FReadRaw(outBytes.data(), 1, fileSize, pFile);
	gEnv->pCryPak->FClose(pFile);

	if (readSize != fileSize)
	{
		outBytes.clear();
		CryLogAlways("[CryUI][FTSmoke] Failed to read font file: %s", cryPakFontPath);
		return false;
	}

	return true;
}

void CUIFontDebugFT::ReleaseAtlasPages()
{
	if (gEnv && gEnv->pRenderer)
	{
		for (const SAtlasPage& page : m_atlasPages)
		{
			if (page.textureId > 0)
			{
				gEnv->pRenderer->RemoveTexture(static_cast<unsigned int>(page.textureId));
			}
		}
	}

	m_atlasPages.clear();
	m_nextAtlasSerial = 1;
}

void CUIFontDebugFT::ResetGlyphCache()
{
	m_glyphCache.clear();
	ReleaseAtlasPages();
}

bool CUIFontDebugFT::Initialize(const char* cryPakFontPath)
{
	if (!cryPakFontPath || !cryPakFontPath[0])
	{
		return false;
	}

	if (m_face && m_loadedFontPath == cryPakFontPath)
	{
		return true;
	}

	Shutdown();

	if (FT_Init_FreeType(&m_ftLibrary) != 0)
	{
		CryLogAlways("[CryUI][FTSmoke] FT_Init_FreeType failed");
		return false;
	}

	if (!LoadFileBytes(cryPakFontPath, m_fontBytes))
	{
		Shutdown();
		return false;
	}

	if (FT_New_Memory_Face(
		m_ftLibrary,
		reinterpret_cast<const FT_Byte*>(m_fontBytes.data()),
		static_cast<FT_Long>(m_fontBytes.size()),
		0,
		&m_face) != 0)
	{
		CryLogAlways("[CryUI][FTSmoke] FT_New_Memory_Face failed: %s", cryPakFontPath);
		Shutdown();
		return false;
	}

	FT_Select_Charmap(m_face, FT_ENCODING_UNICODE);
	m_hasKerning = FT_HAS_KERNING(m_face) != 0;
	m_loadedFontPath = cryPakFontPath;

	CryLogAlways("[CryUI][FTSmoke] Loaded font: %s", cryPakFontPath);
	return true;
}

void CUIFontDebugFT::Shutdown()
{
	ResetGlyphCache();

	if (m_face)
	{
		FT_Done_Face(m_face);
		m_face = nullptr;
	}

	if (m_ftLibrary)
	{
		FT_Done_FreeType(m_ftLibrary);
		m_ftLibrary = nullptr;
	}

	m_hasKerning = false;
	m_loadedFontPath.clear();
	m_fontBytes.clear();
}

bool CUIFontDebugFT::IsReady() const
{
	return m_face != nullptr && m_ftLibrary != nullptr;
}

const std::string& CUIFontDebugFT::GetLoadedFontPath() const
{
	return m_loadedFontPath;
}

uint32_t CUIFontDebugFT::ToPixelSize(float pixelSize)
{
	return static_cast<uint32_t>(std::max(1.0f, std::round(pixelSize)));
}

uint64_t CUIFontDebugFT::MakeGlyphKey(uint32_t codepoint, uint32_t pixelSize)
{
	return (static_cast<uint64_t>(pixelSize) << 32) | static_cast<uint64_t>(codepoint);
}

bool CUIFontDebugFT::PrepareFaceSize(uint32_t pixelSize)
{
	if (!m_face)
	{
		return false;
	}

	return FT_Set_Pixel_Sizes(m_face, 0, pixelSize) == 0;
}

bool CUIFontDebugFT::CreateAtlasPage(int minWidth, int minHeight, int& outPageIndex)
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
		CryLogAlways("[CryUI][FTSmoke] FontCreateTexture failed");
		return false;
	}

	SAtlasPage page;
	page.textureId = textureId;
	page.width = pageWidth;
	page.height = pageHeight;
	page.penX = 1;
	page.penY = 1;
	page.rowHeight = 0;

	m_atlasPages.push_back(page);
	outPageIndex = static_cast<int>(m_atlasPages.size()) - 1;

	CryLogAlways("[CryUI][FTSmoke] Created atlas page: texId=%d size=%dx%d", textureId, pageWidth, pageHeight);
	return true;
}

bool CUIFontDebugFT::AllocateAtlasRegion(int glyphW, int glyphH, int& outPageIndex, int& outX, int& outY)
{
	outPageIndex = -1;
	outX = 0;
	outY = 0;

	const int allocW = std::max(1, glyphW) + 2;
	const int allocH = std::max(1, glyphH) + 2;

	for (size_t i = 0; i < m_atlasPages.size(); ++i)
	{
		SAtlasPage& page = m_atlasPages[i];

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

	SAtlasPage& page = m_atlasPages[outPageIndex];
	outX = 2;
	outY = 2;
	page.penX = 1 + allocW;
	page.penY = 1;
	page.rowHeight = allocH;

	return true;
}

CUIFontDebugFT::SGlyph* CUIFontDebugFT::GetOrCreateGlyph(uint32_t codepoint, uint32_t pixelSize)
{
	const uint64_t key = MakeGlyphKey(codepoint, pixelSize);

	auto it = m_glyphCache.find(key);
	if (it != m_glyphCache.end())
	{
		return &it->second;
	}

	SGlyph glyph;
	glyph.codepoint = codepoint;
	glyph.pixelSize = pixelSize;

	if (!PrepareFaceSize(pixelSize))
	{
		m_glyphCache[key] = glyph;
		return &m_glyphCache[key];
	}

	FT_UInt glyphIndex = FT_Get_Char_Index(m_face, static_cast<FT_ULong>(codepoint));
	if (glyphIndex == 0 && codepoint != static_cast<uint32_t>('?'))
	{
		glyphIndex = FT_Get_Char_Index(m_face, static_cast<FT_ULong>('?'));
	}

	glyph.glyphIndex = glyphIndex;

	if (glyphIndex == 0)
	{
		m_glyphCache[key] = glyph;
		return &m_glyphCache[key];
	}

	if (FT_Load_Glyph(m_face, glyphIndex, FT_LOAD_DEFAULT) != 0)
	{
		m_glyphCache[key] = glyph;
		return &m_glyphCache[key];
	}

	FT_GlyphSlot slot = m_face->glyph;
	glyph.advanceX = static_cast<float>(slot->advance.x >> 6);

	if (slot->format != FT_GLYPH_FORMAT_BITMAP)
	{
		if (FT_Render_Glyph(slot, FT_RENDER_MODE_NORMAL) != 0)
		{
			m_glyphCache[key] = glyph;
			return &m_glyphCache[key];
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
			m_glyphCache[key] = glyph;
			return &m_glyphCache[key];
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

		const bool updated = gEnv->pRenderer->FontUpdateTexture(
			m_atlasPages[pageIndex].textureId,
			dstX,
			dstY,
			glyph.width,
			glyph.height,
			alphaData.data());

		if (!updated)
		{
			CryLogAlways("[CryUI][FTSmoke] FontUpdateTexture failed");
		}

		glyph.atlasPageIndex = pageIndex;

		const SAtlasPage& page = m_atlasPages[pageIndex];
		glyph.u0 = static_cast<float>(dstX) / static_cast<float>(page.width);
		glyph.v0 = static_cast<float>(dstY) / static_cast<float>(page.height);
		glyph.u1 = static_cast<float>(dstX + glyph.width) / static_cast<float>(page.width);
		glyph.v1 = static_cast<float>(dstY + glyph.height) / static_cast<float>(page.height);
	}

	m_glyphCache[key] = glyph;
	return &m_glyphCache[key];
}

float CUIFontDebugFT::GetAscender(uint32_t pixelSize)
{
	if (!PrepareFaceSize(pixelSize))
	{
		return static_cast<float>(pixelSize);
	}

	return static_cast<float>(m_face->size->metrics.ascender >> 6);
}

float CUIFontDebugFT::GetLineAdvance(uint32_t pixelSize)
{
	if (!PrepareFaceSize(pixelSize))
	{
		return static_cast<float>(pixelSize);
	}

	const float height = static_cast<float>(m_face->size->metrics.height >> 6);
	return std::max(height, static_cast<float>(pixelSize));
}

float CUIFontDebugFT::GetKerningAdvance(uint32_t pixelSize, FT_UInt leftGlyphIndex, FT_UInt rightGlyphIndex)
{
	if (!m_hasKerning || leftGlyphIndex == 0 || rightGlyphIndex == 0)
	{
		return 0.0f;
	}

	if (!PrepareFaceSize(pixelSize))
	{
		return 0.0f;
	}

	FT_Vector kerning;
	kerning.x = 0;
	kerning.y = 0;

	if (FT_Get_Kerning(m_face, leftGlyphIndex, rightGlyphIndex, FT_KERNING_DEFAULT, &kerning) != 0)
	{
		return 0.0f;
	}

	return static_cast<float>(kerning.x >> 6);
}

bool CUIFontDebugFT::DecodeUtf8(const std::string& text, size_t& ioIndex, uint32_t& outCodepoint)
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

bool CUIFontDebugFT::IntersectRects(const FRect& a, const FRect& b, FRect& out)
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

bool CUIFontDebugFT::ClipRectAndUv(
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

bool CUIFontDebugFT::DrawText(
	float x,
	float y,
	const char* utf8Text,
	float pixelSizeF,
	const FColor& color,
	const FRect* pClipRect)
{
	if (!IsReady() || !utf8Text || !utf8Text[0] || !gEnv || !gEnv->pRenderer)
	{
		return false;
	}

	IRenderAuxGeom* pAux = IRenderAuxGeom::GetAux();
	if (!pAux)
	{
		return false;
	}

	const std::string text(utf8Text);
	const uint32_t pixelSize = ToPixelSize(pixelSizeF);

	const float ascender = GetAscender(pixelSize);
	const float lineAdvance = GetLineAdvance(pixelSize);

	float penX = x;
	float baselineY = y + ascender;

	FT_UInt prevGlyphIndex = 0;
	const uint32 packedColor = PackColorABGR(color);

	SAuxGeomRenderFlags oldFlags = pAux->GetRenderFlags();
	SAuxGeomRenderFlags newFlags(e_Def2DImageRenderflags);
	newFlags.SetAlphaBlendMode(e_AlphaBlended);
	newFlags.SetCullMode(e_CullModeNone);
	newFlags.SetDepthTestFlag(e_DepthTestOff);
	newFlags.SetDepthWriteFlag(e_DepthWriteOff);
	pAux->SetRenderFlags(newFlags);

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
			penX = x;
			baselineY += lineAdvance;
			prevGlyphIndex = 0;
			continue;
		}

		SGlyph* pGlyph = GetOrCreateGlyph(cp, pixelSize);
		if (!pGlyph)
		{
			continue;
		}

		if (prevGlyphIndex != 0 && pGlyph->glyphIndex != 0)
		{
			penX += GetKerningAdvance(pixelSize, prevGlyphIndex, pGlyph->glyphIndex);
		}

		if (pGlyph->atlasPageIndex >= 0 && pGlyph->width > 0 && pGlyph->height > 0)
		{
			const SAtlasPage& page = m_atlasPages[pGlyph->atlasPageIndex];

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
					penX += pGlyph->advanceX;
					prevGlyphIndex = pGlyph->glyphIndex;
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

		penX += pGlyph->advanceX;
		prevGlyphIndex = pGlyph->glyphIndex;
	}

	pAux->SetTexture(-1);
	pAux->SetRenderFlags(oldFlags);
	return true;
}

}