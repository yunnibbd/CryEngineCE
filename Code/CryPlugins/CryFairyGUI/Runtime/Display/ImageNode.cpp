#include "ImageNode.h"

#include "../Rendering/GeometryBuilder.h"

namespace Cry::FairyGUI
{
void CImageNode::OnRender(CDrawList& drawList, const FClipState& clip)
{
	FDrawState state;
	state.texture = m_region.texture;
	state.blendMode = m_blendMode;
	state.clip = clip;
	FRect uv = m_region.uv;
	// For a rotated atlas entry, atlas U represents logical Y and atlas V
	// represents logical X. Apply flips on the matching physical UV axis so
	// the public flip modes remain relative to the unrotated image.
	const bool flipAtlasU = m_region.rotated ? m_flipVertical : m_flipHorizontal;
	const bool flipAtlasV = m_region.rotated ? m_flipHorizontal : m_flipVertical;
	if (flipAtlasU)
	{
		uv.x += uv.width;
		uv.width = -uv.width;
	}
	if (flipAtlasV)
	{
		uv.y += uv.height;
		uv.height = -uv.height;
	}
	const uint32_t color = PackPremultipliedColor(m_color, m_worldAlpha);
	FRect drawBounds = ContentBounds();
	if (m_region.trimmed && m_region.originalSize.x > 0.0f && m_region.originalSize.y > 0.0f)
	{
		const float scaleX = drawBounds.width / m_region.originalSize.x;
		const float scaleY = drawBounds.height / m_region.originalSize.y;
		drawBounds = { m_region.offset.x * scaleX, m_region.offset.y * scaleY,
			m_region.packedSize.x * scaleX, m_region.packedSize.y * scaleY };
	}
	if (m_fillMethod != EFillMethod::None)
	{
		CGeometryBuilder::AddFilledQuad(drawList, state, m_worldTransform, drawBounds, uv,
			m_fillMethod, m_fillOrigin, m_fillClockwise, m_fillAmount, color, m_region.rotated);
	}
	else if (m_region.tiled)
	{
		const FVec2 tileSize = m_region.originalSize.x > 0.0f && m_region.originalSize.y > 0.0f
			? m_region.originalSize : m_region.packedSize;
		CGeometryBuilder::AddTiledQuad(drawList, state, m_worldTransform, drawBounds, uv,
			tileSize, color, m_region.rotated);
	}
	else if (m_region.hasScale9Grid)
	{
		CGeometryBuilder::AddNineSlice(drawList, state, m_worldTransform, drawBounds, uv,
			m_region.scale9Grid, m_region.originalSize, color, m_region.rotated);
	}
	else
	{
		CGeometryBuilder::AddQuad(drawList, state, m_worldTransform, drawBounds, uv, color, m_region.rotated);
	}
}
}
