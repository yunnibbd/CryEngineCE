#include "ShapeNode.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <utility>

namespace Cry::FairyGUI
{
namespace
{
float Cross(const FVec2& first, const FVec2& second, const FVec2& third)
{
	return (second.x - first.x) * (third.y - first.y)
		- (second.y - first.y) * (third.x - first.x);
}

bool PointInTriangle(const FVec2& point, const FVec2& first,
	const FVec2& second, const FVec2& third, float orientation)
{
	constexpr float Epsilon = 0.0001f;
	return Cross(first, second, point) * orientation >= -Epsilon
		&& Cross(second, third, point) * orientation >= -Epsilon
		&& Cross(third, first, point) * orientation >= -Epsilon;
}

float SquaredDistanceToSegment(const FVec2& point, const FVec2& first,
	const FVec2& second)
{
	const float dx = second.x - first.x;
	const float dy = second.y - first.y;
	const float lengthSquared = dx * dx + dy * dy;
	if (lengthSquared <= 0.000001f)
	{
		const float x = point.x - first.x;
		const float y = point.y - first.y;
		return x * x + y * y;
	}
	const float projection = std::max(0.0f, std::min(1.0f,
		((point.x - first.x) * dx + (point.y - first.y) * dy) / lengthSquared));
	const float x = point.x - (first.x + projection * dx);
	const float y = point.y - (first.y + projection * dy);
	return x * x + y * y;
}
}

void CShapeNode::SetShape(uint8_t type, float lineSize, const FColor& lineColor,
	const FColor& fillColor)
{
	m_type = type;
	m_lineSize = std::max(0.0f, lineSize);
	m_lineColor = lineColor;
	m_fillColor = fillColor;
	m_polygonPoints.clear();
	m_polygonTriangles.clear();
	m_regularDistances.clear();
	m_regularSides = 0;
	m_hasRoundedRectangle = false;
	m_regularGeometrySize = { -1.0f, -1.0f };
	m_roundedGeometrySize = { -1.0f, -1.0f };
	MarkDirty(EDirtyFlag::Visual | EDirtyFlag::HitTest);
}

bool CShapeNode::SetRoundedRectangle(const std::array<float, 4>& cornerRadii)
{
	for (float radius : cornerRadii)
	{
		if (!std::isfinite(radius) || radius < 0.0f)
		{
			return false;
		}
	}
	m_cornerRadii = cornerRadii;
	m_regularSides = 0;
	m_hasRoundedRectangle = true;
	m_roundedGeometrySize = { -1.0f, -1.0f };
	MarkDirty(EDirtyFlag::Visual | EDirtyFlag::HitTest);
	return true;
}

bool CShapeNode::SetPolygon(std::vector<FVec2> points)
{
	if (points.size() < 3 || points.size() > UINT16_MAX)
	{
		return false;
	}
	if (points.front().x == points.back().x && points.front().y == points.back().y)
	{
		points.pop_back();
	}
	if (points.size() < 3)
	{
		return false;
	}
	m_polygonPoints = std::move(points);
	m_regularSides = 0;
	m_hasRoundedRectangle = false;
	const bool valid = RebuildPolygonTriangles();
	MarkDirty(EDirtyFlag::Visual | EDirtyFlag::HitTest);
	return valid;
}

bool CShapeNode::SetRegularPolygon(uint16_t sides, float startAngle,
	std::vector<float> distances)
{
	if (sides < 3 || sides > 4096 || distances.size() > sides)
	{
		return false;
	}
	m_regularSides = sides;
	m_hasRoundedRectangle = false;
	m_regularStartAngle = startAngle;
	m_regularDistances = std::move(distances);
	m_regularGeometrySize = { -1.0f, -1.0f };
	MarkDirty(EDirtyFlag::Visual | EDirtyFlag::HitTest);
	return true;
}

bool CShapeNode::HitTestGeometry(const FVec2& stagePoint)
{
	UpdateWorldTransform();
	FMatrix2D inverse;
	return m_worldTransform.TryInverse(inverse)
		&& ContainsLocalGeometry(inverse.TransformPoint(stagePoint));
}

bool CShapeNode::ContainsLocalGeometry(const FVec2& point)
{
	if (!std::isfinite(point.x) || !std::isfinite(point.y) || m_type == 0)
		return false;
	const FVec2 size = Size();
	const bool hasFill = m_fillColor.a > 0.0f;
	const bool hasLine = m_lineSize > 0.0f && m_lineColor.a > 0.0f;
	// A fully transparent graph is commonly used by FairyGUI packages as an
	// input-only hit area (for example, the Joystick demo's joystick_touch
	// rectangle).  Visibility and touchability decide whether an object can be
	// hit; its paint alpha must not make an otherwise valid shape disappear
	// from hit testing.
	const bool isTransparentHitArea = !hasFill && !hasLine;

	if (m_type == 1 && !m_hasRoundedRectangle)
	{
		if (!FRect{ 0.0f, 0.0f, size.x, size.y }.Contains(point)) return false;
		if (hasFill || isTransparentHitArea) return true;
		return point.x <= m_lineSize || point.y <= m_lineSize
			|| point.x >= size.x - m_lineSize || point.y >= size.y - m_lineSize;
	}
	if (m_type == 2)
	{
		const float radiusX = size.x * 0.5f;
		const float radiusY = size.y * 0.5f;
		if (radiusX <= 0.0f || radiusY <= 0.0f) return false;
		const float normalizedX = (point.x - radiusX) / radiusX;
		const float normalizedY = (point.y - radiusY) / radiusY;
		const float outer = normalizedX * normalizedX + normalizedY * normalizedY;
		if (outer > 1.0f) return false;
		if (hasFill || isTransparentHitArea) return true;
		const float innerX = std::max(0.0f, radiusX - m_lineSize);
		const float innerY = std::max(0.0f, radiusY - m_lineSize);
		if (innerX <= 0.0f || innerY <= 0.0f) return true;
		const float innerNormalizedX = (point.x - radiusX) / innerX;
		const float innerNormalizedY = (point.y - radiusY) / innerY;
		return innerNormalizedX * innerNormalizedX
			+ innerNormalizedY * innerNormalizedY >= 1.0f;
	}

	if (m_type == 4 && !RebuildRegularPolygon()) return false;
	if (m_type == 1 && m_hasRoundedRectangle && !RebuildRoundedRectangle()) return false;
	if (m_polygonPoints.size() < 3) return false;
	if (hasFill || isTransparentHitArea)
	{
		for (size_t index = 0; index + 2 < m_polygonTriangles.size(); index += 3)
		{
			const FVec2& first = m_polygonPoints[m_polygonTriangles[index]];
			const FVec2& second = m_polygonPoints[m_polygonTriangles[index + 1]];
			const FVec2& third = m_polygonPoints[m_polygonTriangles[index + 2]];
			const float orientation = Cross(first, second, third) >= 0.0f ? 1.0f : -1.0f;
			if (PointInTriangle(point, first, second, third, orientation)) return true;
		}
	}
	if (hasLine)
	{
		const float radiusSquared = m_lineSize * m_lineSize * 0.25f;
		for (size_t index = 0; index < m_polygonPoints.size(); ++index)
		{
			if (SquaredDistanceToSegment(point, m_polygonPoints[index],
				m_polygonPoints[(index + 1) % m_polygonPoints.size()]) <= radiusSquared)
				return true;
		}
	}
	return false;
}

bool CShapeNode::RebuildRoundedRectangle()
{
	const FVec2 size = Size();
	if (size.x == m_roundedGeometrySize.x && size.y == m_roundedGeometrySize.y
		&& !m_polygonTriangles.empty())
	{
		return true;
	}
	if (size.x <= 0.0f || size.y <= 0.0f)
	{
		m_polygonPoints.clear();
		m_polygonTriangles.clear();
		return false;
	}

	std::array<float, 4> radii = m_cornerRadii;
	float scale = 1.0f;
	const auto constrain = [&scale](float available, float required)
	{
		if (required > 0.0f) scale = std::min(scale, available / required);
	};
	constrain(size.x, radii[0] + radii[1]);
	constrain(size.x, radii[3] + radii[2]);
	constrain(size.y, radii[0] + radii[3]);
	constrain(size.y, radii[1] + radii[2]);
	if (scale < 1.0f)
	{
		for (float& radius : radii) radius *= std::max(0.0f, scale);
	}

	constexpr size_t SegmentsPerCorner = 8;
	constexpr float Pi = 3.14159265358979323846f;
	m_polygonPoints.clear();
	m_polygonPoints.reserve((SegmentsPerCorner + 1) * 4);
	const auto appendCorner = [this](const FVec2& center, float radius,
		float startAngle)
	{
		if (radius <= 0.0001f)
		{
			m_polygonPoints.push_back(center);
			return;
		}
		for (size_t segment = 0; segment <= SegmentsPerCorner; ++segment)
		{
			const float angle = startAngle + static_cast<float>(segment)
				* (Pi * 0.5f / static_cast<float>(SegmentsPerCorner));
			m_polygonPoints.push_back({ center.x + std::cos(angle) * radius,
				center.y + std::sin(angle) * radius });
		}
	};
	appendCorner({ radii[0], radii[0] }, radii[0], Pi);
	appendCorner({ size.x - radii[1], radii[1] }, radii[1], Pi * 1.5f);
	appendCorner({ size.x - radii[2], size.y - radii[2] }, radii[2], 0.0f);
	appendCorner({ radii[3], size.y - radii[3] }, radii[3], Pi * 0.5f);
	m_roundedGeometrySize = size;
	return RebuildPolygonTriangles();
}

bool CShapeNode::RebuildPolygonTriangles()
{
	m_polygonTriangles.clear();
	if (m_polygonPoints.size() < 3 || m_polygonPoints.size() > UINT16_MAX)
	{
		return false;
	}
	float signedArea = 0.0f;
	for (size_t index = 0; index < m_polygonPoints.size(); ++index)
	{
		const FVec2& current = m_polygonPoints[index];
		const FVec2& next = m_polygonPoints[(index + 1) % m_polygonPoints.size()];
		signedArea += current.x * next.y - next.x * current.y;
	}
	if (std::fabs(signedArea) <= 0.0001f)
	{
		return false;
	}
	const float orientation = signedArea > 0.0f ? 1.0f : -1.0f;
	std::vector<uint16_t> remaining;
	remaining.reserve(m_polygonPoints.size());
	for (size_t index = 0; index < m_polygonPoints.size(); ++index)
	{
		remaining.push_back(static_cast<uint16_t>(index));
	}
	m_polygonTriangles.reserve((m_polygonPoints.size() - 2) * 3);
	while (remaining.size() > 3)
	{
		bool clipped = false;
		for (size_t index = 0; index < remaining.size(); ++index)
		{
			const uint16_t previous = remaining[(index + remaining.size() - 1) % remaining.size()];
			const uint16_t current = remaining[index];
			const uint16_t next = remaining[(index + 1) % remaining.size()];
			if (Cross(m_polygonPoints[previous], m_polygonPoints[current],
				m_polygonPoints[next]) * orientation <= 0.0001f)
			{
				continue;
			}
			bool containsPoint = false;
			for (uint16_t candidate : remaining)
			{
				if (candidate == previous || candidate == current || candidate == next) continue;
				if (PointInTriangle(m_polygonPoints[candidate], m_polygonPoints[previous],
					m_polygonPoints[current], m_polygonPoints[next], orientation))
				{
					containsPoint = true;
					break;
				}
			}
			if (containsPoint) continue;
			m_polygonTriangles.push_back(previous);
			m_polygonTriangles.push_back(current);
			m_polygonTriangles.push_back(next);
			remaining.erase(remaining.begin() + index);
			clipped = true;
			break;
		}
		if (!clipped)
		{
			m_polygonTriangles.clear();
			return false;
		}
	}
	for (uint16_t index : remaining)
	{
		m_polygonTriangles.push_back(index);
	}
	return true;
}

bool CShapeNode::RebuildRegularPolygon()
{
	if (m_regularSides < 3)
	{
		return false;
	}
	const FVec2 size = Size();
	if (size.x == m_regularGeometrySize.x && size.y == m_regularGeometrySize.y
		&& m_polygonPoints.size() == m_regularSides)
	{
		return !m_polygonTriangles.empty();
	}
	constexpr float Pi = 3.14159265358979323846f;
	const float radius = std::min(size.x, size.y) * 0.5f;
	const FVec2 center = { size.x * 0.5f, size.y * 0.5f };
	const float step = 2.0f * Pi / static_cast<float>(m_regularSides);
	float angle = m_regularStartAngle * Pi / 180.0f;
	m_polygonPoints.clear();
	m_polygonPoints.reserve(m_regularSides);
	for (uint16_t index = 0; index < m_regularSides; ++index)
	{
		const float distance = index < m_regularDistances.size() ? m_regularDistances[index] : 1.0f;
		m_polygonPoints.push_back({ center.x + radius * distance * std::cos(angle),
			center.y - radius * distance * std::sin(angle) });
		angle += step;
	}
	m_regularGeometrySize = size;
	return RebuildPolygonTriangles();
}

void CShapeNode::AppendQuad(CDrawList& drawList, const FClipState& clip,
	float x, float y, float width, float height, const FColor& color)
{
	if (width <= 0.0f || height <= 0.0f || color.a <= 0.0f) return;
	const FMatrix2D& transform = WorldTransform();
	const uint32_t packed = PackPremultipliedColor(color, WorldAlpha());
	const FRenderVertex vertices[] = {
		{ transform.TransformPoint({ x, y }), {}, packed },
		{ transform.TransformPoint({ x + width, y }), {}, packed },
		{ transform.TransformPoint({ x + width, y + height }), {}, packed },
		{ transform.TransformPoint({ x, y + height }), {}, packed }
	};
	const uint16_t indices[] = { 0, 1, 2, 0, 2, 3 };
	FDrawState state;
	state.blendMode = m_blendMode;
	state.clip = clip;
	drawList.Append(state, vertices, 4, indices, 6);
}

void CShapeNode::AppendLineSegment(CDrawList& drawList, const FClipState& clip,
	const FVec2& from, const FVec2& to, float width, const FColor& color)
{
	const float deltaX = to.x - from.x;
	const float deltaY = to.y - from.y;
	const float length = std::sqrt(deltaX * deltaX + deltaY * deltaY);
	if (length <= 0.0001f || width <= 0.0f || color.a <= 0.0f) return;
	const float halfWidth = width * 0.5f;
	const FVec2 normal = { -deltaY / length * halfWidth, deltaX / length * halfWidth };
	const FMatrix2D& transform = WorldTransform();
	const uint32_t packed = PackPremultipliedColor(color, WorldAlpha());
	const FRenderVertex vertices[] = {
		{ transform.TransformPoint({ from.x + normal.x, from.y + normal.y }), {}, packed },
		{ transform.TransformPoint({ to.x + normal.x, to.y + normal.y }), {}, packed },
		{ transform.TransformPoint({ to.x - normal.x, to.y - normal.y }), {}, packed },
		{ transform.TransformPoint({ from.x - normal.x, from.y - normal.y }), {}, packed }
	};
	const uint16_t indices[] = { 0, 1, 2, 0, 2, 3 };
	FDrawState state;
	state.blendMode = m_blendMode;
	state.clip = clip;
	drawList.Append(state, vertices, 4, indices, 6);
}

void CShapeNode::AppendPolygon(CDrawList& drawList, const FClipState& clip)
{
	if (m_polygonTriangles.empty()) return;
	FDrawState state;
	state.blendMode = m_blendMode;
	state.clip = clip;
	const FMatrix2D& transform = WorldTransform();
	if (m_fillColor.a > 0.0f)
	{
		const uint32_t color = PackPremultipliedColor(m_fillColor, WorldAlpha());
		const uint16_t indices[] = { 0, 1, 2 };
		for (size_t index = 0; index < m_polygonTriangles.size(); index += 3)
		{
			FRenderVertex vertices[3];
			for (size_t vertex = 0; vertex < 3; ++vertex)
			{
				vertices[vertex] = { transform.TransformPoint(
					m_polygonPoints[m_polygonTriangles[index + vertex]]), {}, color };
			}
			drawList.Append(state, vertices, 3, indices, 3);
		}
	}
	if (m_lineSize > 0.0f && m_lineColor.a > 0.0f)
	{
		for (size_t index = 0; index < m_polygonPoints.size(); ++index)
		{
			AppendLineSegment(drawList, clip, m_polygonPoints[index],
				m_polygonPoints[(index + 1) % m_polygonPoints.size()], m_lineSize, m_lineColor);
		}
	}
}

void CShapeNode::AppendEllipse(CDrawList& drawList, const FClipState& clip)
{
	constexpr size_t SegmentCount = 32;
	constexpr float Pi = 3.14159265358979323846f;
	const float radiusX = Size().x * 0.5f;
	const float radiusY = Size().y * 0.5f;
	if (radiusX <= 0.0f || radiusY <= 0.0f) return;

	const FMatrix2D& transform = WorldTransform();
	FDrawState state;
	state.blendMode = m_blendMode;
	state.clip = clip;

	if (m_fillColor.a > 0.0f)
	{
		std::array<FRenderVertex, SegmentCount + 1> vertices;
		std::array<uint16_t, SegmentCount * 3> indices;
		const uint32_t color = PackPremultipliedColor(m_fillColor, WorldAlpha());
		vertices[0] = { transform.TransformPoint({ radiusX, radiusY }), {}, color };
		for (size_t segment = 0; segment < SegmentCount; ++segment)
		{
			const float angle = static_cast<float>(segment) * (2.0f * Pi / SegmentCount);
			vertices[segment + 1] = { transform.TransformPoint({
				radiusX + std::cos(angle) * radiusX,
				radiusY + std::sin(angle) * radiusY }), {}, color };
			indices[segment * 3] = 0;
			indices[segment * 3 + 1] = static_cast<uint16_t>(segment + 1);
			indices[segment * 3 + 2] = static_cast<uint16_t>((segment + 1) % SegmentCount + 1);
		}
		drawList.Append(state, vertices.data(), vertices.size(), indices.data(), indices.size());
	}

	if (m_lineSize > 0.0f && m_lineColor.a > 0.0f)
	{
		std::array<FRenderVertex, SegmentCount * 2> vertices;
		std::array<uint16_t, SegmentCount * 6> indices;
		const float innerX = std::max(0.0f, radiusX - m_lineSize);
		const float innerY = std::max(0.0f, radiusY - m_lineSize);
		const uint32_t color = PackPremultipliedColor(m_lineColor, WorldAlpha());
		for (size_t segment = 0; segment < SegmentCount; ++segment)
		{
			const float angle = static_cast<float>(segment) * (2.0f * Pi / SegmentCount);
			const float cosine = std::cos(angle);
			const float sine = std::sin(angle);
			vertices[segment * 2] = { transform.TransformPoint({
				radiusX + cosine * radiusX, radiusY + sine * radiusY }), {}, color };
			vertices[segment * 2 + 1] = { transform.TransformPoint({
				radiusX + cosine * innerX, radiusY + sine * innerY }), {}, color };
			const uint16_t outer = static_cast<uint16_t>(segment * 2);
			const uint16_t inner = static_cast<uint16_t>(outer + 1);
			const uint16_t nextOuter = static_cast<uint16_t>(((segment + 1) % SegmentCount) * 2);
			const uint16_t nextInner = static_cast<uint16_t>(nextOuter + 1);
			indices[segment * 6] = outer;
			indices[segment * 6 + 1] = nextOuter;
			indices[segment * 6 + 2] = nextInner;
			indices[segment * 6 + 3] = outer;
			indices[segment * 6 + 4] = nextInner;
			indices[segment * 6 + 5] = inner;
		}
		drawList.Append(state, vertices.data(), vertices.size(), indices.data(), indices.size());
	}
}

void CShapeNode::OnRender(CDrawList& drawList, const FClipState& clip)
{
	if (m_type == 0) return;
	if (m_type == 3 || m_type == 4)
	{
		if (m_type != 4 || RebuildRegularPolygon()) AppendPolygon(drawList, clip);
		return;
	}
	if (m_type == 1 && m_hasRoundedRectangle)
	{
		if (RebuildRoundedRectangle()) AppendPolygon(drawList, clip);
		return;
	}
	if (m_type == 2)
	{
		AppendEllipse(drawList, clip);
		return;
	}
	AppendQuad(drawList, clip, 0.0f, 0.0f, Size().x, Size().y, m_fillColor);
	if (m_lineSize > 0.0f)
	{
		const float line = m_lineSize;
		AppendQuad(drawList, clip, 0.0f, 0.0f, Size().x, line, m_lineColor);
		AppendQuad(drawList, clip, 0.0f, Size().y - line, Size().x, line, m_lineColor);
		AppendQuad(drawList, clip, 0.0f, line, line, Size().y - line * 2.0f, m_lineColor);
		AppendQuad(drawList, clip, Size().x - line, line, line, Size().y - line * 2.0f, m_lineColor);
	}
}
}
