#include "GeometryBuilder.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace Cry::FairyGUI
{
namespace
{
FVec2 MapUv(const FRect& uv, float normalizedX, float normalizedY, bool rotated)
{
	if (rotated)
	{
		// FairyGUI stores rotated atlas sprites clockwise. Map logical top-left
		// image coordinates back through the inverse rotation.
		return { uv.x + (1.0f - normalizedY) * uv.width, uv.y + normalizedX * uv.height };
	}
	return { uv.x + normalizedX * uv.width, uv.y + normalizedY * uv.height };
}

constexpr float kPi = 3.14159265358979323846f;
constexpr float kTwoPi = kPi * 2.0f;

float NormalizeAngle(float angle)
{
	angle = std::fmod(angle, kTwoPi);
	return angle < 0.0f ? angle + kTwoPi : angle;
}

float DirectedProgress(float start, float angle, bool clockwise)
{
	return NormalizeAngle(clockwise ? angle - start : start - angle);
}

FVec2 RayRectangleIntersection(const FRect& rectangle, const FVec2& center, float angle)
{
	const float directionX = std::cos(angle);
	const float directionY = std::sin(angle);
	float distance = 1.0e30f;
	if (directionX > 1.0e-6f)
		distance = std::min(distance, (rectangle.x + rectangle.width - center.x) / directionX);
	else if (directionX < -1.0e-6f)
		distance = std::min(distance, (rectangle.x - center.x) / directionX);
	if (directionY > 1.0e-6f)
		distance = std::min(distance, (rectangle.y + rectangle.height - center.y) / directionY);
	else if (directionY < -1.0e-6f)
		distance = std::min(distance, (rectangle.y - center.y) / directionY);
	return { center.x + directionX * distance, center.y + directionY * distance };
}

bool RadialParameters(EFillMethod method, uint8_t origin, bool clockwise,
	const FRect& rectangle, FVec2& outCenter, float& outStart, float& outMaximumSweep)
{
	const float left = rectangle.x;
	const float top = rectangle.y;
	const float right = rectangle.x + rectangle.width;
	const float bottom = rectangle.y + rectangle.height;
	switch (method)
	{
	case EFillMethod::Radial90:
		outMaximumSweep = kPi * 0.5f;
		switch (origin)
		{
		case 0: outCenter = { left, top }; outStart = 0.0f; break;
		case 1: outCenter = { right, top }; outStart = kPi * 0.5f; break;
		case 2: outCenter = { left, bottom }; outStart = -kPi * 0.5f; break;
		case 3: outCenter = { right, bottom }; outStart = kPi; break;
		default: return false;
		}
		break;
	case EFillMethod::Radial180:
		outMaximumSweep = kPi;
		switch (origin)
		{
		case 0: outCenter = { (left + right) * 0.5f, top }; outStart = 0.0f; break;
		case 1: outCenter = { (left + right) * 0.5f, bottom }; outStart = kPi; break;
		case 2: outCenter = { left, (top + bottom) * 0.5f }; outStart = -kPi * 0.5f; break;
		case 3: outCenter = { right, (top + bottom) * 0.5f }; outStart = kPi * 0.5f; break;
		default: return false;
		}
		break;
	case EFillMethod::Radial360:
		outMaximumSweep = kTwoPi;
		outCenter = { (left + right) * 0.5f, (top + bottom) * 0.5f };
		switch (origin)
		{
		case 0: outStart = -kPi * 0.5f; break;
		case 1: outStart = kPi * 0.5f; break;
		case 2: outStart = kPi; break;
		case 3: outStart = 0.0f; break;
		default: return false;
		}
		break;
	default:
		return false;
	}
	if (!clockwise)
	{
		outStart += outMaximumSweep;
	}
	return true;
}
}

bool CGeometryBuilder::AddQuad(CDrawList& drawList, const FDrawState& state, const FMatrix2D& worldTransform,
	const FRect& localRectangle, const FRect& uvRectangle, uint32_t color, bool rotatedUv)
{
	if (localRectangle.IsEmpty())
	{
		return true;
	}
	const FRenderVertex vertices[4] = {
		{ worldTransform.TransformPoint({ localRectangle.x, localRectangle.y }), MapUv(uvRectangle, 0.0f, 0.0f, rotatedUv), color },
		{ worldTransform.TransformPoint({ localRectangle.x + localRectangle.width, localRectangle.y }), MapUv(uvRectangle, 1.0f, 0.0f, rotatedUv), color },
		{ worldTransform.TransformPoint({ localRectangle.x + localRectangle.width, localRectangle.y + localRectangle.height }), MapUv(uvRectangle, 1.0f, 1.0f, rotatedUv), color },
		{ worldTransform.TransformPoint({ localRectangle.x, localRectangle.y + localRectangle.height }), MapUv(uvRectangle, 0.0f, 1.0f, rotatedUv), color }
	};
	const uint16_t indices[6] = { 0, 1, 2, 0, 2, 3 };
	return drawList.Append(state, vertices, 4, indices, 6);
}

bool CGeometryBuilder::AddNineSlice(CDrawList& drawList, const FDrawState& state, const FMatrix2D& worldTransform,
	const FRect& localRectangle, const FRect& uvRectangle, const FRect& scale9Grid,
	const FVec2& sourceSize, uint32_t color, bool rotatedUv)
{
	if (localRectangle.IsEmpty() || sourceSize.x <= 0.0f || sourceSize.y <= 0.0f)
	{
		return localRectangle.IsEmpty();
	}

	float left = std::max(0.0f, scale9Grid.x);
	float top = std::max(0.0f, scale9Grid.y);
	float right = std::max(0.0f, sourceSize.x - scale9Grid.x - scale9Grid.width);
	float bottom = std::max(0.0f, sourceSize.y - scale9Grid.y - scale9Grid.height);
	const float horizontalScale = left + right > localRectangle.width ? localRectangle.width / (left + right) : 1.0f;
	const float verticalScale = top + bottom > localRectangle.height ? localRectangle.height / (top + bottom) : 1.0f;
	left *= horizontalScale;
	right *= horizontalScale;
	top *= verticalScale;
	bottom *= verticalScale;

	const float positionsX[4] = { localRectangle.x, localRectangle.x + left,
		localRectangle.x + localRectangle.width - right, localRectangle.x + localRectangle.width };
	const float positionsY[4] = { localRectangle.y, localRectangle.y + top,
		localRectangle.y + localRectangle.height - bottom, localRectangle.y + localRectangle.height };
	const float normalizedX[4] = { 0.0f, scale9Grid.x / sourceSize.x,
		(scale9Grid.x + scale9Grid.width) / sourceSize.x, 1.0f };
	const float normalizedY[4] = { 0.0f, scale9Grid.y / sourceSize.y,
		(scale9Grid.y + scale9Grid.height) / sourceSize.y, 1.0f };

	FRenderVertex vertices[16];
	for (uint16_t y = 0; y < 4; ++y)
	{
		for (uint16_t x = 0; x < 4; ++x)
		{
			vertices[y * 4 + x] = { worldTransform.TransformPoint({ positionsX[x], positionsY[y] }),
				MapUv(uvRectangle, normalizedX[x], normalizedY[y], rotatedUv), color };
		}
	}
	uint16_t indices[54];
	uint16_t index = 0;
	for (uint16_t y = 0; y < 3; ++y)
	{
		for (uint16_t x = 0; x < 3; ++x)
		{
			const uint16_t topLeft = y * 4 + x;
			indices[index++] = topLeft;
			indices[index++] = topLeft + 1;
			indices[index++] = topLeft + 5;
			indices[index++] = topLeft;
			indices[index++] = topLeft + 5;
			indices[index++] = topLeft + 4;
		}
	}
	return drawList.Append(state, vertices, 16, indices, 54);
}

bool CGeometryBuilder::AddFilledQuad(CDrawList& drawList, const FDrawState& state,
	const FMatrix2D& worldTransform, const FRect& localRectangle, const FRect& uvRectangle,
	EFillMethod method, uint8_t origin, bool clockwise, float amount, uint32_t color, bool rotatedUv)
{
	if (localRectangle.IsEmpty()) return true;
	amount = std::max(0.0f, std::min(1.0f, amount));
	if (amount <= 0.0f) return true;
	if (method == EFillMethod::None || amount >= 1.0f)
		return AddQuad(drawList, state, worldTransform, localRectangle, uvRectangle, color, rotatedUv);

	if (method == EFillMethod::Horizontal || method == EFillMethod::Vertical)
	{
		if (origin > 1) return false;
		FRect rectangle = localRectangle;
		float normalizedX = 0.0f;
		float normalizedY = 0.0f;
		float normalizedWidth = 1.0f;
		float normalizedHeight = 1.0f;
		if (method == EFillMethod::Horizontal)
		{
			rectangle.width *= amount;
			normalizedWidth = amount;
			if (origin == 1)
			{
				rectangle.x += localRectangle.width - rectangle.width;
				normalizedX = 1.0f - amount;
			}
		}
		else
		{
			rectangle.height *= amount;
			normalizedHeight = amount;
			if (origin == 1)
			{
				rectangle.y += localRectangle.height - rectangle.height;
				normalizedY = 1.0f - amount;
			}
		}
		const FRenderVertex vertices[4] = {
			{ worldTransform.TransformPoint({ rectangle.x, rectangle.y }),
				MapUv(uvRectangle, normalizedX, normalizedY, rotatedUv), color },
			{ worldTransform.TransformPoint({ rectangle.x + rectangle.width, rectangle.y }),
				MapUv(uvRectangle, normalizedX + normalizedWidth, normalizedY, rotatedUv), color },
			{ worldTransform.TransformPoint({ rectangle.x + rectangle.width, rectangle.y + rectangle.height }),
				MapUv(uvRectangle, normalizedX + normalizedWidth, normalizedY + normalizedHeight, rotatedUv), color },
			{ worldTransform.TransformPoint({ rectangle.x, rectangle.y + rectangle.height }),
				MapUv(uvRectangle, normalizedX, normalizedY + normalizedHeight, rotatedUv), color }
		};
		const uint16_t indices[6] = { 0, 1, 2, 0, 2, 3 };
		return drawList.Append(state, vertices, 4, indices, 6);
	}

	FVec2 center;
	float start = 0.0f;
	float maximumSweep = 0.0f;
	if (!RadialParameters(method, origin, clockwise, localRectangle, center, start, maximumSweep))
		return false;
	const float sweep = maximumSweep * amount;
	const float end = start + (clockwise ? sweep : -sweep);
	struct FBoundaryPoint
	{
		float progress = 0.0f;
		FVec2 point;
	};
	std::vector<FBoundaryPoint> boundary;
	boundary.reserve(6);
	boundary.push_back({ 0.0f, RayRectangleIntersection(localRectangle, center, start) });
	const FVec2 corners[4] = {
		{ localRectangle.x, localRectangle.y },
		{ localRectangle.x + localRectangle.width, localRectangle.y },
		{ localRectangle.x + localRectangle.width, localRectangle.y + localRectangle.height },
		{ localRectangle.x, localRectangle.y + localRectangle.height }
	};
	for (const FVec2& corner : corners)
	{
		if (std::fabs(corner.x - center.x) <= 1.0e-6f && std::fabs(corner.y - center.y) <= 1.0e-6f)
			continue;
		const float progress = DirectedProgress(start,
			std::atan2(corner.y - center.y, corner.x - center.x), clockwise);
		if (progress > 1.0e-5f && progress < sweep - 1.0e-5f)
			boundary.push_back({ progress, corner });
	}
	boundary.push_back({ sweep, RayRectangleIntersection(localRectangle, center, end) });
	std::sort(boundary.begin(), boundary.end(), [](const FBoundaryPoint& lhs, const FBoundaryPoint& rhs)
	{
		return lhs.progress < rhs.progress;
	});

	std::vector<FRenderVertex> vertices;
	vertices.reserve(boundary.size() + 1);
	auto addVertex = [&](const FVec2& point)
	{
		const float normalizedX = (point.x - localRectangle.x) / localRectangle.width;
		const float normalizedY = (point.y - localRectangle.y) / localRectangle.height;
		vertices.push_back({ worldTransform.TransformPoint(point),
			MapUv(uvRectangle, normalizedX, normalizedY, rotatedUv), color });
	};
	addVertex(center);
	for (const FBoundaryPoint& point : boundary) addVertex(point.point);
	std::vector<uint16_t> indices;
	indices.reserve((vertices.size() - 2) * 3);
	for (uint16_t index = 1; index + 1 < vertices.size(); ++index)
	{
		indices.push_back(0);
		indices.push_back(index);
		indices.push_back(index + 1);
	}
	return drawList.Append(state, vertices.data(), vertices.size(), indices.data(), indices.size());
}

bool CGeometryBuilder::AddTiledQuad(CDrawList& drawList, const FDrawState& state,
	const FMatrix2D& worldTransform, const FRect& localRectangle, const FRect& uvRectangle,
	const FVec2& tileSize, uint32_t color, bool rotatedUv)
{
	if (localRectangle.IsEmpty()) return true;
	if (tileSize.x <= 0.0f || tileSize.y <= 0.0f) return false;
	const uint32_t columns = static_cast<uint32_t>(std::ceil(localRectangle.width / tileSize.x));
	const uint32_t rows = static_cast<uint32_t>(std::ceil(localRectangle.height / tileSize.y));
	if (columns == 0 || rows == 0 || static_cast<uint64_t>(columns) * rows > 16384u)
		return false;
	for (uint32_t row = 0; row < rows; ++row)
	{
		const float y = localRectangle.y + row * tileSize.y;
		const float height = std::min(tileSize.y, localRectangle.y + localRectangle.height - y);
		for (uint32_t column = 0; column < columns; ++column)
		{
			const float x = localRectangle.x + column * tileSize.x;
			const float width = std::min(tileSize.x, localRectangle.x + localRectangle.width - x);
			const FRect tileUv = { uvRectangle.x, uvRectangle.y,
				uvRectangle.width * (width / tileSize.x), uvRectangle.height * (height / tileSize.y) };
			if (!AddQuad(drawList, state, worldTransform, { x, y, width, height }, tileUv, color, rotatedUv))
				return false;
		}
	}
	return true;
}
}
