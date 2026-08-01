#include "MotionPath.h"

#include <algorithm>
#include <cmath>

namespace Cry::FairyGUI
{
namespace
{
FVec2 Lerp(const FVec2& first, const FVec2& second, float amount)
{
	return { first.x + (second.x - first.x) * amount,
		first.y + (second.y - first.y) * amount };
}
}

float CMotionPath::Distance(const FVec2& first, const FVec2& second)
{
	const float x = second.x - first.x;
	const float y = second.y - first.y;
	return std::sqrt(x * x + y * y);
}

void CMotionPath::Clear()
{
	m_segments.clear();
	m_points.clear();
	m_fullLength = 0.0f;
}

bool CMotionPath::Create(const std::vector<FMotionPathPoint>& points)
{
	Clear();
	if (points.size() < 2 || points.size() > 4096)
	{
		return false;
	}
	for (const FMotionPathPoint& point : points)
	{
		if (static_cast<uint8_t>(point.curve) > static_cast<uint8_t>(EMotionPathCurve::Straight)
			|| !std::isfinite(point.position.x) || !std::isfinite(point.position.y)
			|| !std::isfinite(point.control1.x) || !std::isfinite(point.control1.y)
			|| !std::isfinite(point.control2.x) || !std::isfinite(point.control2.y))
		{
			return false;
		}
	}

	std::vector<FVec2> splinePoints;
	splinePoints.reserve(points.size() + 3);
	const FMotionPathPoint* pPrevious = &points.front();
	if (pPrevious->curve == EMotionPathCurve::CatmullRomSpline)
		splinePoints.push_back(pPrevious->position);
	for (size_t index = 1; index < points.size(); ++index)
	{
		const FMotionPathPoint& current = points[index];
		if (pPrevious->curve != EMotionPathCurve::CatmullRomSpline)
		{
			FSegment segment;
			segment.type = pPrevious->curve;
			segment.pointStart = m_points.size();
			m_points.push_back(pPrevious->position);
			m_points.push_back(current.position);
			if (segment.type == EMotionPathCurve::Bezier
				|| segment.type == EMotionPathCurve::CubicBezier)
				m_points.push_back(pPrevious->control1);
			if (segment.type == EMotionPathCurve::CubicBezier)
				m_points.push_back(pPrevious->control2);
			segment.pointCount = m_points.size() - segment.pointStart;
			segment.length = Distance(pPrevious->position, current.position);
			m_fullLength += segment.length;
			m_segments.push_back(segment);
		}

		if (current.curve != EMotionPathCurve::CatmullRomSpline)
		{
			if (!splinePoints.empty())
			{
				splinePoints.push_back(current.position);
				AppendSplineSegment(splinePoints);
			}
		}
		else
		{
			splinePoints.push_back(current.position);
		}
		pPrevious = &current;
	}
	if (splinePoints.size() > 1) AppendSplineSegment(splinePoints);
	return !m_segments.empty();
}

void CMotionPath::AppendSplineSegment(std::vector<FVec2>& splinePoints)
{
	const size_t originalCount = splinePoints.size();
	splinePoints.insert(splinePoints.begin(), splinePoints.front());
	splinePoints.push_back(splinePoints[originalCount]);
	splinePoints.push_back(splinePoints[originalCount]);
	FSegment segment;
	segment.type = EMotionPathCurve::CatmullRomSpline;
	segment.pointStart = m_points.size();
	segment.pointCount = splinePoints.size();
	for (const FVec2& point : splinePoints) m_points.push_back(point);
	for (size_t index = 1; index < splinePoints.size(); ++index)
		segment.length += Distance(splinePoints[index - 1], splinePoints[index]);
	m_fullLength += segment.length;
	m_segments.push_back(segment);
	splinePoints.clear();
}

FVec2 CMotionPath::BezierPoint(const FSegment& segment, float amount) const
{
	const float inverse = 1.0f - amount;
	const FVec2& start = m_points[segment.pointStart];
	const FVec2& end = m_points[segment.pointStart + 1];
	const FVec2& control1 = m_points[segment.pointStart + 2];
	if (segment.pointCount == 4)
	{
		const FVec2& control2 = m_points[segment.pointStart + 3];
		const float a = inverse * inverse * inverse;
		const float b = 3.0f * inverse * inverse * amount;
		const float c = 3.0f * inverse * amount * amount;
		const float d = amount * amount * amount;
		return { start.x * a + control1.x * b + control2.x * c + end.x * d,
			start.y * a + control1.y * b + control2.y * c + end.y * d };
	}
	const float a = inverse * inverse;
	const float b = 2.0f * inverse * amount;
	const float c = amount * amount;
	return { start.x * a + control1.x * b + end.x * c,
		start.y * a + control1.y * b + end.y * c };
}

FVec2 CMotionPath::SplinePoint(const FSegment& segment, float amount) const
{
	const float scaled = amount * static_cast<float>(segment.pointCount - 4);
	const size_t piece = amount == 1.0f ? segment.pointCount - 4
		: static_cast<size_t>(std::floor(scaled));
	const size_t start = segment.pointStart + piece;
	const float local = amount == 1.0f ? 1.0f : scaled - std::floor(scaled);
	const float t0 = ((-local + 2.0f) * local - 1.0f) * local * 0.5f;
	const float t1 = (((3.0f * local - 5.0f) * local) * local + 2.0f) * 0.5f;
	const float t2 = ((-3.0f * local + 4.0f) * local + 1.0f) * local * 0.5f;
	const float t3 = ((local - 1.0f) * local * local) * 0.5f;
	return {
		m_points[start].x * t0 + m_points[start + 1].x * t1
			+ m_points[start + 2].x * t2 + m_points[start + 3].x * t3,
		m_points[start].y * t0 + m_points[start + 1].y * t1
			+ m_points[start + 2].y * t2 + m_points[start + 3].y * t3
	};
}

FVec2 CMotionPath::PointAt(float amount) const
{
	if (m_segments.empty()) return {};
	amount = std::max(0.0f, std::min(1.0f, amount));
	if (m_fullLength <= 0.0001f)
		return m_points[m_segments.back().pointStart + 1];
	float remaining = amount * m_fullLength;
	const FSegment* pSelected = &m_segments.back();
	float local = 1.0f;
	for (const FSegment& segment : m_segments)
	{
		if (remaining <= segment.length || &segment == &m_segments.back())
		{
			pSelected = &segment;
			local = segment.length > 0.0001f ? remaining / segment.length : 1.0f;
			break;
		}
		remaining -= segment.length;
	}
	local = std::max(0.0f, std::min(1.0f, local));
	if (pSelected->type == EMotionPathCurve::Straight)
		return Lerp(m_points[pSelected->pointStart], m_points[pSelected->pointStart + 1], local);
	if (pSelected->type == EMotionPathCurve::Bezier
		|| pSelected->type == EMotionPathCurve::CubicBezier)
		return BezierPoint(*pSelected, local);
	return SplinePoint(*pSelected, local);
}
}
