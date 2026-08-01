#pragma once

#include "../Foundation/PlatformServices.h"
#include "../Foundation/UIEnums.h"
#include "../Foundation/UIMath.h"

#include <cstdint>
#include <string>

namespace Cry::FairyGUI
{
struct FTextureRegion
{
	FTextureHandle texture = 0;
	FRect uv = { 0.0f, 0.0f, 1.0f, 1.0f };
	FVec2 originalSize;
	FVec2 offset;
	FVec2 packedSize;
	FRect scale9Grid;
	bool rotated = false;
	bool trimmed = false;
	bool hasScale9Grid = false;
	bool tiled = false;
};

struct FRenderVertex
{
	FVec2 position;
	FVec2 uv;
	uint32_t color = 0xffffffffu;
};

struct FClipState
{
	FRect rectangle;
	FInsets softness;
	bool enabled = false;

	bool operator==(const FClipState& other) const
	{
		return enabled == other.enabled
			&& (!enabled || (rectangle.x == other.rectangle.x && rectangle.y == other.rectangle.y
				&& rectangle.width == other.rectangle.width && rectangle.height == other.rectangle.height
				&& softness.left == other.softness.left && softness.top == other.softness.top
				&& softness.right == other.softness.right && softness.bottom == other.softness.bottom));
	}
};

struct FDrawState
{
	enum class EShader : uint8_t { Rgba, Alpha, SdfText, Composite };
	enum class EMaskOperation : uint8_t { None, Push, Pop, Test };
	FTextureHandle texture = 0;
	EBlendMode blendMode = EBlendMode::NormalPremultiplied;
	FClipState clip;
	EShader shader = EShader::Rgba;
	EMaskOperation maskOperation = EMaskOperation::None;
	uint8_t stencilReference = 0;

	bool operator==(const FDrawState& other) const
	{
		return texture == other.texture && blendMode == other.blendMode && clip == other.clip
			&& shader == other.shader && maskOperation == other.maskOperation
			&& stencilReference == other.stencilReference;
	}
};

struct FDrawCommand
{
	FDrawState state;
	uint32_t firstIndex = 0;
	uint32_t indexCount = 0;
};

struct FTextCommand
{
	std::string text;
	std::string fontFamily;
	FRect bounds;
	FColor color;
	FClipState clip;
	float fontSize = 16.0f;
	float letterSpacing = 0.0f;
	float lineSpacing = 0.0f;
	uint8_t horizontalAlign = 0;
	uint8_t verticalAlign = 0;
	bool singleLine = false;
	bool bold = false;
	bool italic = false;
	bool underline = false;
};

struct FRenderOperation
{
	enum class EType : uint8_t { Geometry, Text };
	EType type = EType::Geometry;
	uint32_t index = 0;
};

struct FRenderFrame
{
	enum class EColorSpace : uint8_t { Srgb, Linear, Hdr10 };
	uint64_t frameId = 0;
	uint32_t viewportWidth = 0;
	uint32_t viewportHeight = 0;
	float dpiScale = 1.0f;
	FInsets safeArea;
	EColorSpace colorSpace = EColorSpace::Srgb;
	FRenderTargetHandle renderTarget = 0;
};

inline uint8_t FloatColorToByte(float value)
{
	if (value <= 0.0f)
	{
		return 0;
	}
	if (value >= 1.0f)
	{
		return 255;
	}
	return static_cast<uint8_t>(value * 255.0f + 0.5f);
}

inline uint32_t PackPremultipliedColor(const FColor& color, float alpha)
{
	const float finalAlpha = color.a * alpha;
	// CryEngine's SVF_TP3F_C4B_T2F vertex format stores UCol as BGRA bytes.
	// The UI2D shader converts that native vertex layout back to RGBA, so the
	// packed integer must place blue in the least-significant byte.
	return static_cast<uint32_t>(FloatColorToByte(color.b * finalAlpha))
		| (static_cast<uint32_t>(FloatColorToByte(color.g * finalAlpha)) << 8)
		| (static_cast<uint32_t>(FloatColorToByte(color.r * finalAlpha)) << 16)
		| (static_cast<uint32_t>(FloatColorToByte(finalAlpha)) << 24);
}
}
