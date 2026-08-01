#pragma once

#include "../Foundation/UIMath.h"

#include <cstdint>
#include <vector>

namespace Cry::FairyGUI
{
enum class EMotionPathCurve : uint8_t
{
	CatmullRomSpline,
	Bezier,
	CubicBezier,
	Straight
};

struct FMotionPathPoint
{
	FVec2 position;
	FVec2 control1;
	FVec2 control2;
	EMotionPathCurve curve = EMotionPathCurve::Straight;
};

class CMotionPath
{
public:
	bool Create(const std::vector<FMotionPathPoint>& points);
	void Clear();
	bool Empty() const { return m_segments.empty(); }
	FVec2 PointAt(float amount) const;
	float Length() const { return m_fullLength; }

private:
	struct FSegment
	{
		EMotionPathCurve type = EMotionPathCurve::Straight;
		float length = 0.0f;
		size_t pointStart = 0;
		size_t pointCount = 0;
	};

	void AppendSplineSegment(std::vector<FVec2>& splinePoints);
	FVec2 BezierPoint(const FSegment& segment, float amount) const;
	FVec2 SplinePoint(const FSegment& segment, float amount) const;
	static float Distance(const FVec2& first, const FVec2& second);

	std::vector<FSegment> m_segments;
	std::vector<FVec2> m_points;
	float m_fullLength = 0.0f;
};
}
