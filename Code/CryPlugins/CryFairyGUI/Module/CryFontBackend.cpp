#include "StdAfx.h"
#include "CryFontBackend.h"

#include <CryRenderer/IUIRenderer.h>

#include <ft2build.h>
#include <freetype.h>
#include <hb-ft.h>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <initializer_list>
#include <limits>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace Cry::FairyGUI
{
namespace
{
constexpr uint32 AtlasSize = 1024;
constexpr uint32 AtlasPadding = 1;

uint32 PixelSize(float size)
{
	return static_cast<uint32>(std::max(1.0f, std::min(256.0f, std::round(size))));
}

bool LooksLikePath(const char* family)
{
	if (family == nullptr) return false;
	const std::string value(family);
	return value.find('/') != std::string::npos || value.find('\\') != std::string::npos
		|| value.size() > 4 && (value.substr(value.size() - 4) == ".ttf"
			|| value.substr(value.size() - 4) == ".otf");
}

void AppendFamilyCandidates(const std::string& family, std::vector<std::string>& candidates)
{
	size_t start = 0;
	while (start <= family.size())
	{
		const size_t end = family.find_first_of(",;", start);
		std::string name = family.substr(start,
			end == std::string::npos ? std::string::npos : end - start);
		const size_t first = name.find_first_not_of(" \t");
		const size_t last = name.find_last_not_of(" \t");
		name = first == std::string::npos ? std::string() : name.substr(first, last - first + 1);
		if (!name.empty() && name != "default")
		{
			if (LooksLikePath(name.c_str())) candidates.push_back(name);
			else
			{
				candidates.push_back(std::string("fonts/") + name + ".ttf");
				candidates.push_back(std::string("fonts/") + name + ".otf");
				candidates.push_back(std::string("%ENGINE%/Fonts/") + name + ".ttf");
				candidates.push_back(std::string("%ENGINE%/Fonts/") + name + ".otf");
				candidates.push_back(std::string("Engine/Fonts/") + name + ".ttf");
				candidates.push_back(std::string("Engine/Fonts/") + name + ".otf");
			}
		}
		if (end == std::string::npos) break;
		start = end + 1;
	}
}
}

struct CCryFontBackend::SImpl
{
	struct SFace
	{
		std::vector<uint8_t> bytes;
		FT_Face face = nullptr;
	};
	struct SAtlasPage
	{
		FTextureHandle texture = 0;
		uint32 x = AtlasPadding;
		uint32 y = AtlasPadding;
		uint32 rowHeight = 0;
	};

	IFileSystem* pFileSystem = nullptr;
	IUIRenderer* pRenderer = nullptr;
	FT_Library library = nullptr;
	mutable std::unordered_map<std::string, std::unique_ptr<SFace>> faces;
	mutable std::unordered_set<std::string> missingFaces;
	std::unordered_map<std::string, FGlyph> glyphs;
	std::vector<SAtlasPage> pages;

	SFace* LoadFace(const std::string& path) const
	{
		const auto cached = faces.find(path);
		if (cached != faces.end()) return cached->second.get();
		if (missingFaces.find(path) != missingFaces.end()) return nullptr;
		if (pFileSystem == nullptr || library == nullptr) return nullptr;
		auto face = std::make_unique<SFace>();
		std::string error;
		if (!pFileSystem->ReadAllBytes(path.c_str(), face->bytes, error) || face->bytes.empty())
		{
			missingFaces.insert(path);
			return nullptr;
		}
		const FT_Error faceError = FT_New_Memory_Face(library, face->bytes.data(),
			static_cast<FT_Long>(face->bytes.size()), 0, &face->face);
		if (faceError != 0)
		{
			missingFaces.insert(path);
			CryWarning(VALIDATOR_MODULE_SYSTEM, VALIDATOR_ERROR,
				"[FairyGUI] FreeType rejected font face '%s' (error 0x%02x)",
				path.c_str(), static_cast<unsigned>(faceError));
			return nullptr;
		}
		FT_Select_Charmap(face->face, FT_ENCODING_UNICODE);
		SFace* pResult = face.get();
		faces.emplace(path, std::move(face));
		CryLogAlways("[FairyGUI] Loaded font face: %s", path.c_str());
		return pResult;
	}

	std::vector<std::pair<std::string, SFace*>> ResolveFaces(const char* family) const
	{
		std::vector<std::pair<std::string, SFace*>> result;
		std::unordered_set<std::string> visited;
		auto appendFace = [this, &result, &visited](const std::string& path)
		{
			SFace* const pFace = LoadFace(path);
			if (visited.insert(path).second && pFace != nullptr)
				result.push_back({ path, pFace });
			return pFace != nullptr;
		};

		std::vector<std::string> requestedCandidates;
		if (family != nullptr) AppendFamilyCandidates(family, requestedCandidates);
		for (const std::string& path : requestedCandidates) appendFace(path);

		auto appendFirstAvailable = [&appendFace](std::initializer_list<const char*> paths)
		{
			for (const char* path : paths)
				if (appendFace(path)) break;
		};
		// Resolve each fallback family through the first mounted path only. CryPak
		// commonly exposes Engine/Fonts through both "fonts/" and "%ENGINE%/Fonts/";
		// loading every alias would keep duplicate 17 MB CJK face buffers alive.
		appendFirstAvailable({ "fonts/NotoSansSC-Regular.ttf",
			"%ENGINE%/Fonts/NotoSansSC-Regular.ttf",
			"Engine/Fonts/NotoSansSC-Regular.ttf",
			"fonts/NotoSansSC-Regular.otf",
			"%ENGINE%/Fonts/NotoSansSC-Regular.otf",
			"fonts/NotoSansCJKsc-Regular.otf",
			"%ENGINE%/Fonts/NotoSansCJKsc-Regular.otf" });
		appendFirstAvailable({ "%ENGINE%/Fonts/VeraMono.ttf", "Engine/Fonts/VeraMono.ttf" });
		return result;
	}

	std::pair<std::string, SFace*> ResolveFace(const char* family) const
	{
		const auto faces = ResolveFaces(family);
		return faces.empty() ? std::pair<std::string, SFace*>{} : faces.front();
	}

	std::pair<std::string, SFace*> ResolveFaceHandle(FFontFaceHandle handle) const
	{
		if (handle == 0) return {};
		const SFace* pRequested = reinterpret_cast<const SFace*>(
			static_cast<uintptr_t>(handle));
		for (const auto& entry : faces)
			if (entry.second.get() == pRequested) return { entry.first, entry.second.get() };
		return {};
	}

	SAtlasPage* Allocate(uint32 width, uint32 height, uint32& outX, uint32& outY)
	{
		if (width + AtlasPadding * 2 > AtlasSize || height + AtlasPadding * 2 > AtlasSize)
			return nullptr;
		for (SAtlasPage& page : pages)
		{
			if (page.x + width + AtlasPadding > AtlasSize)
			{
				page.x = AtlasPadding;
				page.y += page.rowHeight + AtlasPadding;
				page.rowHeight = 0;
			}
			if (page.y + height + AtlasPadding > AtlasSize) continue;
			outX = page.x;
			outY = page.y;
			page.x += width + AtlasPadding;
			page.rowHeight = std::max(page.rowHeight, height);
			return &page;
		}
		if (pRenderer == nullptr) return nullptr;
		std::vector<uint8> empty(static_cast<size_t>(AtlasSize) * AtlasSize, 0);
		SUITextureDesc desc;
		desc.width = AtlasSize;
		desc.height = AtlasSize;
		desc.format = EUITextureFormat::R8;
		desc.srgb = false;
		desc.premultipliedAlpha = true;
		SUITextureUpload upload;
		upload.pData = empty.data();
		upload.dataSize = static_cast<uint32>(empty.size());
		upload.rowPitch = AtlasSize;
		upload.width = AtlasSize;
		upload.height = AtlasSize;
		const FTextureHandle texture = pRenderer->CreateTexture(desc, upload);
		if (texture == 0) return nullptr;
		pages.push_back({ texture, AtlasPadding + width + AtlasPadding,
			AtlasPadding, height });
		outX = AtlasPadding;
		outY = AtlasPadding;
		return &pages.back();
	}

	bool RenderGlyph(const std::string& facePath, SFace& resolvedFace, uint32 size,
		uint32 glyphIndex, bool bold, bool italic, FGlyph& outGlyph)
	{
		outGlyph = {};
		if (glyphIndex == 0 || pRenderer == nullptr) return false;
		const std::string key = facePath + "\n" + std::to_string(size) + ":g"
			+ std::to_string(glyphIndex) + (bold ? ":b" : ":n")
			+ (italic ? ":i" : ":r");
		const auto cached = glyphs.find(key);
		if (cached != glyphs.end())
		{
			outGlyph = cached->second;
			return true;
		}
		FT_Face face = resolvedFace.face;
		if (FT_Set_Pixel_Sizes(face, 0, size) != 0
			|| FT_Load_Glyph(face, static_cast<FT_UInt>(glyphIndex), FT_LOAD_DEFAULT) != 0)
			return false;
		if (FT_Render_Glyph(face->glyph, FT_RENDER_MODE_NORMAL) != 0) return false;
		const FT_GlyphSlot slot = face->glyph;
		const bool hasBitmap = slot->bitmap.width != 0 && slot->bitmap.rows != 0;
		const uint32 embolden = bold && hasBitmap ? std::max<uint32>(1u, size / 24u) : 0u;
		const uint32 bitmapWidth = slot->bitmap.width + embolden;
		const uint32 bitmapHeight = slot->bitmap.rows + embolden;
		FGlyph glyph;
		glyph.size = { static_cast<float>(bitmapWidth), static_cast<float>(bitmapHeight) };
		glyph.bearing = { static_cast<float>(slot->bitmap_left), static_cast<float>(slot->bitmap_top) };
		glyph.advance = static_cast<float>(slot->advance.x) / 64.0f;
		if (hasBitmap)
		{
			std::vector<uint8> sourcePixels(static_cast<size_t>(slot->bitmap.width) * slot->bitmap.rows);
			for (uint32 row = 0; row < slot->bitmap.rows; ++row)
			{
				const int pitch = slot->bitmap.pitch;
				const uint8* pSource = slot->bitmap.buffer
					+ static_cast<size_t>(pitch >= 0 ? row : slot->bitmap.rows - 1 - row)
					* static_cast<size_t>(std::abs(pitch));
				if (slot->bitmap.pixel_mode == FT_PIXEL_MODE_GRAY)
					std::memcpy(sourcePixels.data() + static_cast<size_t>(row) * slot->bitmap.width,
						pSource, slot->bitmap.width);
				else if (slot->bitmap.pixel_mode == FT_PIXEL_MODE_MONO)
				{
					for (uint32 column = 0; column < slot->bitmap.width; ++column)
						sourcePixels[static_cast<size_t>(row) * slot->bitmap.width + column]
							= (pSource[column / 8] & (0x80 >> (column % 8))) != 0 ? 255 : 0;
				}
				else return false;
			}
			std::vector<uint8> pixels(static_cast<size_t>(bitmapWidth) * bitmapHeight, 0);
			for (uint32 row = 0; row < slot->bitmap.rows; ++row)
			{
				for (uint32 column = 0; column < slot->bitmap.width; ++column)
				{
					const uint8 coverage = sourcePixels[static_cast<size_t>(row)
						* slot->bitmap.width + column];
					for (uint32 y = 0; y <= embolden; ++y)
						for (uint32 x = 0; x <= embolden; ++x)
						{
							uint8& destination = pixels[static_cast<size_t>(row + y)
								* bitmapWidth + column + x];
							destination = std::max(destination, coverage);
						}
				}
			}
			uint32 x = 0;
			uint32 y = 0;
			SAtlasPage* pPage = Allocate(bitmapWidth, bitmapHeight, x, y);
			if (pPage == nullptr) return false;
			SUITextureUpload upload;
			upload.pData = pixels.data();
			upload.dataSize = static_cast<uint32>(pixels.size());
			upload.rowPitch = bitmapWidth;
			upload.x = x;
			upload.y = y;
			upload.width = bitmapWidth;
			upload.height = bitmapHeight;
			pRenderer->UpdateTextureRegion(pPage->texture, upload);
			glyph.texture = pPage->texture;
			glyph.uv = { static_cast<float>(x) / AtlasSize, static_cast<float>(y) / AtlasSize,
				static_cast<float>(bitmapWidth) / AtlasSize,
				static_cast<float>(bitmapHeight) / AtlasSize };
		}
		(void)italic;
		glyphs.emplace(key, glyph);
		outGlyph = glyph;
		return true;
	}

	void Clear()
	{
		if (pRenderer != nullptr)
		{
			for (const SAtlasPage& page : pages) pRenderer->DestroyTexture(page.texture);
		}
		pages.clear();
		glyphs.clear();
		for (auto& entry : faces)
		{
			if (entry.second->face != nullptr) FT_Done_Face(entry.second->face);
		}
		faces.clear();
		missingFaces.clear();
		if (library != nullptr) FT_Done_FreeType(library);
		library = nullptr;
		pRenderer = nullptr;
		pFileSystem = nullptr;
	}
};

CCryFontBackend::CCryFontBackend() = default;
CCryFontBackend::~CCryFontBackend() { Shutdown(); }

bool CCryFontBackend::Initialize(IFileSystem& fileSystem, IUIRenderer* pRenderer)
{
	Shutdown();
	auto impl = std::make_unique<SImpl>();
	impl->pFileSystem = &fileSystem;
	impl->pRenderer = pRenderer;
	if (pRenderer == nullptr || FT_Init_FreeType(&impl->library) != 0) return false;
	m_pImpl = std::move(impl);
	return true;
}

void CCryFontBackend::Shutdown()
{
	if (m_pImpl != nullptr) m_pImpl->Clear();
	m_pImpl.reset();
}

bool CCryFontBackend::HasGlyph(const char* family, uint32_t codepoint) const
{
	if (m_pImpl == nullptr) return false;
	for (const auto& resolved : m_pImpl->ResolveFaces(family))
		if (FT_Get_Char_Index(resolved.second->face, codepoint) != 0) return true;
	return false;
}

float CCryFontBackend::GetAscent(const char* family, float pixelSize)
{
	if (m_pImpl == nullptr) return pixelSize;
	const auto resolved = m_pImpl->ResolveFace(family);
	if (resolved.second == nullptr) return pixelSize;
	if (FT_Set_Pixel_Sizes(resolved.second->face, 0, PixelSize(pixelSize)) != 0) return pixelSize;
	const float lineHeight = std::max(pixelSize,
		static_cast<float>(resolved.second->face->size->metrics.height) / 64.0f);
	const float ascent = static_cast<float>(resolved.second->face->size->metrics.ascender) / 64.0f;
	return std::max(0.0f, std::min(lineHeight, ascent));
}

float CCryFontBackend::GetLineHeight(const char* family, float pixelSize)
{
	if (m_pImpl == nullptr) return pixelSize;
	const auto resolved = m_pImpl->ResolveFace(family);
	if (resolved.second == nullptr) return pixelSize;
	if (FT_Set_Pixel_Sizes(resolved.second->face, 0, PixelSize(pixelSize)) != 0) return pixelSize;
	return std::max(pixelSize,
		static_cast<float>(resolved.second->face->size->metrics.height) / 64.0f);
}

bool CCryFontBackend::GetGlyph(const char* family, float pixelSize, uint32_t codepoint,
	FGlyph& outGlyph)
{
	outGlyph = {};
	if (m_pImpl == nullptr) return false;
	const auto faces = m_pImpl->ResolveFaces(family);
	if (faces.empty()) return false;
	auto resolved = faces.front();
	for (const auto& candidate : faces)
	{
		if (FT_Get_Char_Index(candidate.second->face, codepoint) != 0)
		{
			resolved = candidate;
			break;
		}
	}
	FT_UInt glyphIndex = FT_Get_Char_Index(resolved.second->face, codepoint);
	if (glyphIndex == 0 && codepoint != '?')
		glyphIndex = FT_Get_Char_Index(resolved.second->face, '?');
	return m_pImpl->RenderGlyph(resolved.first, *resolved.second, PixelSize(pixelSize),
		static_cast<uint32>(glyphIndex), false, false, outGlyph);
}

bool CCryFontBackend::GetStyledGlyph(const char* family, float pixelSize,
	uint32_t codepoint, bool bold, bool italic, FGlyph& outGlyph)
{
	outGlyph = {};
	if (m_pImpl == nullptr) return false;
	const auto faces = m_pImpl->ResolveFaces(family);
	if (faces.empty()) return false;
	auto resolved = faces.front();
	for (const auto& candidate : faces)
	{
		if (FT_Get_Char_Index(candidate.second->face, codepoint) != 0)
		{
			resolved = candidate;
			break;
		}
	}
	FT_UInt glyphIndex = FT_Get_Char_Index(resolved.second->face, codepoint);
	if (glyphIndex == 0 && codepoint != '?')
		glyphIndex = FT_Get_Char_Index(resolved.second->face, '?');
	return m_pImpl->RenderGlyph(resolved.first, *resolved.second, PixelSize(pixelSize),
		static_cast<uint32>(glyphIndex), bold, italic, outGlyph);
}

bool CCryFontBackend::ShapeText(const char* family, float pixelSize, std::string_view text,
	ETextDirection direction, std::vector<FShapedGlyph>& outGlyphs)
{
	outGlyphs.clear();
	if (m_pImpl == nullptr || text.empty()) return false;
	const auto faces = m_pImpl->ResolveFaces(family);
	if (faces.empty()) return false;
	const uint32 size = PixelSize(pixelSize);
	std::vector<FShapedGlyph> best;
	size_t bestMissing = std::numeric_limits<size_t>::max();
	for (const auto& resolved : faces)
	{
		FT_Face face = resolved.second->face;
		if (FT_Set_Pixel_Sizes(face, 0, size) != 0) continue;
		hb_font_t* pFont = hb_ft_font_create_referenced(face);
		hb_buffer_t* pBuffer = hb_buffer_create();
		if (pFont == nullptr || pBuffer == nullptr)
		{
			if (pBuffer != nullptr) hb_buffer_destroy(pBuffer);
			if (pFont != nullptr) hb_font_destroy(pFont);
			continue;
		}
		hb_ft_font_set_load_flags(pFont, FT_LOAD_DEFAULT);
		hb_buffer_set_cluster_level(pBuffer, HB_BUFFER_CLUSTER_LEVEL_MONOTONE_GRAPHEMES);
		if (direction == ETextDirection::LeftToRight)
			hb_buffer_set_direction(pBuffer, HB_DIRECTION_LTR);
		else if (direction == ETextDirection::RightToLeft)
			hb_buffer_set_direction(pBuffer, HB_DIRECTION_RTL);
		hb_buffer_add_utf8(pBuffer, text.data(), static_cast<int>(text.size()), 0,
			static_cast<int>(text.size()));
		hb_buffer_guess_segment_properties(pBuffer);
		hb_shape(pFont, pBuffer, nullptr, 0);
		unsigned int count = 0;
		const hb_glyph_info_t* pInfo = hb_buffer_get_glyph_infos(pBuffer, &count);
		const hb_glyph_position_t* pPositions = hb_buffer_get_glyph_positions(pBuffer, &count);
		std::vector<FShapedGlyph> shaped;
		shaped.reserve(count);
		size_t missing = 0;
		const FFontFaceHandle faceHandle = static_cast<FFontFaceHandle>(
			reinterpret_cast<uintptr_t>(resolved.second));
		for (unsigned int index = 0; index < count; ++index)
		{
			missing += pInfo[index].codepoint == 0 ? 1 : 0;
			shaped.push_back({ faceHandle, pInfo[index].codepoint, pInfo[index].cluster,
				static_cast<float>(pPositions[index].x_advance) / 64.0f,
				static_cast<float>(pPositions[index].y_advance) / 64.0f,
				static_cast<float>(pPositions[index].x_offset) / 64.0f,
				static_cast<float>(pPositions[index].y_offset) / 64.0f });
		}
		hb_buffer_destroy(pBuffer);
		hb_font_destroy(pFont);
		if (missing < bestMissing)
		{
			bestMissing = missing;
			best = std::move(shaped);
		}
		if (missing == 0) break;
	}
	if (best.empty() || bestMissing != 0) return false;
	outGlyphs = std::move(best);
	return true;
}

bool CCryFontBackend::GetGlyphByIndex(FFontFaceHandle face, const char* family,
	float pixelSize, uint32_t glyphIndex, FGlyph& outGlyph)
{
	outGlyph = {};
	if (m_pImpl == nullptr || glyphIndex == 0) return false;
	auto resolved = m_pImpl->ResolveFaceHandle(face);
	if (resolved.second == nullptr) resolved = m_pImpl->ResolveFace(family);
	if (resolved.second == nullptr) return false;
	return m_pImpl->RenderGlyph(resolved.first, *resolved.second, PixelSize(pixelSize),
		glyphIndex, false, false, outGlyph);
}

bool CCryFontBackend::GetStyledGlyphByIndex(FFontFaceHandle face, const char* family,
	float pixelSize, uint32_t glyphIndex, bool bold, bool italic, FGlyph& outGlyph)
{
	outGlyph = {};
	if (m_pImpl == nullptr || glyphIndex == 0) return false;
	auto resolved = m_pImpl->ResolveFaceHandle(face);
	if (resolved.second == nullptr) resolved = m_pImpl->ResolveFace(family);
	if (resolved.second == nullptr) return false;
	return m_pImpl->RenderGlyph(resolved.first, *resolved.second, PixelSize(pixelSize),
		glyphIndex, bold, italic, outGlyph);
}
}
