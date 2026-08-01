#pragma once

#include "DisplayObject.h"

#include <array>
#include <vector>

namespace Cry::FairyGUI
{
class CShapeNode final : public CDisplayObject
{
public:
	void SetShape(uint8_t type, float lineSize, const FColor& lineColor, const FColor& fillColor);
	bool SetRoundedRectangle(const std::array<float, 4>& cornerRadii);
	bool SetPolygon(std::vector<FVec2> points);
	bool SetRegularPolygon(uint16_t sides, float startAngle, std::vector<float> distances);
	bool HitTestGeometry(const FVec2& stagePoint) override;

protected:
	void OnRender(CDrawList& drawList, const FClipState& clip) override;

private:
	void AppendQuad(CDrawList& drawList, const FClipState& clip,
		float x, float y, float width, float height, const FColor& color);
	void AppendEllipse(CDrawList& drawList, const FClipState& clip);
	void AppendPolygon(CDrawList& drawList, const FClipState& clip);
	void AppendLineSegment(CDrawList& drawList, const FClipState& clip,
		const FVec2& from, const FVec2& to, float width, const FColor& color);
	bool RebuildPolygonTriangles();
	bool RebuildRegularPolygon();
	bool RebuildRoundedRectangle();
	bool ContainsLocalGeometry(const FVec2& point);
	uint8_t m_type = 0;
	float m_lineSize = 0.0f;
	FColor m_lineColor;
	FColor m_fillColor;
	std::vector<FVec2> m_polygonPoints;
	std::vector<uint16_t> m_polygonTriangles;
	std::vector<float> m_regularDistances;
	FVec2 m_regularGeometrySize = { -1.0f, -1.0f };
	FVec2 m_roundedGeometrySize = { -1.0f, -1.0f };
	std::array<float, 4> m_cornerRadii = {};
	uint16_t m_regularSides = 0;
	float m_regularStartAngle = 0.0f;
	bool m_hasRoundedRectangle = false;
};
}
