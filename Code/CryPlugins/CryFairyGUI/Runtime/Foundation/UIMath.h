#pragma once

#include <algorithm>
#include <cmath>

namespace Cry::FairyGUI
{
struct FVec2
{
	float x = 0.0f;
	float y = 0.0f;
};

inline FVec2 operator+(const FVec2& lhs, const FVec2& rhs)
{
	return { lhs.x + rhs.x, lhs.y + rhs.y };
}

inline FVec2 operator-(const FVec2& lhs, const FVec2& rhs)
{
	return { lhs.x - rhs.x, lhs.y - rhs.y };
}

struct FRect
{
	float x = 0.0f;
	float y = 0.0f;
	float width = 0.0f;
	float height = 0.0f;

	bool Contains(const FVec2& point) const
	{
		return point.x >= x && point.y >= y && point.x < x + width && point.y < y + height;
	}

	bool IsEmpty() const { return width <= 0.0f || height <= 0.0f; }
};

struct FInsets
{
	float left = 0.0f;
	float top = 0.0f;
	float right = 0.0f;
	float bottom = 0.0f;
};

struct FColor
{
	float r = 1.0f;
	float g = 1.0f;
	float b = 1.0f;
	float a = 1.0f;
};

struct FMatrix2D
{
	float m00 = 1.0f;
	float m01 = 0.0f;
	float m10 = 0.0f;
	float m11 = 1.0f;
	float tx = 0.0f;
	float ty = 0.0f;

	FVec2 TransformPoint(const FVec2& point) const
	{
		return { point.x * m00 + point.y * m01 + tx, point.x * m10 + point.y * m11 + ty };
	}

	FMatrix2D operator*(const FMatrix2D& rhs) const
	{
		return {
			m00 * rhs.m00 + m01 * rhs.m10,
			m00 * rhs.m01 + m01 * rhs.m11,
			m10 * rhs.m00 + m11 * rhs.m10,
			m10 * rhs.m01 + m11 * rhs.m11,
			m00 * rhs.tx + m01 * rhs.ty + tx,
			m10 * rhs.tx + m11 * rhs.ty + ty
		};
	}

	bool TryInverse(FMatrix2D& result) const
	{
		const float determinant = m00 * m11 - m01 * m10;
		if (std::fabs(determinant) <= 1.0e-7f)
		{
			return false;
		}
		const float inverseDeterminant = 1.0f / determinant;
		result.m00 = m11 * inverseDeterminant;
		result.m01 = -m01 * inverseDeterminant;
		result.m10 = -m10 * inverseDeterminant;
		result.m11 = m00 * inverseDeterminant;
		result.tx = -(result.m00 * tx + result.m01 * ty);
		result.ty = -(result.m10 * tx + result.m11 * ty);
		return true;
	}

	static FMatrix2D FromTransform(
		const FVec2& position,
		const FVec2& scale,
		float rotationDegrees,
		const FVec2& pivotOffset,
		const FVec2& skewDegrees = {})
	{
		const float radians = rotationDegrees * 0.01745329251994329577f;
		const float sine = std::sin(radians);
		const float cosine = std::cos(radians);
		const float skewX = std::tan(skewDegrees.x * 0.01745329251994329577f);
		const float skewY = std::tan(skewDegrees.y * 0.01745329251994329577f);
		FMatrix2D result;
		result.m00 = (cosine - sine * skewY) * scale.x;
		result.m01 = (cosine * skewX - sine) * scale.y;
		result.m10 = (sine + cosine * skewY) * scale.x;
		result.m11 = (sine * skewX + cosine) * scale.y;
		result.tx = position.x - result.m00 * pivotOffset.x - result.m01 * pivotOffset.y;
		result.ty = position.y - result.m10 * pivotOffset.x - result.m11 * pivotOffset.y;
		return result;
	}
};

inline FRect TransformBounds(const FMatrix2D& transform, const FRect& rectangle)
{
	const FVec2 points[] = {
		transform.TransformPoint({ rectangle.x, rectangle.y }),
		transform.TransformPoint({ rectangle.x + rectangle.width, rectangle.y }),
		transform.TransformPoint({ rectangle.x + rectangle.width, rectangle.y + rectangle.height }),
		transform.TransformPoint({ rectangle.x, rectangle.y + rectangle.height })
	};
	float minimumX = points[0].x;
	float maximumX = points[0].x;
	float minimumY = points[0].y;
	float maximumY = points[0].y;
	for (size_t i = 1; i < 4; ++i)
	{
		minimumX = std::min(minimumX, points[i].x);
		maximumX = std::max(maximumX, points[i].x);
		minimumY = std::min(minimumY, points[i].y);
		maximumY = std::max(maximumY, points[i].y);
	}
	return { minimumX, minimumY, maximumX - minimumX, maximumY - minimumY };
}
}
