#include "StdAfx.h"
#include "CanvasRenderer.h"
#include "Canvas/Canvas.h"
#include "../../Interface/CanvasSelection.h"
#include "Text/UnicodeGraphemes.h"

#include <CryInput/IHardwareMouse.h>
#include <CryRenderer/IRenderer.h>
#include <CryString/UnicodeIterator.h>
#include <CrySystem/File/ICryPak.h>
#include <CrySystem/ITimer.h>

#include <ft2build.h>
#include FT_FREETYPE_H
#include FT_SIZES_H
#include <hb-ft.h>
#include <SheenBidi/SheenBidi.h>
#if CRY_PLATFORM_WEB
	#include <CrySerialization/IArchiveHost.h>
	#include <CrySerialization/STL.h>
	#include <CryString/CryPath.h>
	#include <emscripten/emscripten.h>
#endif

#include <algorithm>
#include <cmath>
#include <cstring>
#include <unordered_map>
#include <utility>

namespace Cry::GameUI
{
namespace
{
constexpr int AtlasSize = 1024;
constexpr int GlyphPixelSize = 48;
constexpr int MinRasterPixelSize = 4;
constexpr uint32 MaxAtlasPages = 24;
constexpr const char* FontPaths[] = { "%ENGINE%/Fonts/NotoSansSC-Regular.ttf", "%ENGINE%/Fonts/VeraMono.ttf" };

#if CRY_PLATFORM_WEB
struct SWebFontResource
{
	string path;
	std::vector<string> locales;
	std::vector<uint32> coverage;
	bool deferred = false;

	void Serialize(Serialization::IArchive& ar)
	{
		ar(path, "path", "Path");
		ar(locales, "locales", "Locales");
		ar(coverage, "coverage", "Coverage");
		ar(deferred, "deferred", "Deferred");
	}

	size_t LocaleRank(const string& locale) const
	{
		size_t rank = 0;
		for (const string& tag : locales)
		{
			if (locale.size() >= tag.size() && strnicmp(locale.c_str(), tag.c_str(), tag.size()) == 0
			    && (locale.size() == tag.size() || locale[tag.size()] == '-'))
				rank = std::max(rank, static_cast<size_t>(tag.size()));
		}
		return rank;
	}

	bool Covers(uint32 codepoint) const
	{
		const auto boundary = std::upper_bound(coverage.begin(), coverage.end(), codepoint);
		return (boundary - coverage.begin()) % 2 != 0;
	}
};

const std::vector<SWebFontResource>& WebFontResources()
{
	struct SCatalog
	{
		std::vector<SWebFontResource> fonts;
		void Serialize(Serialization::IArchive& ar) { ar(fonts, "fonts", "Fonts"); }
	};
	static const SCatalog catalog = []
	{
		SCatalog value;
		const string path = PathUtil::Make(PathUtil::GetProjectFolder(), ".cry-web-fonts.json");
		gEnv->pSystem->GetArchiveHost()->LoadJsonFile(Serialization::SStruct(value), path, true);
		return value;
	}();
	return catalog.fonts;
}

int WebFontState(int font, bool request)
{
	return EM_ASM_INT({ return Module['prepareWebFont']?.(Number($0), !!$1) ?? -1; }, font, request);
}
#endif

template<typename Covers>
bool CoversCluster(const uint8* first, const uint8* last, Covers covers)
{
	for (Unicode::CIterator<const uint8*> rune(first, last); rune != last; ++rune)
	{
		const uint32 codepoint = *rune;
		if (codepoint != 0x200d && codepoint != 0x200c && !(codepoint >= 0xfe00 && codepoint <= 0xfe0f)
		    && !covers(codepoint))
			return false;
	}
	return true;
}

struct SGlyph
{
	Vec2  position = Vec2(ZERO);
	Vec2  size = Vec2(ZERO);
	Vec2  bearing = Vec2(ZERO);
	uint32 page = 0;
	int pixels = GlyphPixelSize;
};

struct SPositionedGlyph
{
	size_t font = 0;
	uint32 glyphIndex = 0;
	Vec2 position = Vec2(ZERO);
	uint32 spacingIndex = 0;
};

struct STextLine
{
	std::vector<SPositionedGlyph> glyphs;
	std::vector<std::pair<size_t, float>> carets;
	float width = 0.0f;
	uint32 spacingGaps = 0;
};

bool SameClip(const SUIScissorRect& a, const SUIScissorRect& b)
{
	return a.x == b.x && a.y == b.y && a.width == b.width && a.height == b.height;
}

uint32 FadeColor(uint32 color, float opacity)
{
	if (opacity >= 1.0f)
		return color;
	uint32 result = 0;
	for (uint32 shift = 0; shift < 32; shift += 8)
		result |= static_cast<uint32>(static_cast<float>((color >> shift) & 0xffu) * opacity) << shift;
	return result;
}

}

class CFontAtlas
{
	struct SFace
	{
		std::vector<uint8> bytes;
		FT_Face face = nullptr;
		FT_Size rasterSize = nullptr;
		hb_font_t* shapingFont = nullptr;
#if CRY_PLATFORM_WEB
		int webFont = -1;
		size_t localeRank = 0;
		bool requested = false;
		bool failed = false;
#endif
	};

	struct SPage
	{
		SPage() : pixels(AtlasSize * AtlasSize, 0) {}

		std::vector<uint8> pixels;
		TUITextureHandle texture = 0;
		int nextX = 1;
		int nextY = 1;
		int rowHeight = 0;
		bool dirty = false;
	};

public:
	explicit CFontAtlas(const string& primary) : m_primary(primary) {}

	~CFontAtlas()
	{
		ReleaseTextures();
		for (const SFace& font : m_faces)
		{
			if (font.shapingFont)
				hb_font_destroy(font.shapingFont);
			if (font.face)
				FT_Done_Face(font.face);
		}
		if (m_library)
			FT_Done_FreeType(m_library);
	}

	bool Initialize(const string& locale)
	{
		if (!m_loadAttempted)
		{
			m_loadAttempted = true;
			if (!gEnv->pCryPak || FT_Init_FreeType(&m_library))
				return false;
			InitializeFaces();
		}
		if (!m_library)
			return false;

		const bool localeChanged = m_faceOrder.empty() || m_locale != locale;
		if (localeChanged)
		{
			m_locale = locale;
			m_faceOrder.resize(m_faces.size());
			for (size_t i = 0; i < m_faces.size(); ++i)
				m_faceOrder[i] = i;
#if CRY_PLATFORM_WEB
			string language = locale;
			language.replace('_', '-');
			m_shapeLanguage = language.empty() ? HB_LANGUAGE_INVALID : hb_language_from_string(language.c_str(), -1);
			const auto& webFonts = WebFontResources();
			for (SFace& face : m_faces)
				face.localeRank = face.webFont >= 0 ? webFonts[face.webFont].LocaleRank(language) : 0;
			std::stable_sort(m_faceOrder.begin() + 1, m_faceOrder.end(),
				[&](size_t lhs, size_t rhs) { return m_faces[lhs].localeRank > m_faces[rhs].localeRank; });
#endif
		}

		bool fontsChanged = localeChanged;
		bool waiting = false;
#if CRY_PLATFORM_WEB
		const auto& webFonts = WebFontResources();
		for (size_t i : m_faceOrder)
		{
			SFace& face = m_faces[i];
			if (face.webFont < 0 || face.face || face.failed)
				continue;
			const auto& resource = webFonts[face.webFont];
			const bool preferred = i == 0 || face.localeRank != 0;
			if (resource.deferred && !face.requested && !preferred)
				continue;
			const int state = WebFontState(face.webFont, face.requested || preferred);
			if (state == 1)
			{
				const string path = PathUtil::Make(PathUtil::GetProjectFolder(), resource.path);
				if (LoadFace(i, path.c_str(), ICryPak::FOPEN_ONDISK))
				{
					fontsChanged = true;
					CryLog("[CryGameUI] Loaded Web font %s", resource.path.c_str());
				}
				else
					face.failed = true;
			}
			else if (preferred && state == 0)
				waiting = true;
		}
#endif
		if (fontsChanged)
		{
			m_lines.clear();
			++m_generation;
			const auto first = std::find_if(m_faceOrder.begin(), m_faceOrder.end(),
				[&](size_t i) { return m_faces[i].face != nullptr; });
			m_baselineFace = first != m_faceOrder.end() ? m_faces[*first].face : nullptr;
		}
		return m_baselineFace && !waiting;
	}

	uint32 Generation() const { return m_generation; }

	const SGlyph& GetGlyph(size_t fontIndex, uint32 glyphIndex, int pixels)
	{
		const uint64 key = (static_cast<uint64>(fontIndex) << 48) | (static_cast<uint64>(pixels) << 32) | glyphIndex;
		const auto found = m_glyphs.find(key);
		if (found != m_glyphs.end())
			return found->second;

		SGlyph glyph;
		glyph.pixels = pixels;
		SFace& font = m_faces[fontIndex];
		const FT_Size shapingSize = font.face->size;
		if (pixels != GlyphPixelSize)
		{
			// Keep the size referenced by HarfBuzz and the layout metrics at 48 px.
			if ((!font.rasterSize && FT_New_Size(font.face, &font.rasterSize))
			    || FT_Activate_Size(font.rasterSize))
				return GetGlyph(fontIndex, glyphIndex, GlyphPixelSize);
			if (font.rasterSize->metrics.y_ppem != pixels && FT_Set_Pixel_Sizes(font.face, 0, pixels))
			{
				FT_Activate_Size(shapingSize);
				return GetGlyph(fontIndex, glyphIndex, GlyphPixelSize);
			}
		}
		const FT_Int32 loadFlags = FT_LOAD_RENDER | (pixels < GlyphPixelSize ? FT_LOAD_TARGET_LIGHT : FT_LOAD_TARGET_NORMAL);
		const bool added = !FT_Load_Glyph(font.face, glyphIndex, loadFlags) && AddBitmap(font.face->glyph, glyph);
		if (pixels != GlyphPixelSize)
		{
			FT_Activate_Size(shapingSize);
			if (!added)
				return GetGlyph(fontIndex, glyphIndex, GlyphPixelSize);
		}
		return m_glyphs.emplace(key, glyph).first->second;
	}

	const STextLine& Shape(const string& text)
	{
		const auto cached = m_lines.find(text);
		if (cached != m_lines.end())
			return cached->second;
		if (m_lines.size() >= 512)
			m_lines.clear();
		return m_lines.emplace(text, ShapeLine(text)).first->second;
	}

	float CenteredBaseline() const
	{
		const auto& metrics = m_baselineFace->size->metrics;
		return static_cast<float>(metrics.ascender + metrics.descender) / 128.0f;
	}

	TUITextureHandle UpdateTexture(IRenderer* renderer, IUIRenderer* webOutput, uint32 deviceGeneration, uint32 index)
	{
		if (m_renderer != renderer || m_output != webOutput || m_deviceGeneration != deviceGeneration)
		{
			ReleaseTextures();
			m_renderer = renderer;
			m_output = webOutput;
			m_deviceGeneration = deviceGeneration;
		}
		SPage& page = m_pages[index];
		if (webOutput)
		{
			const SUITextureUpload upload{ page.pixels.data(), AtlasSize * AtlasSize, AtlasSize, 0, 0, AtlasSize, AtlasSize };
			if (!page.texture)
				page.texture = webOutput->CreateTexture({ AtlasSize, AtlasSize, EUITextureFormat::R8, false, true }, upload);
			else if (page.dirty)
				webOutput->UpdateTextureRegion(page.texture, upload);
			page.dirty = false;
			return page.texture;
		}
		if (!renderer)
			return 0;
		if (!page.texture)
		{
			// A native texture ID is shared by every graphics pipeline, including each preview viewport.
			page.texture = renderer->UploadToVideoMemory(page.pixels.data(), AtlasSize, AtlasSize, eTF_A8, eTF_A8,
				1, false, FILTER_BILINEAR, 0, nullptr, FT_DONT_STREAM | FT_NOMIPS | FT_STATE_CLAMP);
		}
		else if (page.dirty)
		{
			renderer->UpdateTextureInVideoMemory(uint32(page.texture), page.pixels.data(), 0, 0, AtlasSize, AtlasSize, eTF_A8);
		}
		page.dirty = false;
		return page.texture;
	}

private:
	void InitializeFaces()
	{
		const char* paths[] = { m_primary.c_str(), FontPaths[0], FontPaths[1] };
		m_faces.resize(CRY_ARRAY_COUNT(paths));
#if CRY_PLATFORM_WEB
		const auto& webFonts = WebFontResources();
#endif
		for (size_t i = 0; i < CRY_ARRAY_COUNT(paths); ++i)
		{
			if (!*paths[i] || (i > 0 && !stricmp(paths[i], m_primary.c_str())))
				continue;
#if CRY_PLATFORM_WEB
			string path = PathUtil::ToUnixPath(paths[i]);
			if (strnicmp(path.c_str(), "%ENGINE%/", 9) == 0)
				path = PathUtil::Make("engine", path.substr(9));
			const auto resource = std::find_if(webFonts.begin(), webFonts.end(),
				[&](const SWebFontResource& font) { return font.path.CompareNoCase(path.c_str()) == 0; });
			if (resource != webFonts.end())
			{
				m_faces[i].webFont = static_cast<int>(resource - webFonts.begin());
				continue;
			}
#endif
			LoadFace(i, paths[i]);
		}
#if CRY_PLATFORM_WEB
		for (int i = 0; i < static_cast<int>(webFonts.size()); ++i)
		{
			if (std::none_of(m_faces.begin(), m_faces.end(), [i](const SFace& face) { return face.webFont == i; }))
				m_faces.emplace_back().webFont = i;
		}
		if (std::none_of(m_faces.begin(), m_faces.end(), [&](const SFace& face)
			{ return face.face || (face.webFont >= 0 && !webFonts[face.webFont].deferred); }))
		{
			const auto fallback = std::find_if(m_faces.begin(), m_faces.end(), [](const SFace& face) { return face.webFont >= 0; });
			if (fallback != m_faces.end())
				fallback->requested = true;
		}
#endif
	}

	bool LoadFace(size_t index, const char* path, unsigned flags = 0)
	{
		ICryPak& pak = *gEnv->pCryPak;
		FILE* file = pak.FOpen(path, "rb", ICryPak::FOPEN_HINT_QUIET | flags);
		if (!file)
		{
			CryWarning(VALIDATOR_MODULE_SYSTEM, VALIDATOR_WARNING, "[CryGameUI] Could not open %s", path);
			return false;
		}
		SFace& font = m_faces[index];
		font.bytes.resize(pak.FGetSize(file));
		const size_t bytesRead = pak.FReadRawAll(font.bytes.data(), font.bytes.size(), file);
		pak.FClose(file);
		if (font.bytes.empty() || bytesRead != font.bytes.size()
		    || FT_New_Memory_Face(m_library, font.bytes.data(), static_cast<FT_Long>(font.bytes.size()), 0, &font.face)
		    || FT_Set_Pixel_Sizes(font.face, 0, GlyphPixelSize))
		{
			if (font.face)
				FT_Done_Face(font.face);
			font.face = nullptr;
			font.bytes.clear();
			CryWarning(VALIDATOR_MODULE_SYSTEM, VALIDATOR_WARNING, "[CryGameUI] Could not initialize %s", path);
			return false;
		}
		font.shapingFont = hb_ft_font_create_referenced(font.face);
		return true;
	}

	struct SGlyphCluster
	{
		float left;
		float right;
		bool rtl;
	};

	size_t SelectFont(const uint8* first, const uint8* last)
	{
		size_t fallback = 0;
		bool foundFace = false;
		for (size_t index : m_faceOrder)
		{
			if (!m_faces[index].face)
				continue;
			if (!foundFace)
			{
				fallback = index;
				foundFace = true;
			}
			if (CoversCluster(first, last, [&](uint32 codepoint) { return FT_Get_Char_Index(m_faces[index].face, codepoint) != 0; }))
				return index;
		}
#if CRY_PLATFORM_WEB
		const auto& webFonts = WebFontResources();
		for (size_t index : m_faceOrder)
		{
			SFace& face = m_faces[index];
			if (face.webFont < 0 || face.face || face.failed)
				continue;
			const auto& resource = webFonts[face.webFont];
			if (CoversCluster(first, last, [&](uint32 codepoint) { return resource.Covers(codepoint); }))
			{
				face.requested = true;
				break;
			}
		}
#endif
		return fallback;
	}

	STextLine ShapeLine(const string& text)
	{
		STextLine layout;
		std::vector<size_t> boundaries;
		if (!GetGraphemeBoundaries({ text.c_str(), text.size() }, boundaries) || text.empty())
		{
			layout.carets.emplace_back(0, 0.0f);
			return layout;
		}
		std::map<size_t, SGlyphCluster> clusters;
		uint32 previousCluster = 0;
		const auto* bytes = reinterpret_cast<const uint8*>(text.c_str());
		const auto shapeRun = [&](size_t from, size_t length, bool rtl)
		{
			struct SSpan { size_t start; size_t end; size_t font; hb_script_t script; };
			std::vector<SSpan> spans;
			const size_t end = from + length;
			auto boundary = std::upper_bound(boundaries.begin(), boundaries.end(), from);
			for (size_t pos = from; pos < end; )
			{
				const size_t next = std::min(end, *boundary);
				const size_t font = SelectFont(bytes + pos, bytes + next);
				hb_script_t script = hb_unicode_script(hb_unicode_funcs_get_default(),
					*Unicode::CIterator<const uint8*>(bytes + pos, bytes + next));
				if (script == HB_SCRIPT_COMMON || script == HB_SCRIPT_INHERITED)
					script = spans.empty() ? HB_SCRIPT_UNKNOWN : spans.back().script;
				if (!spans.empty() && spans.back().font == font
				    && (spans.back().script == script || spans.back().script == HB_SCRIPT_UNKNOWN))
				{
					spans.back().script = script;
					spans.back().end = next;
				}
				else
					spans.push_back({ pos, next, font, script });
				pos = next;
				++boundary;
			}
			if (rtl)
				std::reverse(spans.begin(), spans.end());
			for (const SSpan& span : spans)
			{
				hb_buffer_t* buffer = hb_buffer_create();
				hb_buffer_set_cluster_level(buffer, HB_BUFFER_CLUSTER_LEVEL_MONOTONE_GRAPHEMES);
				hb_buffer_set_direction(buffer, rtl ? HB_DIRECTION_RTL : HB_DIRECTION_LTR);
				if (span.script != HB_SCRIPT_UNKNOWN)
					hb_buffer_set_script(buffer, span.script);
#if CRY_PLATFORM_WEB
				if (m_shapeLanguage != HB_LANGUAGE_INVALID)
					hb_buffer_set_language(buffer, m_shapeLanguage);
#endif
				hb_buffer_add_utf8(buffer, text.c_str(), static_cast<int>(text.size()),
					static_cast<unsigned int>(span.start), static_cast<int>(span.end - span.start));
				hb_buffer_guess_segment_properties(buffer);
				hb_shape(m_faces[span.font].shapingFont, buffer, nullptr, 0);
				unsigned int count = 0;
				const hb_glyph_info_t* glyphs = hb_buffer_get_glyph_infos(buffer, &count);
				const hb_glyph_position_t* positions = hb_buffer_get_glyph_positions(buffer, nullptr);
				for (unsigned int n = 0; n < count; ++n)
				{
					const float x = layout.width;
					if (!layout.glyphs.empty() && previousCluster != glyphs[n].cluster)
						++layout.spacingGaps;
					previousCluster = glyphs[n].cluster;
					layout.glyphs.push_back({ span.font, glyphs[n].codepoint,
						Vec2(x + positions[n].x_offset / 64.0f, -positions[n].y_offset / 64.0f), layout.spacingGaps });
					layout.width += positions[n].x_advance / 64.0f;
					auto entry = clusters.emplace(glyphs[n].cluster, SGlyphCluster{ x, layout.width, rtl });
					if (!entry.second)
						entry.first->second.right = layout.width;
				}
				hb_buffer_destroy(buffer);
			}
		};

		const SBCodepointSequence unicode{ SBStringEncodingUTF8, text.c_str(), text.size() };
		SBAlgorithmRef analysis = SBAlgorithmCreate(&unicode);
		if (analysis)
		{
			SBParagraphRef paragraph = SBAlgorithmCreateParagraph(analysis, 0, text.size(), SBLevelDefaultLTR);
			if (paragraph)
			{
				SBLineRef line = SBParagraphCreateLine(paragraph, 0, SBParagraphGetLength(paragraph));
				if (line)
				{
					const SBRun* runs = SBLineGetRunsPtr(line);
					for (size_t i = 0; i < SBLineGetRunCount(line); ++i)
						shapeRun(runs[i].offset, runs[i].length, (runs[i].level & 1) != 0);
					SBLineRelease(line);
				}
				SBParagraphRelease(paragraph);
			}
			SBAlgorithmRelease(analysis);
		}
		if (layout.glyphs.empty())
			shapeRun(0, text.size(), false);

		for (size_t offset : boundaries)
		{
			auto after = clusters.upper_bound(offset);
			if (after == clusters.begin())
			{
				layout.carets.emplace_back(offset, 0.0f);
				continue;
			}
			const auto cluster = std::prev(after);
			const size_t end = after == clusters.end() ? text.size() : after->first;
			const auto first = std::lower_bound(boundaries.begin(), boundaries.end(), cluster->first);
			const auto last = std::lower_bound(first, boundaries.end(), end);
			const auto that = std::lower_bound(first, last, offset);
			const float fraction = last == first ? 0.0f : static_cast<float>(that - first) / (last - first);
			const SGlyphCluster& extent = cluster->second;
			layout.carets.emplace_back(offset, extent.left + (extent.right - extent.left) * (extent.rtl ? 1.0f - fraction : fraction));
		}
		return layout;
	}

	bool AddBitmap(const FT_GlyphSlot slot, SGlyph& glyph)
	{
		const FT_Bitmap& bitmap = slot->bitmap;
		if (!bitmap.width || !bitmap.rows)
			return true;
		if (bitmap.pixel_mode != FT_PIXEL_MODE_GRAY)
			return false;

		const int width = static_cast<int>(bitmap.width);
		const int height = static_cast<int>(bitmap.rows);
		if (width + 2 > AtlasSize || height + 2 > AtlasSize)
			return false;
		if (m_pages.empty())
			m_pages.emplace_back();
		SPage* page = &m_pages.back();
		if (page->nextX + width + 1 > AtlasSize)
		{
			page->nextX = 1;
			page->nextY += page->rowHeight + 2;
			page->rowHeight = 0;
		}
		if (page->nextY + height + 1 > AtlasSize)
		{
			if (m_pages.size() == MaxAtlasPages)
				return false;
			m_pages.emplace_back();
			page = &m_pages.back();
		}

		for (int row = 0; row < height; ++row)
		{
			const int offset = bitmap.pitch >= 0 ? row * bitmap.pitch : (height - 1 - row) * -bitmap.pitch;
			std::memcpy(page->pixels.data() + (page->nextY + row) * AtlasSize + page->nextX, bitmap.buffer + offset, width);
		}
		glyph.position = Vec2(static_cast<float>(page->nextX), static_cast<float>(page->nextY));
		glyph.size = Vec2(static_cast<float>(width), static_cast<float>(height));
		glyph.bearing = Vec2(static_cast<float>(slot->bitmap_left), static_cast<float>(slot->bitmap_top));
		glyph.page = static_cast<uint32>(m_pages.size() - 1);
		page->nextX += width + 2;
		page->rowHeight = std::max(height, page->rowHeight);
		page->dirty = true;
		return true;
	}

	void ReleaseTextures()
	{
		if (m_output)
		{
			for (const SPage& page : m_pages)
				if (page.texture)
					m_output->DestroyTexture(page.texture);
		}
		if (m_renderer && gEnv && gEnv->pRenderer == m_renderer
		    && std::any_of(m_pages.begin(), m_pages.end(), [](const SPage& page) { return page.texture != 0; }))
		{
			m_renderer->FlushRTCommands(true, true, true);
			for (const SPage& page : m_pages)
				m_renderer->RemoveTexture(uint32(page.texture));
		}
		for (SPage& page : m_pages)
			page.texture = 0;
	}

	string                            m_primary;
	string                            m_locale;
	std::vector<SFace>                m_faces;
	std::vector<size_t>               m_faceOrder;
#if CRY_PLATFORM_WEB
	hb_language_t                     m_shapeLanguage = HB_LANGUAGE_INVALID;
#endif
	std::vector<SPage>                m_pages;
	std::unordered_map<uint64, SGlyph> m_glyphs;
	std::map<string, STextLine>       m_lines;
	FT_Library                        m_library = nullptr;
	FT_Face                           m_baselineFace = nullptr;
	IRenderer*                        m_renderer = nullptr;
	IUIRenderer*                      m_output = nullptr;
	uint32                            m_deviceGeneration = 0;
	uint32                            m_generation = 0;
	bool                              m_loadAttempted = false;
};

CCanvasRenderer::CCanvasRenderer() = default;
CCanvasRenderer::~CCanvasRenderer() = default;

void CCanvasRenderer::ReleaseResources()
{
	m_font = nullptr;
	m_fonts.clear();
	m_images.clear();
}

Vec2 CCanvasRenderer::ToOutputPixels(const Vec2& position) const
{
	return Vec2((position.x + m_pageOffset.x) * m_pixelsPerClientUnit.x,
	            (position.y + m_pageOffset.y) * m_pixelsPerClientUnit.y);
}

SUIScissorRect CCanvasRenderer::Clip(const Vec2& position, const Vec2& size) const
{
	const Vec2 start = ToOutputPixels(position);
	const Vec2 end = ToOutputPixels(position + size);
	const int left = static_cast<int>(std::floor(start.x));
	const int top = static_cast<int>(std::floor(start.y));
	return { left, top, static_cast<int>(std::ceil(end.x)) - left, static_cast<int>(std::ceil(end.y)) - top };
}

void CCanvasRenderer::AddQuad(const Vec2& position, const Vec2& size, uint32 color, const Vec2& uvMin,
                             const Vec2& uvMax, EUIShaderVariant shader, const SUIScissorRect& clip, TUITextureHandle texture,
                             bool snapToPixels)
{
	if (!color || size.x <= 0 || size.y <= 0 || clip.width <= 0 || clip.height <= 0)
		return;

	Vec2 start = ToOutputPixels(position);
	Vec2 end = ToOutputPixels(position + size);
	if (snapToPixels)
	{
		const Vec2 snapped(std::round(start.x), std::round(start.y));
		end += snapped - start;
		start = snapped;
	}
	AddQuad({
		{ start, uvMin, color },
		{ Vec2(end.x, start.y), Vec2(uvMax.x, uvMin.y), color },
		{ end, uvMax, color },
		{ Vec2(start.x, end.y), Vec2(uvMin.x, uvMax.y), color },
	}, shader, clip, texture);
}

void CCanvasRenderer::AddQuad(const SUIVertex (&vertices)[4], EUIShaderVariant shader,
                             const SUIScissorRect& clip, TUITextureHandle texture)
{
	if (std::exchange(m_startNewCommand, false) || m_scratch.commands.empty()
	    || m_scratch.commands.back().shader != shader || m_scratch.commands.back().texture != texture
	    || m_scratch.commands.back().blend != m_blend || m_scratch.commands.back().maskOp != m_maskOp
	    || m_scratch.commands.back().stencilRef != m_stencilDepth || !SameClip(m_scratch.commands.back().scissor, clip)
	    || m_scratch.constants.back().softClipRectangle != m_constants.softClipRectangle
	    || m_scratch.constants.back().softClipSoftness != m_constants.softClipSoftness)
	{
		SUIDrawCommand command;
		command.firstIndex = static_cast<uint32>(m_scratch.indices.size());
		command.shader = shader;
		command.texture = texture;
		command.scissor = clip;
		command.blend = m_blend;
		command.maskOp = m_maskOp;
		command.stencilRef = m_stencilDepth;
		command.constantsOffset = static_cast<uint32>(m_scratch.constants.size() * sizeof(SUICommandConstants));
		m_scratch.constants.push_back(m_constants);
		m_scratch.commands.push_back(command);
	}

	const uint32 base = static_cast<uint32>(m_scratch.vertices.size());
	const bool writesMask = m_maskOp == EUIMaskOp::Push || m_maskOp == EUIMaskOp::Pop;
	for (SUIVertex vertex : vertices)
	{
		if (m_geometryTransform)
		{
			const Vec2 offset = vertex.position - m_geometryOrigin;
			const Vec2 mapped = m_geometryTransform->Map(Vec2(offset.x / m_geometryScale.x, offset.y / m_geometryScale.y));
			vertex.position = m_geometryOrigin + Vec2(mapped.x * m_geometryScale.x, mapped.y * m_geometryScale.y);
		}
		if (!writesMask)
			vertex.color = FadeColor(vertex.color, m_pageOpacity);
		if (shader == EUIShaderVariant::BackdropBlur)
			vertex.uv = Vec2(vertex.position.x * m_outputUVScale.x, vertex.position.y * m_outputUVScale.y);
		m_scratch.vertices.push_back(vertex);
	}
	m_scratch.indices.insert(m_scratch.indices.end(), { base, base + 1, base + 2, base, base + 2, base + 3 });
	m_scratch.commands.back().indexCount += 6;
}

void CCanvasRenderer::AddInputOutline(const Vec2& position, const Vec2& size, float scale, float opacity,
                                      bool highContrast, const SUIScissorRect& clip, uint32 color)
{
	const float thickness = highContrast ? 2.0f : 1.0f;
	const Vec2 edge(
		std::min(size.x * 0.5f, thickness * std::max(scale, 1.0f / m_pixelsPerClientUnit.x)),
		std::min(size.y * 0.5f, thickness * std::max(scale, 1.0f / m_pixelsPerClientUnit.y)));
	const Vec2 horizontal(size.x, edge.y);
	const Vec2 vertical(edge.x, size.y - 2.0f * edge.y);
	const Vec2 zero(ZERO);
	const Vec2 one(1.0f, 1.0f);
	color = FadeColor(highContrast ? 0xffffffffu : color, opacity);
	AddQuad(position, horizontal, color, zero, one, EUIShaderVariant::Rgba, clip);
	AddQuad(position + Vec2(0, size.y - edge.y), horizontal, color, zero, one, EUIShaderVariant::Rgba, clip);
	AddQuad(position + Vec2(0, edge.y), vertical, color, zero, one, EUIShaderVariant::Rgba, clip);
	AddQuad(position + Vec2(size.x - edge.x, edge.y), vertical, color, zero, one, EUIShaderVariant::Rgba, clip);
}

void CCanvasRenderer::AddFocusIndicator(SCanvas::EFocusIndicator indicator, const SCanvas& canvas, const SElement& element,
                                        const Vec2& position, const Vec2& size, float scale, float opacity, const SUIScissorRect& clip)
{
	if (indicator == SCanvas::EFocusIndicator::Outline)
		AddInputOutline(position, size, scale, opacity, canvas.highContrast, clip);
	else if (indicator == SCanvas::EFocusIndicator::TopStroke)
		AddQuad(position, Vec2(size.x, std::min(size.y, 2.0f * canvas.scale)), FadeColor(element.textColor, opacity),
			Vec2(ZERO), Vec2(1.0f, 1.0f), EUIShaderVariant::Rgba, clip);
}

void CCanvasRenderer::DrawRoundedMask(const Vec2& position, const Vec2& size, float radius,
	const SUIScissorRect& clip, EUIMaskOp operation, uint8 depth)
{
	const EUIMaskOp previousOperation = m_maskOp;
	const uint8 previousDepth = m_stencilDepth;
	const EUIBlendMode previousBlend = m_blend;
	m_maskOp = operation;
	m_stencilDepth = depth;
	m_blend = EUIBlendMode::NormalPremultiplied;
	radius = std::min(radius, 0.5f * std::min(size.x, size.y));
	const Vec2 center = ToOutputPixels(position + size * 0.5f);
	const Vec2 corners[] = {
		position + Vec2(radius, radius), position + Vec2(size.x - radius, radius),
		position + size - Vec2(radius, radius), position + Vec2(radius, size.y - radius),
	};
	const auto edge = [&](int corner, int step)
	{
		const float angle = (corner + step / 8.0f + 2.0f) * (gf_PI * 0.5f);
		return ToOutputPixels(corners[corner] + Vec2(std::cos(angle), std::sin(angle)) * radius);
	};
	Vec2 previous = edge(3, 8);
	for (int corner = 0; corner < 4; ++corner)
	{
		for (int step = 0; step <= 8; ++step)
		{
			const Vec2 current = edge(corner, step);
			const Vec2 uv(ZERO);
			AddQuad({ { center, uv }, { previous, uv }, { current, uv }, { current, uv } },
				EUIShaderVariant::MaskWrite, clip);
			previous = current;
		}
	}
	m_blend = previousBlend;
	m_stencilDepth = previousDepth;
	m_maskOp = previousOperation;
}

CCanvasRenderer::SImage CCanvasRenderer::ResolveImage(IRenderer* renderer, const string& source)
{
	if (!renderer)
	{
		SImage image;
#if CRY_PLATFORM_WEB
		if (m_webOutput)
			image.handle = m_webOutput->LoadImage(source.c_str(), image.width, image.height);
#endif
		return image;
	}
	auto found = m_images.find(source);
	if (found == m_images.end())
	{
		ITexture* texture = renderer->EF_LoadTexture(source.c_str(), FT_DONT_STREAM | FT_NOMIPS);
		found = m_images.emplace(source, texture).first;
		if (texture)
			texture->Release();
	}
	const ITexture* texture = found->second;
	if (!texture || texture->GetWidth() <= 0 || texture->GetHeight() <= 0)
		return {};
	return { static_cast<TUITextureHandle>(texture->GetTextureID()),
		static_cast<uint32>(texture->GetWidth()), static_cast<uint32>(texture->GetHeight()) };
}

void CCanvasRenderer::AddImage(IRenderer* renderer, const string& source, const Vec4& slice, const Vec2& position,
                               const Vec2& size, float scale, uint32 color, const SUIScissorRect& clip)
{
	const SImage texture = ResolveImage(renderer, source);
	if (!texture.handle || !texture.width || !texture.height)
		return;
	const Vec2 extent(static_cast<float>(texture.width), static_cast<float>(texture.height));
	const TUITextureHandle handle = texture.handle;
	const float left = std::min(slice.x, extent.x);
	const float top = std::min(slice.y, extent.y);
	const float right = std::min(slice.z, extent.x - left);
	const float bottom = std::min(slice.w, extent.y - top);
	const float sx = left + right > 0 ? std::min(scale, size.x / (left + right)) : 0.0f;
	const float sy = top + bottom > 0 ? std::min(scale, size.y / (top + bottom)) : 0.0f;
	const float x[] = { 0.0f, left * sx, size.x - right * sx, size.x };
	const float y[] = { 0.0f, top * sy, size.y - bottom * sy, size.y };
	const float u[] = { 0.0f, left / extent.x, 1.0f - right / extent.x, 1.0f };
	const float v[] = { 0.0f, top / extent.y, 1.0f - bottom / extent.y, 1.0f };
	for (int row = 0; row < 3; ++row)
		for (int column = 0; column < 3; ++column)
			AddQuad(position + Vec2(x[column], y[row]), Vec2(x[column + 1] - x[column], y[row + 1] - y[row]), color,
			        Vec2(u[column], v[row]), Vec2(u[column + 1], v[row + 1]), EUIShaderVariant::Rgba, clip, handle);
}

void CCanvasRenderer::AddChoiceArrows(const SCanvas& canvas, const Vec2& position, const Vec2& size,
	float gutter, float fontSize, uint32 color, const SUIScissorRect& clip)
{
	const Vec2 arrow(gutter, size.y);
	AddText(canvas, position, arrow, u8"‹", fontSize * 1.3f, color, ETextAlignment::Center, &clip);
	AddText(canvas, position + Vec2(size.x - gutter, 0), arrow, u8"›", fontSize * 1.3f, color, ETextAlignment::Center, &clip);
}

void CCanvasRenderer::AddText(const SCanvas& canvas, const Vec2& position, const Vec2& size, const string& text,
                             float fontSize, uint32 color, ETextAlignment alignment, const SUIScissorRect* clipOverride,
                             bool wrap, float letterSpacing, bool alignTop)
{
	if (text.empty() || size.x <= 0 || size.y <= 0)
		return;
	fontSize *= canvas.textScale;
	const float clientFontSize = fontSize * canvas.scale;
	const float factor = clientFontSize / GlyphPixelSize;
	const float outputFontSize = clientFontSize * std::min(m_pixelsPerClientUnit.x, m_pixelsPerClientUnit.y);
	const int rasterPixels = static_cast<int>(std::round(clamp_tpl(outputFontSize,
		static_cast<float>(MinRasterPixelSize), static_cast<float>(GlyphPixelSize))));
	const float gap = letterSpacing * canvas.scale * canvas.textScale;
	const auto textWidth = [factor, gap](const STextLine& shaped) { return shaped.width * factor + shaped.spacingGaps * gap; };
	const float lineHeight = fontSize * canvas.scale * 1.2f;
	const size_t maxLines = wrap ? std::max<size_t>(1, static_cast<size_t>(size.y / lineHeight)) : 1;
	std::vector<string> lines;
	if (!wrap)
		lines.push_back(text);
	else
	{
		for (size_t offset = 0; offset < text.size() && lines.size() < maxLines; )
		{
			const size_t newline = text.find('\n', offset);
			const size_t end = newline == string::npos ? text.size() : newline;
			const string paragraph = text.substr(offset, end - offset);
			if (textWidth(m_font->Shape(paragraph)) <= size.x)
			{
				lines.push_back(paragraph);
				offset = end + (newline != string::npos);
				continue;
			}
			std::vector<size_t> breaks;
			if (!GetGraphemeBoundaries({ paragraph.c_str(), paragraph.size() }, breaks) || breaks.size() < 2)
				break;
			const auto fit = std::upper_bound(breaks.begin() + 1, breaks.end(), size.x,
				[&](float limit, size_t count) { return limit < textWidth(m_font->Shape(paragraph.substr(0, count))); });
			size_t cut = fit == breaks.begin() + 1 ? breaks[1] : *std::prev(fit);
			const size_t space = paragraph.rfind(' ', cut);
			if (space != string::npos && space > 0)
				cut = space;
			if (lines.size() + 1 == maxLines)
			{
				const string ellipsis(u8"…");
				while (cut && textWidth(m_font->Shape(paragraph.substr(0, cut) + ellipsis)) > size.x)
					cut = *std::prev(std::lower_bound(breaks.begin(), breaks.end(), cut));
				lines.push_back(paragraph.substr(0, cut) + ellipsis);
				break;
			}
			lines.push_back(paragraph.substr(0, cut));
			offset += cut;
			while (offset < end && text[offset] == ' ')
				++offset;
			if (offset == end && newline != string::npos)
				++offset;
		}
	}

	if (lines.empty())
		return;
	const SUIScissorRect clip = clipOverride ? *clipOverride : Clip(position, size);
	const float firstLineCenter = alignTop ? lineHeight * 0.5f : (size.y - (lines.size() - 1) * lineHeight) * 0.5f;
	const float baseline = position.y + firstLineCenter + m_font->CenteredBaseline() * factor;
	for (size_t row = 0; row < lines.size(); ++row)
	{
		const STextLine& shaped = m_font->Shape(lines[row]);
		const float alignmentFactor = alignment == ETextAlignment::Right ? 1.0f : alignment == ETextAlignment::Center ? 0.5f : 0.0f;
		const float x = position.x + std::max(0.0f, size.x - textWidth(shaped)) * alignmentFactor;
		const float y = baseline + row * lineHeight;
		for (const auto& placed : shaped.glyphs)
		{
			const SGlyph& glyph = m_font->GetGlyph(placed.font, placed.glyphIndex, rasterPixels);
			if (glyph.size.x <= 0)
				continue;
			const float rasterScale = clientFontSize / glyph.pixels;
			const Vec2 origin = Vec2(x + placed.spacingIndex * gap, y)
				+ placed.position * factor + Vec2(glyph.bearing.x, -glyph.bearing.y) * rasterScale;
			AddQuad(origin, glyph.size * rasterScale, color, glyph.position / static_cast<float>(AtlasSize),
				(glyph.position + glyph.size) / static_cast<float>(AtlasSize), EUIShaderVariant::Alpha, clip, glyph.page,
				glyph.pixels < GlyphPixelSize);
		}
	}
}

void CCanvasRenderer::AddTextField(const SCanvas& canvas, const SElement& element, SElementState& state,
                                   const Vec2& position, const Vec2& size, const SUIScissorRect& clip,
                                   uint32 textColor, bool focused, float now)
{
	const float glyphScale = element.fontSize * canvas.textScale / GlyphPixelSize;
	state.caretPositions = m_font->Shape(state.text).carets;
	for (auto& caret : state.caretPositions)
		caret.second *= glyphScale;
	const auto coordinate = [](const std::vector<std::pair<size_t, float>>& carets, size_t offset)
	{
		const auto found = std::lower_bound(carets.begin(), carets.end(), offset,
			[](const auto& caret, size_t index) { return caret.first < index; });
		return found == carets.end() ? carets.back().second : found->second;
	};
	const float caretX = coordinate(state.caretPositions, state.caret);
	const float selectionX = coordinate(state.caretPositions, state.selection);
	const float scale = canvas.scale * state.transformScale;
	const float padding = std::min(8.0f, size.x * 0.25f / scale);
	const float available = std::max(1.0f, size.x / scale - 2.0f * padding);
	const size_t start = std::min(state.caret, state.selection);
	const size_t finish = std::max(state.caret, state.selection);
	const bool composing = focused && !state.composition.empty();
	string display = state.text;
	float textStart = caretX;
	float caretEnd = caretX;
	if (composing)
	{
		display.replace(start, finish - start, state.composition.c_str());
		const auto& carets = m_font->Shape(display).carets;
		textStart = coordinate(carets, start) * glyphScale;
		caretEnd = coordinate(carets, start + state.composition.size()) * glyphScale;
	}
	if (focused)
	{
		const float minimum = std::max(0.0f, std::max(textStart, caretEnd) - available + 2.0f);
		state.textOffset = clamp_tpl(state.textOffset, minimum, std::max(minimum, std::min(textStart, caretEnd)));
	}
	else
		state.textOffset = 0.0f;
	const float offset = padding - state.textOffset;
	for (auto& caret : state.caretPositions)
		caret.second += offset;
	const float caretY = position.y + size.y * 0.18f;
	const float caretHeight = size.y * 0.64f;
	const Vec2 zero(ZERO);
	const Vec2 one(1.0f, 1.0f);
	const float x = position.x + offset * scale;
	if (focused && !composing && start != finish)
		AddQuad(Vec2(x + std::min(caretX, selectionX) * scale, caretY),
			Vec2(std::abs(caretX - selectionX) * scale, caretHeight), 0xff3b6485u, zero, one, EUIShaderVariant::Rgba, clip);

	AddText(canvas, Vec2(x, position.y), size, display, element.fontSize * state.transformScale, textColor, ETextAlignment::Left, &clip);
	if (composing)
		AddQuad(Vec2(x + std::min(textStart, caretEnd) * scale, caretY + caretHeight),
			Vec2(std::abs(caretEnd - textStart) * scale, std::max(1.0f, scale)), textColor, zero, one, EUIShaderVariant::Rgba, clip);
	if (focused && (composing || std::fmod(now, 1.0f) < 0.6f))
		AddQuad(Vec2(x + caretEnd * scale, caretY),
			Vec2(std::max(1.0f, scale), caretHeight), textColor, zero, one, EUIShaderVariant::Rgba, clip);
}

void CCanvasRenderer::AddMultilineField(const SCanvas& canvas, const SElement& element, SElementState& state,
                                       const Vec2& position, const Vec2& size, const SUIScissorRect& clip,
                                       uint32 color, bool focused, float now)
{
	const float scale = canvas.scale * state.transformScale;
	const float fontSize = element.fontSize * canvas.textScale;
	const float glyphScale = fontSize / GlyphPixelSize;
	const float lineHeight = fontSize * 1.25f;
	const float padding = std::min(8.0f, size.x / scale * 0.2f);
	const float availableWidth = std::max(1.0f, size.x / scale - 2.0f * padding);
	const float availableHeight = std::max(1.0f, size.y / scale - padding);
	const size_t selectionStart = std::min(state.caret, state.selection);
	const size_t selectionEnd = std::max(state.caret, state.selection);
	const bool composing = focused && !state.composition.empty();
	string text = state.text;
	if (composing)
		text.replace(selectionStart, selectionEnd - selectionStart, state.composition.c_str());
	const size_t caretOffset = composing ? selectionStart + state.composition.size() : state.caret;
	struct SLine
	{
		size_t start;
		size_t end;
		string text;
		std::vector<std::pair<size_t, float>> carets;
	};
	std::vector<SLine> lines;
	for (size_t start = 0; start <= text.size();)
	{
		const size_t newline = text.find('\n', start);
		const size_t end = newline == string::npos ? text.size() : newline;
		string line = text.substr(start, end - start);
		if (m_font->Shape(line).width * glyphScale > availableWidth)
		{
			std::vector<size_t> offsets;
			if (GetGraphemeBoundaries({ line.c_str(), line.size() }, offsets) && offsets.size() > 1)
			{
				const auto fit = std::upper_bound(offsets.begin() + 1, offsets.end(), availableWidth,
					[&](float width, size_t count) { return width < m_font->Shape(line.substr(0, count)).width * glyphScale; });
				size_t cut = fit == offsets.begin() + 1 ? offsets[1] : *std::prev(fit);
				const size_t word = line.rfind(' ', cut > 0 ? cut - 1 : 0);
				if (word != string::npos && word > 0)
					cut = word + 1;
				line = line.substr(0, cut);
			}
		}
		const size_t next = start + line.size();
		const auto& shaped = m_font->Shape(line);
		lines.push_back({ start, next, line, shaped.carets });
		if (next == text.size())
			break;
		start = next + (next == newline ? 1 : 0);
	}
	auto xAt = [glyphScale](const SLine& line, size_t offset)
	{
		const auto point = std::lower_bound(line.carets.begin(), line.carets.end(), offset - line.start,
			[](const auto& caret, size_t target) { return caret.first < target; });
		return (point != line.carets.end() ? point->second : line.carets.empty() ? 0.0f : line.carets.back().second) * glyphScale;
	};
	size_t caretLine = 0;
	while (caretLine + 1 < lines.size() && lines[caretLine + 1].start <= caretOffset)
		++caretLine;
	const float top = caretLine * lineHeight;
	const float minimum = std::max(0.0f, top + lineHeight - availableHeight);
	state.textOffset = focused ? clamp_tpl(state.textOffset, minimum, std::max(minimum, top)) : 0.0f;
	const float caretX = padding + xAt(lines[caretLine], std::max(lines[caretLine].start, caretOffset));
	const float caretTop = padding * 0.5f + top - state.textOffset;
	state.inputCaret = { Vec2(caretX, caretTop), Vec2(1, lineHeight) };
	if (!composing)
		state.multilineCarets.clear();
	const Vec2 zero(ZERO);
	const Vec2 one(1, 1);
	for (size_t i = 0; i < lines.size(); ++i)
	{
		const SLine& line = lines[i];
		const float y = padding * 0.5f + i * lineHeight - state.textOffset;
		if (!composing)
			for (const auto& point : line.carets)
			{
				const STextCaret caret{ line.start + point.first, Vec2(padding + point.second * glyphScale, y + lineHeight * 0.5f) };
				if (!state.multilineCarets.empty() && state.multilineCarets.back().offset == caret.offset)
					state.multilineCarets.back() = caret;
				else
					state.multilineCarets.push_back(caret);
			}
		if (y + lineHeight <= 0 || y * scale >= size.y)
			continue;
		const Vec2 at = position + Vec2(padding, y) * scale;
		const size_t markedStart = std::max(line.start, selectionStart);
		const size_t markedEnd = std::min(line.end, composing ? caretOffset : selectionEnd);
		if (focused && markedEnd > markedStart)
		{
			const float first = xAt(line, markedStart);
			const float last = xAt(line, markedEnd);
			const float thickness = composing ? std::max(1.0f, scale) : lineHeight * scale;
			AddQuad(at + Vec2(std::min(first, last) * scale, composing ? lineHeight * scale - thickness : 0.0f),
				Vec2(std::abs(last - first) * scale, thickness), composing ? color : 0xff3b6485u,
				zero, one, EUIShaderVariant::Rgba, clip);
		}
		AddText(canvas, at, Vec2(availableWidth, lineHeight) * scale, line.text, element.fontSize * state.transformScale,
			color, ETextAlignment::Left, &clip);
	}
	if (focused && (composing || std::fmod(now, 1.0f) < 0.6f))
		AddQuad(position + state.inputCaret.position * scale, state.inputCaret.size * scale, color,
			zero, one, EUIShaderVariant::Rgba, clip);
}

void CCanvasRenderer::AddRichText(const SCanvas& canvas, const SElement& element, const SElementState& state,
                                 const Vec2& position, const Vec2& size, const SUIScissorRect& clip,
                                 IRenderer* renderer, float opacity)
{
	if (size.x <= 0 || size.y <= 0)
		return;
	struct SRun
	{
		const STextSpan* span;
		string text;
		Vec2 size;
		float fontSize;
	};
	const float scale = canvas.scale * state.transformScale;
	const string locale = CurrentLocale(canvas);
	std::vector<SRun> line;
	float x = 0.0f;
	float y = 0.0f;
	float height = 0.0f;
	const auto flush = [&]
	{
		float at = 0.0f;
		for (const SRun& run : line)
		{
			const Vec2 start = position + Vec2(at, y + (height - run.size.y) * 0.5f);
			if (!run.span->source.empty())
			{
				SElement image;
				image.source = run.span->source;
				AddImage(renderer, image.source, image.slice, start, run.size, scale, FadeColor(0xffffffffu, opacity), clip);
			}
			else
				AddText(canvas, start, run.size, run.text, run.fontSize * state.transformScale,
					FadeColor(run.span->color.value_or(element.textColor), opacity), ETextAlignment::Left, &clip);
			at += run.size.x;
		}
		y += std::max(height, element.fontSize * scale * canvas.textScale * 1.2f);
		x = height = 0.0f;
		line.clear();
	};
	for (const STextSpan& span : element.spans)
	{
		if (y >= size.y)
			break;
		if (!span.source.empty())
		{
			const Vec2 dimensions = span.imageSize * std::min(scale, size.x / span.imageSize.x);
			if (x > 0 && x + dimensions.x > size.x)
				flush();
			line.push_back({ &span, {}, dimensions, 0 });
			x += dimensions.x;
			height = std::max(height, dimensions.y);
			continue;
		}
		const string text = ResolveLabel(span.text, locale);
		const float fontSize = span.fontSize > 0 ? span.fontSize : element.fontSize;
		const float lineHeight = fontSize * scale * canvas.textScale * 1.2f;
		const auto width = [&](const string& value)
		{
			return m_font->Shape(value).width * (fontSize * scale * canvas.textScale / GlyphPixelSize);
		};
		for (size_t start = 0; start < text.size() && y < size.y;)
		{
			const size_t newline = text.find('\n', start);
			const size_t limit = newline == string::npos ? text.size() : newline;
			if (start == limit)
			{
				flush();
				++start;
				continue;
			}
			string piece = text.substr(start, limit - start);
			if (width(piece) > size.x - x)
			{
				std::vector<size_t> offsets;
				if (!GetGraphemeBoundaries({ piece.c_str(), piece.size() }, offsets) || offsets.size() < 2)
					break;
				const auto fit = std::upper_bound(offsets.begin() + 1, offsets.end(), size.x - x,
					[&](float available, size_t count) { return available < width(piece.substr(0, count)); });
				if (fit == offsets.begin() + 1 && x > 0)
				{
					flush();
					continue;
				}
				size_t cut = fit == offsets.begin() + 1 ? offsets[1] : *std::prev(fit);
				const size_t word = piece.rfind(' ', cut > 0 ? cut - 1 : 0);
				if (word != string::npos && word > 0)
					cut = word + 1;
				piece = piece.substr(0, cut);
			}
			const float advance = width(piece);
			line.push_back({ &span, piece, Vec2(advance, lineHeight), fontSize });
			x += advance;
			height = std::max(height, lineHeight);
			start += piece.size();
			if (start < limit)
				flush();
		}
	}
	if (!line.empty() && y < size.y)
		flush();
}

void CCanvasRenderer::AddListRow(const SCanvas& canvas, int listIndex, const SElement& list, SElementState& state, size_t index,
                                 const Vec2& boundsPosition, const Vec2& boundsSize, const SUIScissorRect& clip,
                                 IRenderer* renderer, float opacity)
{
	const SListItemState& item = state.ListItem(list, index);
	const Vec2 zero(ZERO);
	const Vec2 one(1.0f, 1.0f);
	const bool hover = canvas.hover == listIndex && state.listHover.key == item.key;
	const bool selected = list.multiSelect ? state.selectedRows.count(item.key) != 0 : state.selectedRow == item.key;
	if (selected || (hover && !list.dropAction.empty()))
		AddQuad(boundsPosition, boundsSize, FadeColor(selected ? list.checkedColor : list.hoverColor, opacity),
			zero, one, EUIShaderVariant::Rgba, clip);
	if (!list.tableColumns.empty())
	{
		AddTableCells(canvas, listIndex, list, state, &item, boundsPosition, boundsSize, clip, renderer, opacity);
		return;
	}
	Vec2 position = boundsPosition;
	Vec2 size = boundsSize;
	if (list.listPresentation == EListPresentation::Tree)
	{
		const float indent = ListItemIndent(item, size.x / canvas.scale) * canvas.scale;
		if (!item.children.empty())
			AddText(canvas, position + Vec2(std::max(0.0f, indent - 20.0f * canvas.scale), 0),
				Vec2(std::min(indent, 20.0f * canvas.scale), size.y),
				state.collapsedItems.count(item.key) ? "+" : "-", list.fontSize, FadeColor(list.textColor, opacity),
				ETextAlignment::Center, &clip);
		position.x += indent;
		size.x -= indent;
	}
	if (!state.row)
	{
		const Vec2 padding(8.0f * canvas.scale * state.transformScale, 0);
		AddText(canvas, position + padding, size - padding * 2.0f, item.text, list.fontSize * state.transformScale,
			FadeColor(list.textColor, opacity), list.textAlignment, &clip, false, list.letterSpacing * state.transformScale);
		return;
	}
	AddListTemplate(canvas, listIndex, state, item, -1, position, size, clip, renderer, opacity);
}

void CCanvasRenderer::AddListTemplate(const SCanvas& canvas, int listIndex, const SElementState& state, const SListItemState& item, int column,
                                      const Vec2& position, const Vec2& size, const SUIScissorRect& clip, IRenderer* renderer, float opacity)
{
	SCanvas& row = *state.ListTemplate(column);
	const bool hover = canvas.hover == listIndex && state.listHover.key == item.key && state.listHover.tableColumn == column;
	const bool pressed = canvas.pressed == listIndex && state.listPress.key == item.key && state.listPress.tableColumn == column;
	const bool focused = canvas.focus == listIndex && state.selectedRow == item.key && state.listFocusColumn == column;
	const Vec2 zero(ZERO), one(1.0f, 1.0f);
	row.SetClientSize(size / canvas.scale);
	if (row.scale <= 0.0f)
		return;
	row.UpdateLayout();
	const float scale = row.scale * canvas.scale;
	const Vec2 origin = position + row.origin * canvas.scale;
	const EUIBlendMode listBlend = m_blend;
	for (size_t i = 0; i < row.states.size(); ++i)
	{
		const SElementState& visual = row.states[i];
		if (!row.IsVisible(static_cast<int>(i)))
			continue;
		const SElement& node = row.definition.elements[i];
		m_blend = node.blend == EUIBlendMode::NormalPremultiplied ? listBlend : node.blend;
		const Vec2 itemPosition = origin + visual.bounds.position * scale;
		const Vec2 itemSize = visual.bounds.size * scale;
		const SRect viewport{ -row.origin / row.scale, size / scale };
		const SRect visible = visual.bounds.Intersect(visual.clip).Intersect(viewport);
		SUIScissorRect rowClip = Clip(origin + visible.position * scale, visible.size * scale);
		const int right = std::min(rowClip.x + rowClip.width, clip.x + clip.width);
		const int bottom = std::min(rowClip.y + rowClip.height, clip.y + clip.height);
		rowClip.x = std::max(rowClip.x, clip.x);
		rowClip.y = std::max(rowClip.y, clip.y);
		rowClip.width = right - rowClip.x;
		rowClip.height = bottom - rowClip.y;
		const string& binding = column >= 0 && node.binding == "cell.value" ? canvas.definition.elements[listIndex].tableColumns[column].field : node.binding;
		const auto field = std::find_if(item.fields.begin(), item.fields.end(), [&binding](const auto& bound) { return bound.first == binding; });
		const SBindingValue* value = binding.empty() || field == item.fields.end() ? nullptr : &field->second;
		const bool button = IsButtonControl(node.type);
		const bool checked = node.type == EElementType::ToggleButton
		    && (value && value->type == EBindingType::Toggle ? value->toggle : node.startsChecked);
		const int target = node.stateSourceIndex >= 0 ? node.stateSourceIndex : static_cast<int>(i);
		const bool childHover = hover && state.listHover.control == target;
		const bool childPressed = pressed && state.listPress.control == target;
		const bool childFocused = focused && state.listFocusControl == target;
		const SCanvas::SVisualInteraction interaction{ childHover, childFocused, childPressed, checked, node.disabled };
		if (node.type == EElementType::Panel || button)
		{
			AddQuad(itemPosition, itemSize, FadeColor(interaction.Color(node), opacity), zero, one, EUIShaderVariant::Rgba, rowClip);
			if (button && childFocused)
				AddFocusIndicator(canvas.GetFocusIndicator(node, listIndex), canvas, node, itemPosition, itemSize, scale, opacity, rowClip);
		}
		else if (node.type == EElementType::Image)
			AddImage(renderer, node.source, node.slice, itemPosition, itemSize, scale, FadeColor(node.color, opacity), rowClip);
		if (node.type == EElementType::Label || (button && node.subtreeEnd == static_cast<int>(i) + 1))
		{
			string text = checked && !node.checkedText.empty() ? node.checkedText : ResolveText(CurrentLocale(canvas), node, visual);
			if (binding == "row.text" || (row.definition.version == 1 && node.id == "text"))
				text = item.text;
			else if (value && value->type == EBindingType::Text)
				text = value->text;
			else if (value && value->type == EBindingType::Number)
				text.Format("%.6g", value->number);
			const ETextAlignment align = button && node.textAlignment == ETextAlignment::Automatic
				? ETextAlignment::Center : node.textAlignment;
			AddText(canvas, itemPosition, itemSize, text,
				node.fontSize * row.scale, FadeColor(interaction.TextColor(node), opacity), align,
				&rowClip, false, node.letterSpacing * row.scale);
		}
	}
	m_blend = listBlend;
}

void CCanvasRenderer::AddTableCells(const SCanvas& canvas, int listIndex, const SElement& table, const SElementState& state,
                                   const SListItemState* item, const Vec2& position, const Vec2& size,
                                   const SUIScissorRect& clip, IRenderer* renderer, float opacity)
{
	const float unit = size.x / TableColumnsWeight(table);
	const float padding = 8.0f * canvas.scale * state.transformScale;
	const uint32 color = FadeColor(table.textColor, opacity);
	float x = position.x;
	for (size_t i = 0; i < table.tableColumns.size(); ++i)
	{
		const STableColumn& column = table.tableColumns[i];
		const float width = unit * column.weight;
		if (item && column.cellTemplate)
		{
			AddListTemplate(canvas, listIndex, state, *item, static_cast<int>(i), Vec2(x, position.y),
			                Vec2(width, size.y), clip, renderer, opacity);
			x += width;
			continue;
		}
		string text = item ? ListCellText(*item, column.field) : ResolveLabel(column.text, canvas.locale);
		if (!item && state.listSortColumn == static_cast<int>(i))
			text += state.listSortDescending ? "  -" : "  +";
		AddText(canvas, Vec2(x + padding, position.y), Vec2(std::max(0.0f, width - 2.0f * padding), size.y),
		        text, table.fontSize * state.transformScale, color, ETextAlignment::Left, &clip);
		x += width;
	}
}

const SCanvasBatch* CCanvasRenderer::PrepareCanvas(SCanvas& canvas, const Vec2& clientSize,
                                                    IRenderer* renderer, IUIRenderer& ui,
                                                    const SUIDisplayContext& output, CTimeValue start)
{
	if (!clientSize.IsValid() || clientSize.x <= 0 || clientSize.y <= 0 || !output.width || !output.height)
		return nullptr;
	const uint32 lastLayoutPasses = canvas.layoutPasses;
	canvas.SetClientSize(clientSize);
	if (canvas.scale <= 0.0f)
		return nullptr;
	canvas.stats = {};
#if CRY_PLATFORM_WEB
	m_webOutput = renderer ? nullptr : &ui;
#endif
	if (m_imageGeneration != ui.GetDeviceGeneration())
	{
		m_images.clear();
		m_imageGeneration = ui.GetDeviceGeneration();
	}

	// The game's swap chain and the editor's DPI-scaled surface can differ from the host's client area.
	m_pixelsPerClientUnit = Vec2(output.width / clientSize.x, output.height / clientSize.y);
	auto font = m_fonts.find(canvas.definition.font);
	if (font == m_fonts.end())
		font = m_fonts.emplace(canvas.definition.font, std::make_unique<CFontAtlas>(canvas.definition.font)).first;
	m_font = font->second.get();
	const string locale = CurrentLocale(canvas);
	const bool drawText = m_font->Initialize(locale);
	if (canvas.definition.measuresText && drawText)
	{
		for (size_t i = 0; i < canvas.states.size(); ++i)
		{
			const SElement& element = canvas.definition.elements[i];
			if (!element.fitContent)
				continue;
			const string text = ResolveText(locale, element, canvas.states[i], canvas.VisualInteraction(static_cast<int>(i)).checked);
			Vec2 measured(ZERO);
			const float factor = element.fontSize * canvas.textScale / GlyphPixelSize;
			for (size_t begin = 0; begin < text.size();)
			{
				const size_t end = text.find('\n', begin);
				const STextLine& line = m_font->Shape(text.substr(begin, end == string::npos ? string::npos : end - begin));
				measured.x = std::max(measured.x, line.width * factor + line.spacingGaps * element.letterSpacing * canvas.textScale);
				measured.y += element.fontSize * canvas.textScale * 1.2f;
				if (end == string::npos)
					break;
				begin = end + 1;
			}
			canvas.SetMeasuredContent(static_cast<int>(i), measured);
		}
	}
	canvas.UpdateLayout();
	canvas.stats.layoutPasses = canvas.layoutPasses - lastLayoutPasses;
	if (canvas.stats.layoutPasses && gEnv->pTimer)
		canvas.stats.layoutMilliseconds = (gEnv->pTimer->GetAsyncTime() - start).GetMilliSeconds();
	const float now = static_cast<float>(start.GetValue() % CTimeValue::TIMEVALUE_PRECISION) / CTimeValue::TIMEVALUE_PRECISION;
	const float elapsed = canvas.lastDrawTime.IsValid() ? clamp_tpl((start - canvas.lastDrawTime).GetSeconds(), 0.0f, 0.25f) : 0.0f;
	canvas.lastDrawTime = start;
	const bool retain = canvas.retainBatches && !canvas.layoutOverlay && canvas.inspected < 0
		&& !canvas.guides.vertical && !canvas.guides.horizontal;
	if (retain)
	{
		const SCanvasBatchKey key{ locale, canvas.paintRevision, canvas.layoutPasses, m_imageGeneration, output.width,
			output.height, canvas.textScale, canvas.focus, canvas.hover, canvas.pressed, canvas.OpenDropdown(), canvas.highContrast, drawText,
			m_font->Generation() };
		if (!canvas.drawBatch || !(canvas.drawBatchKey == key))
		{
			if (!canvas.drawBatch)
				canvas.drawBatch = std::make_unique<SCanvasBatch>();
			SCanvasBatch& batch = *canvas.drawBatch;
			m_scratch.vertices.swap(batch.vertices);
			m_scratch.indices.swap(batch.indices);
			m_scratch.commands.swap(batch.commands);
			m_scratch.constants.swap(batch.constants);
			canvas.UpdateVisuals(elapsed);
			BuildBatch(canvas, renderer, output, locale, drawText, now);
			m_scratch.vertices.swap(batch.vertices);
			m_scratch.indices.swap(batch.indices);
			m_scratch.commands.swap(batch.commands);
			m_scratch.constants.swap(batch.constants);
			batch.visibleElements = canvas.stats.visibleElements;
			batch.visibleListRows = canvas.stats.visibleListRows;
			canvas.drawBatchKey = key;
		}
		canvas.stats.visibleElements = canvas.drawBatch->visibleElements;
		canvas.stats.visibleListRows = canvas.drawBatch->visibleListRows;
	}
	else
	{
		canvas.UpdateVisuals(elapsed);
		BuildBatch(canvas, renderer, output, locale, drawText, now);
	}
	const SCanvasBatch* batch = retain ? canvas.drawBatch.get() : &m_scratch;
	canvas.stats.drawCalls = static_cast<uint32>(batch->commands.size());
	canvas.stats.quads = static_cast<uint32>(batch->vertices.size() / 4);
	return batch;
}

bool CCanvasRenderer::Render(SCanvas& canvas, const Vec2& clientSize, IRenderer* renderer, IUIRenderer& ui,
                             const SUIDisplayContext& output, TUIRenderTargetHandle target)
{
	const CTimeValue start = gEnv->pTimer ? gEnv->pTimer->GetAsyncTime() : CTimeValue();
	const SCanvasBatch* batch = PrepareCanvas(canvas, clientSize, renderer, ui, output, start);
	if (!batch)
		return false;
	m_submitCommands.assign(batch->commands.begin(), batch->commands.end());
	if (!ResolveTextures(m_submitCommands, 0, renderer)
	    || !Submit(*batch, m_submitCommands, ui, output, canvas.definition.size,
	               canvas.scale * m_pixelsPerClientUnit.x, target))
		return false;
	RecordCpuTime(canvas, start);
	return true;
}

bool CCanvasRenderer::RenderLayers(const std::vector<SCanvas*>& canvases, const Vec2& clientSize,
                                   IRenderer* renderer, IUIRenderer& ui, const SUIDisplayContext& output,
                                   const SSoftwareMouseCursor* cursor)
{
	if (clientSize.x <= 0.0f || clientSize.y <= 0.0f || !output.width || !output.height
	    || (canvases.empty() && !cursor))
		return false;
	if (canvases.size() == 1 && !cursor)
		return Render(*canvases.front(), clientSize, renderer, ui, output);

	// The renderer consumes one screen frame per display context.
	m_screen.vertices.clear();
	m_screen.indices.clear();
	m_screen.commands.clear();
	m_screen.constants.clear();
	for (SCanvas* canvas : canvases)
	{
		const CTimeValue start = gEnv->pTimer ? gEnv->pTimer->GetAsyncTime() : CTimeValue();
		const SCanvasBatch* batch = PrepareCanvas(*canvas, clientSize, renderer, ui, output, start);
		if (!batch)
			continue;
		const uint32 vertexOffset = static_cast<uint32>(m_screen.vertices.size());
		const uint32 indexOffset = static_cast<uint32>(m_screen.indices.size());
		const size_t firstCommand = m_screen.commands.size();
		const uint32 constantsOffset = static_cast<uint32>(m_screen.constants.size() * sizeof(SUICommandConstants));
		m_screen.vertices.insert(m_screen.vertices.end(), batch->vertices.begin(), batch->vertices.end());
		m_screen.indices.insert(m_screen.indices.end(), batch->indices.begin(), batch->indices.end());
		m_screen.constants.insert(m_screen.constants.end(), batch->constants.begin(), batch->constants.end());
		for (SUIDrawCommand command : batch->commands)
		{
			command.firstIndex += indexOffset;
			command.baseVertex += vertexOffset;
			command.constantsOffset += constantsOffset;
			m_screen.commands.push_back(command);
		}
		if (!ResolveTextures(m_screen.commands, firstCommand, renderer))
			return false;
		RecordCpuTime(*canvas, start);
	}
	if (cursor && cursor->x >= 0.0f && cursor->x < clientSize.x && cursor->y >= 0.0f && cursor->y < clientSize.y)
	{
		// The authored hotspot is the top-left pixel. Use the same client-to-output
		// transform as hit testing and draw above every canvas, including modals.
		const Vec2 scale(output.width / clientSize.x, output.height / clientSize.y);
		const Vec2 start(cursor->x * scale.x, cursor->y * scale.y);
		const Vec2 end = start + Vec2(cursor->width * scale.x, cursor->height * scale.y);
		SUIDrawCommand command;
		command.firstIndex = static_cast<uint32>(m_screen.indices.size());
		command.baseVertex = static_cast<uint32>(m_screen.vertices.size());
		command.indexCount = 6;
		command.texture = cursor->texture;
		command.blend = EUIBlendMode::NormalStraight;
		command.scissor = { 0, 0, static_cast<int>(output.width), static_cast<int>(output.height) };
		command.constantsOffset = static_cast<uint32>(m_screen.constants.size() * sizeof(SUICommandConstants));
		m_screen.vertices.insert(m_screen.vertices.end(), {
			{ start, Vec2(0, 0), 0xffffffffu }, { Vec2(end.x, start.y), Vec2(1, 0), 0xffffffffu },
			{ end, Vec2(1, 1), 0xffffffffu }, { Vec2(start.x, end.y), Vec2(0, 1), 0xffffffffu } });
		m_screen.indices.insert(m_screen.indices.end(), { 0, 1, 2, 0, 2, 3 });
		m_screen.constants.emplace_back();
		m_screen.commands.push_back(command);
	}
	return Submit(m_screen, m_screen.commands, ui, output, clientSize, output.width / clientSize.x, 0);
}

bool CCanvasRenderer::ResolveTextures(std::vector<SUIDrawCommand>& commands, size_t first, IRenderer* renderer)
{
	for (size_t i = first; i < commands.size(); ++i)
	{
		SUIDrawCommand& command = commands[i];
		if (command.shader != EUIShaderVariant::Alpha)
			continue;
		IUIRenderer* output = nullptr;
#if CRY_PLATFORM_WEB
		output = m_webOutput;
#endif
		command.texture = m_font->UpdateTexture(renderer, output, m_imageGeneration, static_cast<uint32>(command.texture));
		if (!command.texture)
			return false;
	}
	return true;
}

bool CCanvasRenderer::Submit(const SCanvasBatch& batch, const std::vector<SUIDrawCommand>& commands, IUIRenderer& ui,
                              const SUIDisplayContext& output, const Vec2& logicalSize, float dpiScale,
                              TUIRenderTargetHandle target)
{
	if (commands.empty() && !target)
		return true;
	SUIFrameDesc desc;
	desc.frameId = ++m_frameId;
	desc.deviceGeneration = m_imageGeneration;
	desc.displayContext = output.id;
	desc.viewportWidth = output.width;
	desc.viewportHeight = output.height;
	desc.logicalWidth = logicalSize.x;
	desc.logicalHeight = logicalSize.y;
	desc.dpiScale = dpiScale;
	desc.renderTarget = target;

	SUIFrameCounts counts;
	counts.vertexCount = static_cast<uint32>(batch.vertices.size());
	counts.indexCount = static_cast<uint32>(batch.indices.size());
	counts.commandCount = static_cast<uint32>(commands.size());
	counts.constantsSize = static_cast<uint32>(batch.constants.size() * sizeof(SUICommandConstants));
	TUIFrameHandle frame = 0;
	SUIFrameWriteView view;
	if (!ui.AcquireFrame(desc, counts, frame, view))
		return false;

	if (counts.commandCount)
	{
		std::memcpy(view.pConstants, batch.constants.data(), counts.constantsSize);
		std::memcpy(view.pVertices, batch.vertices.data(), batch.vertices.size() * sizeof(SUIVertex));
		std::memcpy(view.pIndices, batch.indices.data(), batch.indices.size() * sizeof(uint32));
		std::memcpy(view.pCommands, commands.data(), commands.size() * sizeof(SUIDrawCommand));
	}
	ui.SubmitFrame(frame);
	return true;
}

void CCanvasRenderer::RecordCpuTime(SCanvas& canvas, CTimeValue start)
{
	if (!gEnv->pTimer)
		return;
	canvas.stats.submitMilliseconds = (gEnv->pTimer->GetAsyncTime() - start).GetMilliSeconds();
	canvas.cpuTimings[canvas.cpuFrames++ % canvas.cpuTimings.size()] = canvas.stats.submitMilliseconds;
}

static uint64 HashLayerData(uint64 signature, const void* data, size_t size)
{
	const auto* bytes = static_cast<const uint8*>(data);
	for (size_t i = 0; i < size; ++i)
		signature = (signature ^ bytes[i]) * 1099511628211ULL;
	return signature;
}

void CCanvasRenderer::BuildBatch(SCanvas& canvas, IRenderer* renderer, const SUIDisplayContext& output,
	const string& locale, bool drawText, float now)
{
#if !defined(_RELEASE)
	canvas.batchBreakdown = {};
#endif
	m_scratch.vertices.clear();
	m_scratch.indices.clear();
	m_scratch.commands.clear();
	m_scratch.constants.clear();
	m_startNewCommand = false;
	m_outputUVScale = Vec2(1.0f / output.width, 1.0f / output.height);
	m_geometryTransform = nullptr;
	m_pageOffset = Vec2(ZERO);
	m_pageOpacity = 1.0f;
	m_blend = EUIBlendMode::NormalPremultiplied;
	m_maskOp = EUIMaskOp::None;
	m_stencilDepth = 0;
	m_constants = {};
	const Vec2& clientSize = canvas.clientSize;
	const Vec2 zero(ZERO);
	const Vec2 one(1.0f, 1.0f);
	const SUIScissorRect clip{ 0, 0, static_cast<int32>(output.width), static_cast<int32>(output.height) };
	if (canvas.pageScrim.width > 0.0f && canvas.pageScrim.color)
		AddQuad(zero, Vec2(clientSize.x * canvas.pageScrim.width, clientSize.y), canvas.pageScrim.color,
			zero, one, EUIShaderVariant::Rgba, clip);
	m_pageOffset = canvas.pageOffset * canvas.scale;
	m_geometryOrigin = ToOutputPixels(canvas.origin);
	m_geometryScale = m_pixelsPerClientUnit * canvas.scale;
	m_pageOpacity = canvas.pageOpacity;
	if (m_pageOpacity <= 0.0f)
		return;
	if (canvas.definition.backdrop)
		AddQuad(zero, clientSize, canvas.highContrast ? canvas.definition.backdrop & 0xff000000u : canvas.definition.backdrop,
			zero, one, EUIShaderVariant::Rgba, clip);

	struct SMaskScope
	{
		size_t end;
		SUICommandConstants parentConstants;
		Vec2 position;
		Vec2 size;
		SUIScissorRect clip;
		float radius;
		EMaskShape shape;
		const SVisualTransform* transform;
	};
	std::vector<SMaskScope> masks;
	struct SRetainedScope
	{
		size_t end;
		size_t command;
		size_t vertices;
		size_t constants;
	};
	std::optional<SRetainedScope> retained;
	const auto closeRetainedLayer = [&](size_t index)
	{
		if (!retained || retained->end > index)
			return;
		SUIDrawCommand& marker = m_scratch.commands[retained->command];
		const auto first = m_scratch.commands.begin() + retained->command + 1;
		// A backdrop needs the live pixels drawn before the group. Draw these
		// groups in place so the blur samples the same background as before.
		if (first != m_scratch.commands.end() && std::none_of(first, m_scratch.commands.end(),
			[](const SUIDrawCommand& command) { return command.shader == EUIShaderVariant::BackdropBlur; }))
		{
			marker.layerCommandCount = static_cast<uint32>(m_scratch.commands.end() - first);
			uint64 signature = HashLayerData(14695981039346656037ULL, m_scratch.vertices.data() + retained->vertices,
				(m_scratch.vertices.size() - retained->vertices) * sizeof(SUIVertex));
			for (auto cmd = first; cmd != m_scratch.commands.end(); ++cmd)
			{
				signature = HashLayerData(signature, &*cmd, sizeof(SUIDrawCommand));
				const auto& constants = m_scratch.constants[cmd->constantsOffset / sizeof(SUICommandConstants)];
				signature = HashLayerData(signature, &constants.softClipRectangle, sizeof(Vec4));
				signature = HashLayerData(signature, &constants.softClipSoftness, sizeof(Vec4));
			}
			m_scratch.constants[retained->constants].layerSignature = signature;
		}
		m_startNewCommand = true;
		retained.reset();
	};
	const auto closeMasks = [&](size_t index)
	{
		while (!masks.empty() && masks.back().end <= index)
		{
			const SMaskScope& scope = masks.back();
			if (scope.shape == EMaskShape::Rounded)
			{
				m_geometryTransform = scope.transform;
				DrawRoundedMask(scope.position, scope.size, scope.radius, scope.clip, EUIMaskOp::Pop, m_stencilDepth);
				m_maskOp = --m_stencilDepth ? EUIMaskOp::Test : EUIMaskOp::None;
			}
			m_constants = scope.parentConstants;
			masks.pop_back();
		}
	};
	const int tooltipIndex = canvas.FindElement(canvas.definition.tooltipTarget.c_str());
	const string tooltip = tooltipIndex >= 0 ? canvas.ResolveTooltip(locale) : string();
	const int dropdown = canvas.OpenDropdown();
	for (size_t i = 0; i < canvas.definition.elements.size(); ++i)
	{
		closeMasks(i);
		closeRetainedLayer(i);
		const SElement& element = canvas.definition.elements[i];
		SElementState& state = canvas.states[i];
		m_geometryTransform = state.geometryTransform.active ? &state.geometryTransform : nullptr;
		if (!canvas.IsVisible(static_cast<int>(i)) && element.mask != EMaskShape::None)
		{
			i = static_cast<size_t>(element.subtreeEnd - 1);
			continue;
		}
		if (state.opacity <= 0.0f)
			continue;
		const float opacity = state.opacity;
		const SRect visible = state.geometryTransform.Bounds(state.visualBounds).Intersect(state.visualClip);
		if (visible.size.x <= 0 || visible.size.y <= 0)
			continue;
		++canvas.stats.visibleElements;
		const Vec2 position = canvas.origin + state.visualBounds.position * canvas.scale;
		const Vec2 size = state.visualBounds.size * canvas.scale;
		const float fontSize = element.fontSize * state.transformScale;
		const SUIScissorRect elementClip = Clip(canvas.origin + visible.position * canvas.scale, visible.size * canvas.scale);
		if (element.retainer && !retained && masks.empty() && m_pageOpacity == 1.0f && m_pageOffset.IsZero())
		{
			if (!state.retainedLayerId)
				state.retainedLayerId = ++m_nextRetainedLayer;
			const size_t command = m_scratch.commands.size();
			const size_t constants = m_scratch.constants.size();
			const auto* transform = m_geometryTransform;
			m_geometryTransform = nullptr;
			m_blend = EUIBlendMode::NormalPremultiplied;
			m_startNewCommand = true;
			AddQuad(zero, clientSize, 0xffffffffu, zero, one, EUIShaderVariant::RetainedLayer, clip, state.retainedLayerId);
			m_geometryTransform = transform;
			m_scratch.constants[constants].layerRefreshFrames = element.refreshFrames;
			m_scratch.constants[constants].layerRefreshRequest = state.layerRefreshRequest;
			retained = SRetainedScope{ static_cast<size_t>(element.subtreeEnd), command, m_scratch.vertices.size(), constants };
		}
		if (element.mask != EMaskShape::None)
		{
			const float referenceScale = canvas.scale * state.transformScale;
			const float radius = element.maskRadius * referenceScale;
			masks.push_back({ static_cast<size_t>(element.subtreeEnd), m_constants, position, size, elementClip, radius, element.mask, m_geometryTransform });
			if (element.mask == EMaskShape::Rounded)
			{
				++m_stencilDepth;
				DrawRoundedMask(position, size, radius, elementClip, EUIMaskOp::Push, m_stencilDepth);
				m_maskOp = EUIMaskOp::Test;
			}
			else
			{
				const Vec2 start = ToOutputPixels(position);
				const Vec2 end = ToOutputPixels(position + size);
				m_constants.softClipRectangle = Vec4(start.x, start.y, end.x, end.y);
				const Vec2 pixels = m_pixelsPerClientUnit * referenceScale;
				m_constants.softClipSoftness = Vec4(element.maskFeather.x * pixels.x, element.maskFeather.y * pixels.y,
					element.maskFeather.z * pixels.x, element.maskFeather.w * pixels.y);
			}
		}
		if (element.blurRadius > 0.0f)
		{
			m_blend = EUIBlendMode::NormalPremultiplied;
			m_constants.blurRadius = element.blurRadius * m_geometryScale.x * state.transformScale;
			m_startNewCommand = true;
			AddQuad(position, size, FadeColor(0xffffffffu, opacity), zero, one, EUIShaderVariant::BackdropBlur, elementClip);
			m_constants.blurRadius = 0.0f;
		}
		m_blend = element.blend;
		const bool isButton = element.type == EElementType::ToggleButton || element.type == EElementType::Button;
		const bool isTextField = element.type == EElementType::TextField && !element.keySelector;
		const auto interaction = canvas.VisualInteraction(static_cast<int>(i));
		const bool focused = interaction.focused;
		const auto focusIndicator = focused ? canvas.GetFocusIndicator(element, static_cast<int>(i)) : SCanvas::EFocusIndicator::None;
		const bool showArrows = focused || interaction.hovered;
		const uint32 textColor = FadeColor(canvas.highContrast ? 0xffffffffu : state.stateTextColor, opacity);
		if (element.type == EElementType::Slider && element.valueScale > 0.0f)
		{
			const float gutter = ChoiceGutter(size.x, fontSize * canvas.scale);
			const Vec2 track = ValueSliderTrack(size.x, gutter);
			const float height = std::min(size.y, 16.0f * canvas.scale * state.transformScale);
			const float edge = std::min(height * 0.5f, canvas.scale);
			const Vec2 start = position + Vec2(track.x, (size.y - height) * 0.5f);
			const float width = track.y - track.x;
			AddQuad(start, Vec2(width, edge), textColor, zero, one, EUIShaderVariant::Rgba, elementClip);
			AddQuad(start + Vec2(0, height - edge), Vec2(width, edge), textColor, zero, one, EUIShaderVariant::Rgba, elementClip);
			AddQuad(start, Vec2(edge, height), textColor, zero, one, EUIShaderVariant::Rgba, elementClip);
			AddQuad(start + Vec2(width - edge, 0), Vec2(edge, height), textColor, zero, one, EUIShaderVariant::Rgba, elementClip);
			AddQuad(start, Vec2(width * state.value, height), textColor, zero, one, EUIShaderVariant::Rgba, elementClip);
			if (drawText)
			{
				const float labelInset = gutter * 1.4f;
				const float displayValue = element.valueOffset + state.value * element.valueScale;
				AddText(canvas, position + Vec2(labelInset, 0), Vec2(track.x - labelInset, size.y),
					string().Format("%.3g", displayValue), fontSize, textColor, ETextAlignment::Left, &elementClip);
				if (showArrows)
					AddChoiceArrows(canvas, position, size, gutter, fontSize, textColor, elementClip);
			}
			continue;
		}
		uint32 color = state.hasAnimationColor ? state.animationColor : state.stateColor;
		if (canvas.highContrast && (isButton || isTextField || element.type == EElementType::Dropdown))
			color = interaction.disabled ? 0xff333333u : interaction.checked ? 0xff795000u
				: showArrows ? 0xff775311u : 0xff181818u;
		const string& imageSource = state.imageSource.empty() ? element.source : state.imageSource;
		const float rotation = element.rotation + state.presentation.rotationDegrees;
		if (rotation != 0.0f)
		{
			TUITextureHandle texture = 0;
			if (element.type == EElementType::Image)
			{
				const SImage image = ResolveImage(renderer, imageSource);
				if (!image.handle)
					continue;
				texture = image.handle;
			}
			const float angle = DEG2RAD(rotation);
			const float sine = std::sin(angle);
			const float cosine = std::cos(angle);
			const Vec2 center = position + size * 0.5f;
			const auto corner = [&](float x, float y)
			{
				const Vec2 offset(size.x * x, size.y * y);
				return ToOutputPixels(center + Vec2(offset.x * cosine - offset.y * sine, offset.x * sine + offset.y * cosine));
			};
			const uint32 tint = FadeColor(color, opacity);
			const SUIScissorRect parentClip = Clip(canvas.origin + state.visualClip.position * canvas.scale,
				state.visualClip.size * canvas.scale);
			AddQuad({
				{ corner(-0.5f, -0.5f), zero, tint },
				{ corner(0.5f, -0.5f), Vec2(1, 0), tint },
				{ corner(0.5f, 0.5f), one, tint },
				{ corner(-0.5f, 0.5f), Vec2(0, 1), tint },
			}, EUIShaderVariant::Rgba, parentClip, texture);
			continue;
		}
		if (element.type == EElementType::Image)
		{
			AddImage(renderer, imageSource, element.slice, position, size, canvas.scale * state.transformScale,
				FadeColor(color, opacity), elementClip);
			continue;
		}
		if (element.type != EElementType::Label)
		{
			const uint32 tint = FadeColor(color, opacity);
			if (element.backgroundSlant != 0.0f)
			{
				const float limit = std::max(0.0f, size.x - 1.0f);
				const float slant = clamp_tpl(element.backgroundSlant * canvas.scale * state.transformScale, -limit, limit);
				const Vec2 topInset(std::max(0.0f, slant), 0);
				const Vec2 bottomInset(std::max(0.0f, -slant), 0);
				AddQuad({
					{ position + topInset, zero, tint },
					{ position + Vec2(size.x, 0) - bottomInset, Vec2(1, 0), tint },
					{ position + size - topInset, one, tint },
					{ position + Vec2(0, size.y) + bottomInset, Vec2(0, 1), tint },
				}, EUIShaderVariant::Rgba, elementClip);
			}
			else
				AddQuad(position, size, tint, zero, one, EUIShaderVariant::Rgba, elementClip);
		}
		if (element.type == EElementType::ProgressBar)
		{
			AddQuad(position, Vec2(size.x * state.value, size.y), FadeColor(element.checkedColor, opacity),
				zero, one, EUIShaderVariant::Rgba, elementClip);
		}
		if (element.type == EElementType::Slider || element.type == EElementType::Scrollbar)
		{
			const bool vertical = element.type == EElementType::Scrollbar;
			float value = state.value;
			Vec2 thumb = size;
			if (vertical)
			{
				const int targetIndex = canvas.FindElement(element.target.c_str());
				if (targetIndex >= 0)
				{
					const auto& scrolled = canvas.states[targetIndex];
					const auto& targetElement = canvas.definition.elements[targetIndex];
					const float height = scrolled.bounds.size.y;
					const float maximum = targetElement.type == EElementType::List ? scrolled.ListScrollLimit(targetElement) : scrolled.scrollLimit;
					value = maximum > 0 ? scrolled.scroll / maximum : 0;
					thumb.y *= height > 0 ? clamp_tpl(height / (height + maximum), 0.1f, 1.0f) : 1.0f;
				}
			}
			else
				thumb.x = std::min(size.x, 14.0f * canvas.scale);
			if (element.range)
			{
				const float span = size.x - thumb.x;
				const Vec2 upper(span * state.upperValue, 0);
				const Vec2 lower(span * state.value, 0);
				AddQuad(position + lower + Vec2(thumb.x * 0.5f, size.y * 0.4f),
				        Vec2(upper.x - lower.x, size.y * 0.2f), FadeColor(element.checkedColor, opacity),
				        zero, one, EUIShaderVariant::Rgba, elementClip);
				AddQuad(position + upper, thumb, focused && state.adjustUpper ? textColor : FadeColor(element.checkedColor, opacity),
				        zero, one, EUIShaderVariant::Rgba, elementClip);
			}
			AddQuad(position + (size - thumb) * value, thumb, FadeColor(element.checkedColor, opacity),
				zero, one, EUIShaderVariant::Rgba, elementClip);
		}
		const bool editingSearch = static_cast<int>(i) == dropdown && element.searchable;
		if (focusIndicator != SCanvas::EFocusIndicator::None && !isTextField && !editingSearch)
			AddFocusIndicator(focusIndicator, canvas, element, position, size, canvas.scale * state.transformScale, opacity, elementClip);
		if ((!drawText && !isTextField) || (isButton && element.subtreeEnd > static_cast<int>(i) + 1)
		    || element.type == EElementType::Panel || element.type == EElementType::ProgressBar
		    || element.type == EElementType::Scrollbar || element.type == EElementType::Slider)
			continue;

		if (element.choiceStepper)
		{
			string value;
			if (element.type == EElementType::Dropdown)
				value = ResolveChoiceLabel(element.choices[state.selected], locale);
			else if (element.type == EElementType::ToggleButton)
				value = ResolveText(locale, element, state, interaction.checked);
			else
			{
				const auto selected = std::find_if(state.items.begin(), state.items.end(),
					[&state](const auto& item) { return item.key == state.selectedRow; });
				if (selected != state.items.end())
					value = selected->text;
			}
			const float gutter = ChoiceGutter(size.x, fontSize * canvas.scale);
			AddText(canvas, position + Vec2(gutter * 1.4f, 0), Vec2(size.x - 2.4f * gutter, size.y),
				value, fontSize, textColor, ETextAlignment::Left, &elementClip);
			if (showArrows)
				AddChoiceArrows(canvas, position, size, gutter, fontSize, textColor, elementClip);
		}
		else if (element.type == EElementType::List)
		{
			const float scale = canvas.scale * state.transformScale;
			const float maxScroll = state.ListScrollLimit(element);
			state.scroll = std::min(state.scroll, maxScroll);
			const size_t columns = ListColumns(element);
			const size_t count = state.ListCount(element);
			const float width = size.x / columns;
			const float header = element.tableColumns.empty() ? 0.0f : std::min(size.y, element.rowHeight * scale);
			if (header > 0.0f)
			{
				const Vec2 headerSize(size.x, header);
				AddQuad(position, headerSize, FadeColor(element.hoverColor, opacity), zero, one, EUIShaderVariant::Rgba, elementClip);
				AddTableCells(canvas, static_cast<int>(i), element, state, nullptr, position, headerSize, elementClip, renderer, opacity);
			}
			const float startY = position.y + header - state.scroll * scale;
			const float clippedTop = canvas.origin.y + visible.position.y * canvas.scale;
			const float visibleY = std::max(clippedTop, position.y + header);
			const size_t first = state.ListRowAt(element, (visibleY - startY) / scale);
			const float endY = clippedTop + visible.size.y * canvas.scale;
			const int bodyTop = Clip(Vec2(position.x, position.y + header), Vec2(size.x, 1.0f)).y;
			for (size_t item = first * columns; item < count; ++item)
			{
				const size_t row = item / columns;
				const float rowY = startY + state.ListRowStart(element, row) * scale;
				const float rowHeight = state.ListRowHeight(element, row) * scale;
				if (rowY >= endY)
					break;
				if (rowY < endY && rowY + rowHeight > visibleY)
					++canvas.stats.visibleListRows;
				const Vec2 cellPosition(position.x + (item % columns) * width, rowY);
				const Vec2 cellSize(width, rowHeight);
				SUIScissorRect cellClip = Clip(cellPosition, cellSize);
				const int right = std::min(cellClip.x + cellClip.width, elementClip.x + elementClip.width);
				const int bottom = std::min(cellClip.y + cellClip.height, elementClip.y + elementClip.height);
				cellClip.x = std::max(elementClip.x, cellClip.x);
				cellClip.y = std::max(std::max(elementClip.y, cellClip.y), bodyTop);
				cellClip.width = std::max(0, right - cellClip.x);
				cellClip.height = std::max(0, bottom - cellClip.y);
				AddListRow(canvas, static_cast<int>(i), element, state, item, cellPosition, cellSize, cellClip, renderer, opacity);
			}
		}
		else if (element.type == EElementType::Tabs)
		{
			const Vec2 tabSize(size.x / element.choices.size(), size.y);
			for (int tab = 0; tab < static_cast<int>(element.choices.size()); ++tab)
			{
				const Vec2 tabPos = position + Vec2(tabSize.x * tab, 0);
				if (tab == state.selected)
					AddQuad(tabPos, tabSize, FadeColor(element.checkedColor, opacity), zero, one, EUIShaderVariant::Rgba, elementClip);
				AddText(canvas, tabPos, tabSize, ResolveChoiceLabel(element.choices[tab], locale), fontSize, textColor,
					element.textAlignment == ETextAlignment::Automatic ? ETextAlignment::Center : element.textAlignment,
					&elementClip, false, element.letterSpacing * state.transformScale);
			}
		}
		else if (element.type == EElementType::Dropdown)
		{
			const float gutter = std::min(size.x * 0.22f, fontSize * canvas.scale * 1.6f);
			AddText(canvas, position + Vec2(gutter, 0), Vec2(size.x - 2 * gutter, size.y),
				ResolveChoiceLabel(element.choices[state.selected], locale), fontSize, textColor,
				element.textAlignment == ETextAlignment::Automatic ? ETextAlignment::Center : element.textAlignment,
				&elementClip, false, element.letterSpacing * state.transformScale);
			const float halfWidth = std::min(gutter * 0.20f, size.y * 0.16f);
			const float halfHeight = halfWidth * 0.58f;
			const Vec2 center = position + Vec2(size.x - gutter * 0.5f, size.y * 0.5f);
			AddQuad({
				{ ToOutputPixels(center + Vec2(-halfWidth, -halfHeight)), zero, textColor },
				{ ToOutputPixels(center + Vec2(halfWidth, -halfHeight)), zero, textColor },
				{ ToOutputPixels(center + Vec2(halfWidth * 0.1f, halfHeight)), zero, textColor },
				{ ToOutputPixels(center + Vec2(-halfWidth * 0.1f, halfHeight)), zero, textColor },
			}, EUIShaderVariant::Rgba, elementClip);
		}
		else if (isTextField)
		{
			if (drawText)
			{
				if (element.multiline)
					AddMultilineField(canvas, element, state, position, size, elementClip, textColor, focused, now);
				else if (element.numeric)
				{
					const float gutter = ChoiceGutter(size.x, fontSize * canvas.scale);
					AddTextField(canvas, element, state, position, Vec2(size.x - gutter, size.y),
						elementClip, textColor, focused, now);
					const Vec2 corner = position + Vec2(size.x - gutter, 0);
					const Vec2 arrowSize(gutter, size.y * 0.5f);
					AddQuad(corner, Vec2(gutter, size.y), FadeColor(element.hoverColor, opacity), zero, one,
						EUIShaderVariant::Rgba, elementClip);
					AddText(canvas, corner, arrowSize, "+", fontSize, textColor, ETextAlignment::Center, &elementClip);
					AddText(canvas, corner + Vec2(0, arrowSize.y), arrowSize, "-", fontSize, textColor, ETextAlignment::Center, &elementClip);
				}
				else
					AddTextField(canvas, element, state, position, size, elementClip, textColor, focused, now);
			}
			if (focusIndicator == SCanvas::EFocusIndicator::Outline)
				AddInputOutline(position, size, canvas.scale * state.transformScale, opacity, canvas.highContrast, elementClip);
			else if (element.borderColor)
				AddInputOutline(position, size, canvas.scale * state.transformScale, opacity, false, elementClip, element.borderColor);
		}
		else if (!element.spans.empty())
			AddRichText(canvas, element, state, position, size, elementClip, renderer, opacity);
		else
		{
			const Vec4& pad = element.layout.padding;
			const float scale = canvas.scale * state.transformScale;
			const Vec2 textPosition = position + Vec2(pad.x, pad.y) * scale;
			const Vec2 textSize = size - Vec2(pad.x + pad.z, pad.y + pad.w) * scale;
			const ETextAlignment alignment = isButton && element.textAlignment == ETextAlignment::Automatic
				? ETextAlignment::Center : element.textAlignment;
			const string text = state.capturingKey ? ResolveLabel("Press a key", locale)
				: static_cast<int>(i) == tooltipIndex && !tooltip.empty() ? tooltip : ResolveText(locale, element, state, interaction.checked);
			AddText(canvas, textPosition, textSize, text, fontSize, textColor, alignment, &elementClip,
				element.type == EElementType::Label, element.letterSpacing * state.transformScale, element.textAlignTop);
		}
	}
	closeMasks(canvas.definition.elements.size());
	closeRetainedLayer(canvas.definition.elements.size());
	m_geometryTransform = nullptr;
	m_blend = EUIBlendMode::NormalPremultiplied;

	if (dropdown >= 0)
	{
		const SElement& element = canvas.definition.elements[dropdown];
		const auto popup = canvas.GetChoicePopup();
		for (int i = 0; i < popup.rows; ++i)
		{
			const SRect choice = popup.RowBounds(i);
			const Vec2 position = canvas.origin + choice.position * canvas.scale;
			const Vec2 size = choice.size * canvas.scale;
			const int option = canvas.DropdownChoice(popup, i);
			const uint32 color = option == -2 ? element.pressedColor
				: canvas.IsChoiceFocused(option) ? element.checkedColor : element.color;
			AddQuad(position, size, color, zero, one, EUIShaderVariant::Rgba, clip);
			if (drawText && option >= 0)
				AddText(canvas, position, size, ResolveChoiceLabel(element.choices[option], locale),
					element.fontSize * canvas.states[dropdown].transformScale, element.textColor,
					element.textAlignment == ETextAlignment::Automatic ? ETextAlignment::Center : element.textAlignment,
					nullptr, false, element.letterSpacing * canvas.states[dropdown].transformScale);
			else if (drawText && option == -2)
			{
				const string filter = canvas.DropdownFilter();
				AddText(canvas, position + Vec2(8 * canvas.scale, 0), size, filter.empty() ? string("Search...") : filter,
					element.fontSize, element.textColor, ETextAlignment::Left, &clip);
			}
			if (option == -2 && (element.focusStroke.value_or(true) || canvas.highContrast))
				AddInputOutline(position, size, canvas.scale * canvas.states[dropdown].transformScale,
					1.0f, canvas.highContrast, clip);
		}
	}

	if (canvas.layoutOverlay)
	{
		for (int i = 0; i < static_cast<int>(canvas.states.size()); ++i)
		{
			if (!canvas.IsVisible(i) || i == canvas.inspected)
				continue;
			const SElementState& state = canvas.states[i];
			const SRect clipped = state.geometryTransform.Bounds(state.visualBounds).Intersect(state.visualClip);
			const Vec2 position = canvas.origin + clipped.position * canvas.scale;
			const Vec2 size = clipped.size * canvas.scale;
			const uint32 color = i == canvas.focus ? 0xff80ecb7u : i == canvas.hover ? 0xff6dcdf4u : 0x80404070u;
			const float edge = 1.0f;
			if (size.x < edge || size.y < edge)
				continue;
			AddQuad(position, Vec2(size.x, edge), color, zero, one, EUIShaderVariant::Rgba, clip);
			AddQuad(position + Vec2(0, size.y - edge), Vec2(size.x, edge), color, zero, one, EUIShaderVariant::Rgba, clip);
			AddQuad(position, Vec2(edge, size.y), color, zero, one, EUIShaderVariant::Rgba, clip);
			AddQuad(position + Vec2(size.x - edge, 0), Vec2(edge, size.y), color, zero, one, EUIShaderVariant::Rgba, clip);
		}
	}
	if (canvas.IsVisible(canvas.inspected))
	{
		const SElementState& state = canvas.states[canvas.inspected];
		const SRect bounds = state.geometryTransform.Bounds(state.visualBounds);
		const Vec2 position = canvas.origin + bounds.position * canvas.scale;
		const Vec2 size = bounds.size * canvas.scale;
		SElementAnchorGeometry anchors;
		const bool hasAnchors = canvas.GetAnchorGeometry(canvas.inspected, anchors);
		if (canvas.layoutOverlay && hasAnchors)
		{
			const Vec2 radius(5, 5);
			AddQuad(anchors.minimum - radius, radius * 2, 0xff63c7f0u, zero, one, EUIShaderVariant::Rgba, clip);
			if (anchors.maximum != anchors.minimum)
				AddQuad(anchors.maximum - radius, radius * 2, 0xffffb75eu, zero, one, EUIShaderVariant::Rgba, clip);
		}
		if (size.x > 0 && size.y > 0)
		{
			const Vec2 pixel(1.0f / m_pixelsPerClientUnit.x, 1.0f / m_pixelsPerClientUnit.y);
			const auto draw = [&](const Vec2& start, const Vec2& extent, uint32 color)
			{
				AddQuad(start, extent, color, zero, one, EUIShaderVariant::Rgba, clip, 0, true);
			};
			constexpr uint32 selection = 0xff80ecb7u;
			const Vec2 horizontal(size.x + pixel.x * 2, pixel.y);
			const Vec2 vertical(pixel.x, size.y);
			draw(position - pixel, horizontal, selection);
			draw(position + Vec2(-pixel.x, size.y), horizontal, selection);
			draw(position - Vec2(pixel.x, 0), vertical, selection);
			draw(position + Vec2(size.x, 0), vertical, selection);

			const bool freelyPositioned = canvas.definition.version == 1 || hasAnchors;
			for (const SCanvasResizeHandle& handle : CanvasResizeHandles)
			{
				if (!handle.IsAvailable(freelyPositioned))
					continue;
				const Vec2 center = handle.Center(position, size);
				draw(center - pixel * 4, pixel * 8, 0xff222a27u);
				draw(center - pixel * 3, pixel * 6, 0xffe8efecu);
			}
		}
	}
	if (canvas.guides.vertical)
		AddQuad(Vec2(canvas.guides.position.x, 0), Vec2(1.0f / m_pixelsPerClientUnit.x, canvas.clientSize.y),
			0xc060bdf3u, zero, one, EUIShaderVariant::Rgba, clip, 0, true);
	if (canvas.guides.horizontal)
		AddQuad(Vec2(0, canvas.guides.position.y), Vec2(canvas.clientSize.x, 1.0f / m_pixelsPerClientUnit.y),
			0xc060bdf3u, zero, one, EUIShaderVariant::Rgba, clip, 0, true);
#if !defined(_RELEASE)
	for (size_t i = 1; i < m_scratch.commands.size(); ++i)
	{
		const auto& previous = m_scratch.commands[i - 1];
		const auto& current = m_scratch.commands[i];
		const auto& a = previous.scissor;
		const auto& b = current.scissor;
		canvas.batchBreakdown.texture += previous.texture != current.texture;
		canvas.batchBreakdown.clipping += a.x != b.x || a.y != b.y || a.width != b.width || a.height != b.height;
		canvas.batchBreakdown.blending += previous.blend != current.blend;
		canvas.batchBreakdown.masking += previous.maskOp != current.maskOp || previous.stencilRef != current.stencilRef;
		canvas.batchBreakdown.shader += previous.shader != current.shader;
	}
#endif
}
}
