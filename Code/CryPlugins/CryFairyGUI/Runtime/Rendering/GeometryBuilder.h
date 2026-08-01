#pragma once

#include "DrawList.h"

namespace Cry::FairyGUI
{
class CGeometryBuilder
{
public:
	static bool AddQuad(CDrawList& drawList, const FDrawState& state, const FMatrix2D& worldTransform,
		const FRect& localRectangle, const FRect& uvRectangle, uint32_t color, bool rotatedUv = false);
	static bool AddNineSlice(CDrawList& drawList, const FDrawState& state, const FMatrix2D& worldTransform,
		const FRect& localRectangle, const FRect& uvRectangle, const FRect& scale9Grid,
		const FVec2& sourceSize, uint32_t color, bool rotatedUv = false);
	static bool AddFilledQuad(CDrawList& drawList, const FDrawState& state, const FMatrix2D& worldTransform,
		const FRect& localRectangle, const FRect& uvRectangle, EFillMethod method, uint8_t origin,
		bool clockwise, float amount, uint32_t color, bool rotatedUv = false);
	static bool AddTiledQuad(CDrawList& drawList, const FDrawState& state, const FMatrix2D& worldTransform,
		const FRect& localRectangle, const FRect& uvRectangle, const FVec2& tileSize,
		uint32_t color, bool rotatedUv = false);
};
}
