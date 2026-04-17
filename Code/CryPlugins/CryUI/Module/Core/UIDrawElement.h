#pragma once

#include "UITypes.h"
#include "UIGeometry.h"

#include <string>

namespace CryUI
{

enum class EDrawElementType
{
	Box,
	Text,
	Image
};

struct FDrawElement
{
	EDrawElementType type = EDrawElementType::Box;
	FRect rect;
	FColor color;

	std::string text;
	std::string fontName;
	float fontSize = 16.0f;
	bool multiline = true;
	bool wrap = false;
	float charWidthScale = 1.0f;
	bool proportional = true;

	int textureId = 0;
	float u0 = 0.0f;
	float v0 = 0.0f;
	float u1 = 1.0f;
	float v1 = 1.0f;
	float angle = 0.0f;

	bool hasClipRect = false;
	FRect clipRect;

	int layer = 0;

	static FDrawElement MakeBox(const FRect& rect, const FColor& color, int layer)
	{
		FDrawElement e;
		e.type = EDrawElementType::Box;
		e.rect = rect;
		e.color = color;
		e.layer = layer;
		return e;
	}

	static FDrawElement MakeText(
		const FRect& rect,
		const std::string& text,
		const FColor& color,
		float fontSize,
		int layer,
		const std::string& fontName = std::string(),
		bool multiline = true,
		bool wrap = false)
	{
		FDrawElement e;
		e.type = EDrawElementType::Text;
		e.rect = rect;
		e.text = text;
		e.color = color;
		e.fontSize = fontSize;
		e.fontName = fontName;
		e.multiline = multiline;
		e.wrap = wrap;
		e.layer = layer;
		return e;
	}

	static FDrawElement MakeImage(
		const FRect& rect,
		int textureId,
		const FColor& tint,
		float u0,
		float v0,
		float u1,
		float v1,
		float angle,
		int layer)
	{
		FDrawElement e;
		e.type = EDrawElementType::Image;
		e.rect = rect;
		e.textureId = textureId;
		e.color = tint;
		e.u0 = u0;
		e.v0 = v0;
		e.u1 = u1;
		e.v1 = v1;
		e.angle = angle;
		e.layer = layer;
		return e;
	}
};

}