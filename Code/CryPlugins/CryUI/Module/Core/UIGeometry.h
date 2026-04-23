#pragma once

#include "UITypes.h"

namespace CryUI
{

struct FRect
{
	float x = 0.0f;
	float y = 0.0f;
	float w = 0.0f;
	float h = 0.0f;

	FRect() = default;
	FRect(float inX, float inY, float inW, float inH)
		: x(inX), y(inY), w(inW), h(inH) {
	}

	bool Contains(const FVector2f& p) const
	{
		const float dx = p.x - x;
		const float dy = p.y - y;
		return dx >= 0.0f && dy >= 0.0f && dx <= w && dy <= h;
	}
};

struct FGeometry
{
	FVector2f position;
	FVector2f size;

	FGeometry() = default;
	FGeometry(const FVector2f& inPos, const FVector2f& inSize)
		: position(inPos), size(inSize) {
	}

	FRect ToRect() const
	{
		return FRect(position.x, position.y, size.x, size.y);
	}
};

}
