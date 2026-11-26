#pragma once

#include "UIMath.h"
#include "../Input/InputTypes.h"

#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <string_view>
#include <vector>

namespace Cry::FairyGUI
{
class CDrawList;
struct FRenderFrame;

using FTextureHandle = uint64_t;
using FRenderTargetHandle = uint64_t;
using FAudioHandle = uint64_t;

struct FRenderTargetDesc
{
	enum class EColorSpace : uint8_t { Srgb, Linear, Hdr10 };
	uint32_t width = 0;
	uint32_t height = 0;
	EColorSpace colorSpace = EColorSpace::Srgb;
	FColor clearColor = { 0.0f, 0.0f, 0.0f, 0.0f };
	bool transient = true;
	bool clearOnRender = true;
};

struct FRenderTargetResource
{
	FRenderTargetHandle target = 0;
	FTextureHandle texture = 0;
	explicit operator bool() const { return target != 0 && texture != 0; }
};

struct FTextureRequest
{
	std::string path;
	bool premultipliedAlpha = true;
};

struct IFileSystem
{
	virtual ~IFileSystem() = default;
	virtual bool ReadAllBytes(const char* logicalPath, std::vector<uint8_t>& outBytes, std::string& outError) = 0;
};

struct ITextureProvider
{
	virtual ~ITextureProvider() = default;
	virtual FTextureHandle RequestTexture(const FTextureRequest& request) = 0;
	virtual void ReleaseTexture(FTextureHandle texture) = 0;
};

struct IRuntimeRenderer
{
	virtual ~IRuntimeRenderer() = default;
	virtual void BeginFrame(uint64_t frameId, uint32_t width, uint32_t height, float dpiScale) = 0;
	virtual void SubmitFrame(const FRenderFrame& frame, const CDrawList& drawList) = 0;
	virtual void EndFrame() = 0;
	virtual FRenderTargetResource CreateRenderTarget(const FRenderTargetDesc&) { return {}; }
	virtual void DestroyRenderTarget(FRenderTargetHandle) {}
};

struct IFontBackend
{
	using FFontFaceHandle = uint64_t;

	enum class ETextDirection : uint8_t
	{
		Auto,
		LeftToRight,
		RightToLeft
	};

	virtual ~IFontBackend() = default;
	virtual bool HasGlyph(const char* family, uint32_t codepoint) const = 0;
	struct FGlyph
	{
		FTextureHandle texture = 0;
		FRect uv;
		FVec2 size;
		FVec2 bearing;
		float advance = 0.0f;
	};
	struct FShapedGlyph
	{
		FFontFaceHandle face = 0;
		uint32_t glyphIndex = 0;
		uint32_t cluster = 0;
		float xAdvance = 0.0f;
		float yAdvance = 0.0f;
		float xOffset = 0.0f;
		float yOffset = 0.0f;
	};
	virtual bool GetGlyph(const char* family, float pixelSize, uint32_t codepoint,
		FGlyph& outGlyph) = 0;
	virtual bool GetStyledGlyph(const char* family, float pixelSize, uint32_t codepoint,
		bool bold, bool italic, FGlyph& outGlyph)
	{
		(void)bold;
		(void)italic;
		return GetGlyph(family, pixelSize, codepoint, outGlyph);
	}
	virtual bool ShapeText(const char*, float, std::string_view, ETextDirection,
		std::vector<FShapedGlyph>&) { return false; }
	virtual bool GetGlyphByIndex(FFontFaceHandle, const char*, float, uint32_t,
		FGlyph&) { return false; }
	virtual bool GetStyledGlyphByIndex(FFontFaceHandle face, const char* family,
		float pixelSize, uint32_t glyphIndex, bool bold, bool italic, FGlyph& outGlyph)
	{
		(void)bold;
		(void)italic;
		return GetGlyphByIndex(face, family, pixelSize, glyphIndex, outGlyph);
	}
	virtual float GetAscent(const char*, float pixelSize) { return pixelSize; }
	virtual float GetLineHeight(const char* family, float pixelSize) = 0;
};

struct IInputSource
{
	virtual ~IInputSource() = default;
	virtual void SetPointerConsumer(std::function<void(const FPointerInput&)> consumer) = 0;
	virtual void SetKeyConsumer(std::function<void(const FKeyInput&)> consumer) = 0;
	virtual void SetTextConsumer(std::function<void(const FTextInput&)> consumer) = 0;
	virtual void SetImeConsumer(std::function<void(const FImeInput&)> consumer) = 0;
};

struct IAudioBackend
{
	virtual ~IAudioBackend() = default;
	virtual FAudioHandle Play(const char* logicalPath, float volume) = 0;
	virtual void Stop(FAudioHandle handle) = 0;
};

struct ILocalizationProvider
{
	virtual ~ILocalizationProvider() = default;
	// Returns a stable language identifier for change detection (for example
	// "english" or "schinese"). An empty string means no language is active.
	virtual const char* GetLanguage() const = 0;
	// Resolves labels in source using the active engine language. Returning
	// false leaves the authored source text unchanged.
	virtual bool Localize(const char* source, std::string& outText) const = 0;
};

struct IClock
{
	virtual ~IClock() = default;
	virtual double GetUiTimeSeconds() const = 0;
};

struct IJobDispatcher
{
	virtual ~IJobDispatcher() = default;
	virtual void Dispatch(std::function<void()> work, std::function<void()> completion) = 0;
};

struct FPlatformServices
{
	IFileSystem* pFileSystem = nullptr;
	ITextureProvider* pTextureProvider = nullptr;
	IRuntimeRenderer* pRenderer = nullptr;
	IFontBackend* pFontBackend = nullptr;
	IInputSource* pInputSource = nullptr;
	IAudioBackend* pAudioBackend = nullptr;
	IClock* pClock = nullptr;
	IJobDispatcher* pJobs = nullptr;
	ILocalizationProvider* pLocalization = nullptr;

	bool HasRequiredServices() const
	{
		return pFileSystem != nullptr && pRenderer != nullptr && pClock != nullptr;
	}
};
}
