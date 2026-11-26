#include "StdAfx.h"
#include "CanvasRenderer.h"
#include "Canvas.h"
#include "UnicodeGraphemes.h"

#include <CryRenderer/IRenderer.h>
#include <CryString/UnicodeIterator.h>
#include <CrySystem/File/ICryPak.h>
#include <CrySystem/ILocalizationManager.h>
#include <CrySystem/ITimer.h>

#include <ft2build.h>
#include FT_FREETYPE_H

#include <algorithm>
#include <cmath>
#include <cstring>
#include <unordered_map>

namespace Cry::GameUI
{
namespace
{
constexpr int AtlasSize = 1024;
constexpr int GlyphPixelSize = 48;
constexpr uint32 MaxAtlasPages = 24;
constexpr const char* FontPaths[] = { "%ENGINE%/Fonts/NotoSansSC-Regular.ttf", "%ENGINE%/Fonts/VeraMono.ttf" };

struct SGlyph
{
	Vec2  position = Vec2(ZERO);
	Vec2  size = Vec2(ZERO);
	Vec2  bearing = Vec2(ZERO);
	float advance = 0.0f;
	uint32 page = 0;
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

const string& LocalizedText(const string& locale, const SElement& element, const SElementState& state)
{
	if (element.translations.empty() || state.text != element.text)
		return state.text;
	const string* languageText = nullptr;
	const size_t separator = locale.find_first_of("-_");
	const string language = separator == string::npos ? locale : locale.substr(0, separator);
	for (const auto& translation : element.translations)
	{
		if (translation.first.CompareNoCase(locale.c_str()) == 0)
			return translation.second;
		if (translation.first.CompareNoCase(language.c_str()) == 0)
			languageText = &translation.second;
	}
	return languageText ? *languageText : state.text;
}
}

class CFontAtlas
{
	struct SFace
	{
		std::vector<uint8> bytes;
		FT_Face face = nullptr;
	};

	struct SPage
	{
		SPage() : pixels(AtlasSize * AtlasSize, 0) {}

		std::vector<uint8> pixels;
		uint32 texture = 0;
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
			if (font.face)
				FT_Done_Face(font.face);
		}
		if (m_library)
			FT_Done_FreeType(m_library);
	}

	bool Initialize()
	{
		if (m_ready)
			return true;
		if (m_loadAttempted)
			return false;
		m_loadAttempted = true;

		if (!gEnv->pCryPak || FT_Init_FreeType(&m_library))
			return false;
		ICryPak& pak = *gEnv->pCryPak;
		const char* paths[] = { m_primary.c_str(), FontPaths[0], FontPaths[1] };
		for (size_t i = 0; i < CRY_ARRAY_COUNT(paths); ++i)
		{
			if (!*paths[i] || (i > 0 && m_primary == paths[i]))
				continue;
			SFace& font = m_faces[i];
			FILE* file = pak.FOpen(paths[i], "rb", ICryPak::FOPEN_HINT_QUIET);
			if (!file)
			{
				CryWarning(VALIDATOR_MODULE_SYSTEM, VALIDATOR_WARNING, "[CryGameUI] Could not open %s", paths[i]);
				continue;
			}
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
				CryWarning(VALIDATOR_MODULE_SYSTEM, VALIDATOR_WARNING, "[CryGameUI] Could not initialize %s", paths[i]);
				continue;
			}
			if (!m_baselineFace)
				m_baselineFace = font.face;
		}
		if (!m_baselineFace)
			return false;
		m_ready = true;
		GetGlyph('?');
		return true;
	}

	const SGlyph& GetGlyph(uint32 codepoint)
	{
		const auto found = m_glyphs.find(codepoint);
		if (found != m_glyphs.end())
			return found->second;

		for (const SFace& font : m_faces)
		{
			if (!font.face)
				continue;
			const FT_UInt index = FT_Get_Char_Index(font.face, codepoint);
			SGlyph glyph;
			if (index && !FT_Load_Glyph(font.face, index, FT_LOAD_RENDER) && AddBitmap(font.face->glyph, glyph))
				return m_glyphs.emplace(codepoint, glyph).first->second;
		}
		SGlyph glyph;
		if (codepoint != '?')
			glyph = GetGlyph('?');
		else
			glyph.advance = GlyphPixelSize * 0.5f;
		return m_glyphs.emplace(codepoint, glyph).first->second;
	}

	float CenteredBaseline() const
	{
		const auto& metrics = m_baselineFace->size->metrics;
		return static_cast<float>(metrics.ascender + metrics.descender) / 128.0f;
	}

	uint32 UpdateTexture(IRenderer& renderer, uint32 deviceGeneration, uint32 index)
	{
		if (m_renderer != &renderer || m_deviceGeneration != deviceGeneration)
		{
			ReleaseTextures();
			m_renderer = &renderer;
			m_deviceGeneration = deviceGeneration;
		}
		SPage& page = m_pages[index];
		if (!page.texture)
		{
			// A native texture ID is shared by every graphics pipeline, including each preview viewport.
			page.texture = renderer.UploadToVideoMemory(page.pixels.data(), AtlasSize, AtlasSize, eTF_A8, eTF_A8,
				1, false, FILTER_BILINEAR, 0, nullptr, FT_DONT_STREAM | FT_NOMIPS | FT_STATE_CLAMP);
		}
		else if (page.dirty)
		{
			renderer.UpdateTextureInVideoMemory(page.texture, page.pixels.data(), 0, 0, AtlasSize, AtlasSize, eTF_A8);
		}
		page.dirty = false;
		return page.texture;
	}

private:
	bool AddBitmap(const FT_GlyphSlot slot, SGlyph& glyph)
	{
		const FT_Bitmap& bitmap = slot->bitmap;
		glyph.advance = static_cast<float>(slot->advance.x) / 64.0f;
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
		if (m_renderer && gEnv && gEnv->pRenderer == m_renderer
		    && std::any_of(m_pages.begin(), m_pages.end(), [](const SPage& page) { return page.texture != 0; }))
		{
			m_renderer->FlushRTCommands(true, true, true);
			for (const SPage& page : m_pages)
				m_renderer->RemoveTexture(page.texture);
		}
		for (SPage& page : m_pages)
			page.texture = 0;
	}

	string                            m_primary;
	SFace                             m_faces[CRY_ARRAY_COUNT(FontPaths) + 1];
	std::vector<SPage>                m_pages;
	std::unordered_map<uint32, SGlyph> m_glyphs;
	FT_Library                        m_library = nullptr;
	FT_Face                           m_baselineFace = nullptr;
	IRenderer*                        m_renderer = nullptr;
	uint32                            m_deviceGeneration = 0;
	bool                              m_loadAttempted = false;
	bool                              m_ready = false;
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
	return Vec2(position.x * m_pixelsPerClientUnit.x, position.y * m_pixelsPerClientUnit.y);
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
                             const Vec2& uvMax, EUIShaderVariant shader, const SUIScissorRect& clip, TUITextureHandle texture)
{
	if (!color || size.x <= 0 || size.y <= 0 || clip.width <= 0 || clip.height <= 0)
		return;

	const Vec2 start = ToOutputPixels(position);
	const Vec2 end = ToOutputPixels(position + size);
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
	if (m_commands.empty() || m_commands.back().shader != shader || m_commands.back().texture != texture
	    || !SameClip(m_commands.back().scissor, clip))
	{
		SUIDrawCommand command;
		command.firstIndex = static_cast<uint32>(m_indices.size());
		command.shader = shader;
		command.texture = texture;
		command.scissor = clip;
		m_commands.push_back(command);
	}

	const uint32 base = static_cast<uint32>(m_vertices.size());
	m_vertices.insert(m_vertices.end(), vertices, vertices + 4);
	m_indices.insert(m_indices.end(), { base, base + 1, base + 2, base, base + 2, base + 3 });
	m_commands.back().indexCount += 6;
}

void CCanvasRenderer::AddImage(IRenderer& renderer, const SElement& element, const Vec2& position, const Vec2& size,
                               float scale, uint32 color, const SUIScissorRect& clip)
{
	auto found = m_images.find(element.source);
	if (found == m_images.end())
	{
		ITexture* texture = renderer.EF_LoadTexture(element.source.c_str(), FT_DONT_STREAM | FT_NOMIPS);
		found = m_images.emplace(element.source, texture).first;
		if (texture)
			texture->Release();
	}
	const ITexture* texture = found->second;
	if (!texture || texture->GetWidth() <= 0 || texture->GetHeight() <= 0)
		return;
	const Vec2 extent(static_cast<float>(texture->GetWidth()), static_cast<float>(texture->GetHeight()));
	const TUITextureHandle handle = texture->GetTextureID();
	const Vec4& slice = element.slice;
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

void CCanvasRenderer::AddText(const SCanvas& canvas, const Vec2& position, const Vec2& size, const string& text,
                             float fontSize, uint32 color, bool centered, const SUIScissorRect* clipOverride)
{
	const float factor = fontSize * canvas.scale / GlyphPixelSize;
	const float baseline = position.y + size.y * 0.5f + m_font->CenteredBaseline() * factor;
	// The engine's checked UTF-8 decoder expects unsigned code units.
	const auto* begin = reinterpret_cast<const uint8*>(text.c_str());
	const auto* end = begin + text.size();
	float x = position.x;
	if (centered)
	{
		float width = 0.0f;
		for (Unicode::CIterator<const uint8*> it(begin, end); it != end; ++it)
			width += m_font->GetGlyph(*it).advance * factor;
		x += std::max(0.0f, (size.x - width) * 0.5f);
	}

	const SUIScissorRect clip = clipOverride ? *clipOverride : Clip(position, size);
	for (Unicode::CIterator<const uint8*> it(begin, end); it != end; ++it)
	{
		const SGlyph& glyph = m_font->GetGlyph(*it);
		if (glyph.size.x > 0.0f)
		{
			AddQuad(Vec2(x + glyph.bearing.x * factor, baseline - glyph.bearing.y * factor), glyph.size * factor,
				color, glyph.position / static_cast<float>(AtlasSize),
				(glyph.position + glyph.size) / static_cast<float>(AtlasSize), EUIShaderVariant::Alpha, clip, glyph.page);
		}
		x += glyph.advance * factor;
	}
}

void CCanvasRenderer::AddTextField(const SCanvas& canvas, const SElement& element, SElementState& state,
                                   const Vec2& position, const Vec2& size, const SUIScissorRect& clip,
                                   uint32 textColor, bool focused, float now)
{
	std::vector<size_t> boundaries;
	if (!GetGraphemeBoundaries({ state.text.c_str(), state.text.size() }, boundaries))
		return;
	const float glyphScale = element.fontSize / GlyphPixelSize;
	const auto* begin = reinterpret_cast<const uint8*>(state.text.c_str());
	const auto* end = begin + state.text.size();
	state.caretPositions.clear();
	float width = 0.0f;
	for (size_t i = 0; i < boundaries.size(); ++i)
	{
		state.caretPositions.emplace_back(boundaries[i], width);
		if (i + 1 < boundaries.size())
			for (Unicode::CIterator<const uint8*> rune(begin + boundaries[i], end); rune.GetPosition() < begin + boundaries[i + 1]; ++rune)
				width += m_font->GetGlyph(*rune).advance * glyphScale;
	}
	const auto coordinate = [&state](size_t offset)
	{
		const auto found = std::lower_bound(state.caretPositions.begin(), state.caretPositions.end(), offset,
			[](const auto& caret, size_t index) { return caret.first < index; });
		return found == state.caretPositions.end() ? state.caretPositions.back().second : found->second;
	};
	const float caretX = coordinate(state.caret);
	const float selectionX = coordinate(state.selection);
	const float scale = canvas.scale * state.transformScale;
	const float padding = std::min(8.0f, size.x * 0.25f / scale);
	const float available = std::max(1.0f, size.x / scale - 2.0f * padding);
	const size_t start = std::min(state.caret, state.selection);
	const size_t finish = std::max(state.caret, state.selection);
	const bool composing = focused && !state.composition.empty();
	const float textStart = composing ? coordinate(start) : caretX;
	float compositionWidth = 0.0f;
	if (composing)
	{
		const auto* compStart = reinterpret_cast<const uint8*>(state.composition.c_str());
		const auto* compEnd = compStart + state.composition.size();
		for (Unicode::CIterator<const uint8*> rune(compStart, compEnd); rune != compEnd; ++rune)
			compositionWidth += m_font->GetGlyph(*rune).advance * glyphScale;
	}
	if (focused)
	{
		const float minimum = std::max(0.0f, textStart + compositionWidth - available + 2.0f);
		state.textOffset = clamp_tpl(state.textOffset, minimum, std::max(minimum, textStart));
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

	string display = state.text;
	if (composing)
		display.replace(start, finish - start, state.composition.c_str());
	AddText(canvas, Vec2(x, position.y), size, display, element.fontSize * state.transformScale, textColor, false, &clip);
	if (composing)
		AddQuad(Vec2(x + textStart * scale, caretY + caretHeight),
			Vec2(compositionWidth * scale, std::max(1.0f, scale)), textColor, zero, one, EUIShaderVariant::Rgba, clip);
	if (focused && (composing || std::fmod(now, 1.0f) < 0.6f))
		AddQuad(Vec2(x + (textStart + compositionWidth) * scale, caretY),
			Vec2(std::max(1.0f, scale), caretHeight), textColor, zero, one, EUIShaderVariant::Rgba, clip);
}

void CCanvasRenderer::AddListRow(const SCanvas& canvas, const SElement& list, SElementState& state, size_t index,
                                 const Vec2& position, const Vec2& size, const SUIScissorRect& clip,
                                 IRenderer& renderer, float opacity)
{
	const auto& item = state.items[index];
	const Vec2 zero(ZERO);
	const Vec2 one(1.0f, 1.0f);
	if (state.selectedRow == item.first)
		AddQuad(position, size, FadeColor(list.checkedColor, opacity), zero, one, EUIShaderVariant::Rgba, clip);
	if (!state.row)
	{
		const Vec2 padding(8.0f * canvas.scale * state.transformScale, 0);
		AddText(canvas, position + padding, size, item.second, list.fontSize * state.transformScale, FadeColor(list.textColor, opacity), false, &clip);
		return;
	}
	SCanvas& row = *state.row;
	row.SetClientSize(size / canvas.scale);
	row.UpdateLayout();
	const float scale = row.scale * canvas.scale;
	const Vec2 origin = position + row.origin * canvas.scale;
	for (size_t i = 0; i < row.states.size(); ++i)
	{
		const SElementState& visual = row.states[i];
		if (!visual.visible)
			continue;
		const SElement& node = row.definition.elements[i];
		const Vec2 itemPosition = origin + visual.bounds.position * scale;
		const Vec2 itemSize = visual.bounds.size * scale;
		const SRect visible = visual.bounds.Intersect(visual.clip);
		SUIScissorRect rowClip = Clip(origin + visible.position * scale, visible.size * scale);
		const int right = std::min(rowClip.x + rowClip.width, clip.x + clip.width);
		const int bottom = std::min(rowClip.y + rowClip.height, clip.y + clip.height);
		rowClip.x = std::max(rowClip.x, clip.x);
		rowClip.y = std::max(rowClip.y, clip.y);
		rowClip.width = right - rowClip.x;
		rowClip.height = bottom - rowClip.y;
		if (node.type == EElementType::Panel)
			AddQuad(itemPosition, itemSize, FadeColor(node.color, opacity), zero, one, EUIShaderVariant::Rgba, rowClip);
		else if (node.type == EElementType::Image)
			AddImage(renderer, node, itemPosition, itemSize, scale, FadeColor(node.color, opacity), rowClip);
		else
		{
			const bool value = node.binding == "row.text" || (row.definition.version == 1 && node.id == "text");
			AddText(canvas, itemPosition, itemSize, value ? item.second : node.text,
				node.fontSize * row.scale, FadeColor(node.textColor, opacity), false, &rowClip);
		}
	}
}

bool CCanvasRenderer::Render(SCanvas& canvas, const Vec2& clientSize, IRenderer& renderer, IUIRenderer& ui,
                             const SUIDisplayContext& output, TUIRenderTargetHandle target)
{
	if (!clientSize.IsValid() || clientSize.x <= 0 || clientSize.y <= 0 || !output.width || !output.height)
		return false;
	const CTimeValue start = gEnv->pTimer ? gEnv->pTimer->GetAsyncTime() : CTimeValue();
	const uint32 lastLayoutPasses = canvas.layoutPasses;
	canvas.SetClientSize(clientSize);
	if (canvas.scale <= 0.0f)
		return false;
	canvas.stats = {};
	canvas.UpdateLayout();
	canvas.stats.layoutPasses = canvas.layoutPasses - lastLayoutPasses;
	if (canvas.stats.layoutPasses && gEnv->pTimer)
		canvas.stats.layoutMilliseconds = (gEnv->pTimer->GetAsyncTime() - start).GetMilliSeconds();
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
	const bool drawText = m_font->Initialize();
	m_vertices.clear();
	m_indices.clear();
	m_commands.clear();
	const float now = static_cast<float>(start.GetValue() % CTimeValue::TIMEVALUE_PRECISION) / CTimeValue::TIMEVALUE_PRECISION;
	const float elapsed = canvas.lastDrawTime.IsValid() ? std::max(0.0f, (start - canvas.lastDrawTime).GetSeconds()) : 0.0f;
	canvas.lastDrawTime = start;
	canvas.UpdateVisuals(elapsed);
	const ILocalizationManager* language = canvas.locale.empty() ? gEnv->pSystem->GetLocalizationManager() : nullptr;
	const string locale = language ? string(language->GetLanguageISOCode()) : canvas.locale;

	const Vec2 zero(ZERO);
	const Vec2 one(1.0f, 1.0f);
	const SUIScissorRect clip{ 0, 0, static_cast<int32>(output.width), static_cast<int32>(output.height) };
	if (canvas.definition.backdrop)
		AddQuad(zero, clientSize, canvas.definition.backdrop, zero, one, EUIShaderVariant::Rgba, clip);

	int dropdown = -1;
	for (size_t i = 0; i < canvas.definition.elements.size(); ++i)
	{
		const SElement& element = canvas.definition.elements[i];
		SElementState& state = canvas.states[i];
		if (!canvas.IsVisible(static_cast<int>(i)) || state.opacity <= 0.0f)
			continue;
		const float opacity = state.opacity;
		const SRect visible = state.visualBounds.Intersect(state.visualClip);
		if (visible.size.x <= 0 || visible.size.y <= 0)
			continue;
		++canvas.stats.visibleElements;
		const Vec2 position = canvas.origin + state.visualBounds.position * canvas.scale;
		const Vec2 size = state.visualBounds.size * canvas.scale;
		const float fontSize = element.fontSize * state.transformScale;
		const SUIScissorRect elementClip = Clip(canvas.origin + visible.position * canvas.scale, visible.size * canvas.scale);
		const bool isButton = element.type == EElementType::ToggleButton || element.type == EElementType::Button;
		const bool focused = canvas.focus == static_cast<int>(i);
		uint32 color = state.checked ? element.checkedColor : element.color;
		if (element.disabled)
			color = element.disabledColor ? element.disabledColor : FadeColor(color, 0.5f);
		else if (canvas.pressed == static_cast<int>(i))
			color = element.pressedColor;
		else if (canvas.hover == static_cast<int>(i) && !state.checked)
			color = element.hoverColor;
		else if (focused && element.focusedColor)
			color = element.focusedColor;
		if (state.hasAnimationColor)
			color = state.animationColor;
		if (element.type == EElementType::Image)
		{
			AddImage(renderer, element, position, size, canvas.scale * state.transformScale, FadeColor(color, opacity), elementClip);
			continue;
		}
		if (element.type != EElementType::Label)
			AddQuad(position, size, FadeColor(color, opacity), zero, one, EUIShaderVariant::Rgba, elementClip);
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
					const float maximum = targetElement.type == EElementType::List ?
						std::max(0.0f, scrolled.items.size() * targetElement.rowHeight - height) : scrolled.scrollLimit;
					value = maximum > 0 ? scrolled.scroll / maximum : 0;
					thumb.y *= height > 0 ? clamp_tpl(height / (height + maximum), 0.1f, 1.0f) : 1.0f;
				}
			}
			else
				thumb.x = std::min(size.x, 14.0f * canvas.scale);
			AddQuad(position + (size - thumb) * value, thumb, FadeColor(element.checkedColor, opacity),
				zero, one, EUIShaderVariant::Rgba, elementClip);
		}
		if (focused)
		{
			AddQuad(position, Vec2(size.x, std::min(size.y, 2.0f * canvas.scale)), FadeColor(element.textColor, opacity),
				zero, one, EUIShaderVariant::Rgba, elementClip);
		}
		if (canvas.IsDropdownOpen(static_cast<int>(i)))
			dropdown = static_cast<int>(i);
		if (!drawText || element.type == EElementType::Panel || element.type == EElementType::ProgressBar
		    || element.type == EElementType::Scrollbar || element.type == EElementType::Slider)
			continue;

		const uint32 textColor = FadeColor(element.textColor, opacity);
		if (element.type == EElementType::List)
		{
			const float rowHeight = element.rowHeight * canvas.scale * state.transformScale;
			const float maxScroll = std::max(0.0f, state.items.size() * element.rowHeight - state.bounds.size.y);
			state.scroll = std::min(state.scroll, maxScroll);
			const float startY = position.y - state.scroll * canvas.scale * state.transformScale;
			const float visibleY = canvas.origin.y + visible.position.y * canvas.scale;
			const size_t firstVisible = static_cast<size_t>(std::max(0.0f, (visibleY - startY) / rowHeight));
			const size_t first = firstVisible > 0 ? firstVisible - 1 : 0;
			const float endY = visibleY + visible.size.y * canvas.scale;
			for (size_t row = first; row < state.items.size() && startY + row * rowHeight < endY + rowHeight; ++row)
			{
				const float rowY = startY + row * rowHeight;
				if (rowY < endY && rowY + rowHeight > visibleY)
					++canvas.stats.visibleListRows;
				AddListRow(canvas, element, state, row, Vec2(position.x, rowY), Vec2(size.x, rowHeight), elementClip, renderer, opacity);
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
				AddText(canvas, tabPos, tabSize, element.choices[tab].second, fontSize, textColor, true, &elementClip);
			}
		}
		else if (element.type == EElementType::Dropdown)
		{
			const float gutter = std::min(size.x * 0.22f, fontSize * canvas.scale * 1.6f);
			AddText(canvas, position + Vec2(gutter, 0), Vec2(size.x - 2 * gutter, size.y),
				element.choices[state.selected].second, fontSize, textColor, true, &elementClip);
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
		else if (element.type == EElementType::TextField)
			AddTextField(canvas, element, state, position, size, elementClip, textColor, focused, now);
		else
		{
			AddText(canvas, position, size, state.checked && !element.checkedText.empty() ? element.checkedText : LocalizedText(locale, element, state),
				fontSize, textColor, isButton, &elementClip);
		}
	}

	if (dropdown >= 0)
	{
		const SElement& element = canvas.definition.elements[dropdown];
		for (int i = 0; i < static_cast<int>(element.choices.size()); ++i)
		{
			const SRect choice = canvas.ChoiceBounds(dropdown, i);
			const Vec2 position = canvas.origin + choice.position * canvas.scale;
			const Vec2 size = choice.size * canvas.scale;
			const uint32 color = i == canvas.states[dropdown].selected ? element.checkedColor : element.color;
			AddQuad(position, size, color, zero, one, EUIShaderVariant::Rgba, clip);
			if (drawText)
				AddText(canvas, position, size, element.choices[i].second,
					element.fontSize * canvas.states[dropdown].transformScale, element.textColor, true);
		}
	}

	if (canvas.layoutOverlay)
	{
		for (int i = 0; i < static_cast<int>(canvas.states.size()); ++i)
		{
			if (!canvas.IsVisible(i))
				continue;
			const SRect clipped = canvas.states[i].visualBounds.Intersect(canvas.states[i].visualClip);
			const Vec2 position = canvas.origin + clipped.position * canvas.scale;
			const Vec2 size = clipped.size * canvas.scale;
			const uint32 color = i == canvas.inspected ? 0xffffbc61u :
				i == canvas.focus ? 0xff80ecb7u : i == canvas.hover ? 0xff6dcdf4u : 0x80404070u;
			const float edge = i == canvas.inspected ? 2.0f : 1.0f;
			if (size.x < edge || size.y < edge)
				continue;
			AddQuad(position, Vec2(size.x, edge), color, zero, one, EUIShaderVariant::Rgba, clip);
			AddQuad(position + Vec2(0, size.y - edge), Vec2(size.x, edge), color, zero, one, EUIShaderVariant::Rgba, clip);
			AddQuad(position, Vec2(edge, size.y), color, zero, one, EUIShaderVariant::Rgba, clip);
			AddQuad(position + Vec2(size.x - edge, 0), Vec2(edge, size.y), color, zero, one, EUIShaderVariant::Rgba, clip);
		}
	}

	SUIFrameDesc desc;
	desc.frameId = ++m_frameId;
	desc.deviceGeneration = ui.GetDeviceGeneration();
	desc.displayContext = output.id;
	desc.viewportWidth = output.width;
	desc.viewportHeight = output.height;
	desc.logicalWidth = canvas.definition.size.x;
	desc.logicalHeight = canvas.definition.size.y;
	desc.dpiScale = canvas.scale * m_pixelsPerClientUnit.x;
	desc.renderTarget = target;

	if (drawText)
	{
		for (SUIDrawCommand& command : m_commands)
		{
			if (command.shader == EUIShaderVariant::Alpha)
			{
				command.texture = m_font->UpdateTexture(renderer, desc.deviceGeneration, static_cast<uint32>(command.texture));
				if (!command.texture)
					return false;
			}
		}
	}

	SUIFrameCounts counts;
	counts.vertexCount = static_cast<uint32>(m_vertices.size());
	counts.indexCount = static_cast<uint32>(m_indices.size());
	counts.commandCount = static_cast<uint32>(m_commands.size());
	canvas.stats.drawCalls = counts.commandCount;
	canvas.stats.quads = counts.vertexCount / 4;
	if (counts.commandCount == 0 && !target)
		return true;
	counts.constantsSize = sizeof(SUICommandConstants);
	TUIFrameHandle frame = 0;
	SUIFrameWriteView view;
	if (!ui.AcquireFrame(desc, counts, frame, view))
		return false;

	const SUICommandConstants constants;
	std::memcpy(view.pConstants, &constants, sizeof(constants));
	if (counts.commandCount)
	{
		std::memcpy(view.pVertices, m_vertices.data(), m_vertices.size() * sizeof(SUIVertex));
		std::memcpy(view.pIndices, m_indices.data(), m_indices.size() * sizeof(uint32));
		std::memcpy(view.pCommands, m_commands.data(), m_commands.size() * sizeof(SUIDrawCommand));
	}
	ui.SubmitFrame(frame);
	if (gEnv->pTimer)
	{
		canvas.stats.submitMilliseconds = (gEnv->pTimer->GetAsyncTime() - start).GetMilliSeconds();
		canvas.cpuTimings[canvas.cpuFrames++ % canvas.cpuTimings.size()] = canvas.stats.submitMilliseconds;
	}
	return true;
}
}
