#include "TextNode.h"

#include "../Rendering/DrawList.h"

#include <cmath>
#include <algorithm>

namespace Cry::FairyGUI
{
namespace
{
void AppendSolidRect(CDrawList& drawList, const FMatrix2D& transform,
	const FRect& rectangle, const FColor& color, float alpha, const FClipState& clip)
{
	if (rectangle.width <= 0.0f || rectangle.height <= 0.0f) return;
	const uint32_t packed = PackPremultipliedColor(color, alpha);
	FRenderVertex vertices[4] = {
		{ transform.TransformPoint({ rectangle.x, rectangle.y }), {}, packed },
		{ transform.TransformPoint({ rectangle.x + rectangle.width, rectangle.y }), {}, packed },
		{ transform.TransformPoint({ rectangle.x + rectangle.width, rectangle.y + rectangle.height }), {}, packed },
		{ transform.TransformPoint({ rectangle.x, rectangle.y + rectangle.height }), {}, packed }
	};
	const uint16_t indices[6] = { 0, 1, 2, 0, 2, 3 };
	FDrawState state;
	state.blendMode = EBlendMode::NormalPremultiplied;
	state.clip = clip;
	state.shader = FDrawState::EShader::Rgba;
	drawList.Append(state, vertices, 4, indices, 6);
}

void AppendGlyph(CDrawList& drawList, const FMatrix2D& transform,
	const FPlacedTextGlyph& placed, float horizontalOffset, float verticalOffset,
	const FVec2& effectOffset, const FColor& color, float alpha, const FClipState& clip)
{
	if (placed.inlineImage || placed.glyph.size.x <= 0.0f || placed.glyph.size.y <= 0.0f) return;
	const float left = placed.x + placed.shapingOffset.x + horizontalOffset
		+ placed.glyph.bearing.x + effectOffset.x;
	const float top = placed.y + placed.shapingOffset.y + verticalOffset
		+ placed.baseline - placed.glyph.bearing.y + effectOffset.y;
	const float right = left + placed.glyph.size.x;
	const float bottom = top + placed.glyph.size.y;
	const FRect& uv = placed.glyph.uv;
	const uint32_t packed = PackPremultipliedColor(color, alpha);
	FRenderVertex vertices[4] = {
		{ transform.TransformPoint({ left, top }), { uv.x, uv.y }, packed },
		{ transform.TransformPoint({ right, top }), { uv.x + uv.width, uv.y }, packed },
		{ transform.TransformPoint({ right, bottom }), { uv.x + uv.width, uv.y + uv.height }, packed },
		{ transform.TransformPoint({ left, bottom }), { uv.x, uv.y + uv.height }, packed }
	};
	const uint16_t indices[6] = { 0, 1, 2, 0, 2, 3 };
	FDrawState state;
	state.texture = placed.glyph.texture;
	state.blendMode = EBlendMode::NormalPremultiplied;
	state.clip = clip;
	state.shader = FDrawState::EShader::Alpha;
	drawList.Append(state, vertices, 4, indices, 6);
}

float CalculateTextRasterScale(const FMatrix2D& transform)
{
	const float scaleX = std::sqrt(transform.m00 * transform.m00
		+ transform.m10 * transform.m10);
	const float scaleY = std::sqrt(transform.m01 * transform.m01
		+ transform.m11 * transform.m11);
	// Rasterize at an integral physical-pixel scale. The compensated transform
	// below keeps the authored layout unchanged while avoiding magnifying a
	// low-resolution glyph atlas on high-resolution viewports.
	return std::max(1.0f, std::min(4.0f, std::ceil(std::max(scaleX, scaleY))));
}

FMatrix2D CompensateTextLayoutTransform(const FMatrix2D& transform, float rasterScale)
{
	FMatrix2D result = transform;
	result.m00 /= rasterScale;
	result.m01 /= rasterScale;
	result.m10 /= rasterScale;
	result.m11 /= rasterScale;
	return result;
}
}

bool CTextNode::Measure(float maximumWidth, FVec2& outSize) const
{
	outSize = {};
	if (m_pFontBackend == nullptr || m_fontSize <= 0.0f || m_text.empty()) return false;
	std::vector<FTextLayoutRun> scratch;
	const std::vector<FTextLayoutRun>* pRuns = &m_richRuns;
	if (m_richRuns.empty())
	{
		scratch.emplace_back();
		FTextLayoutRun& run = scratch.back();
		run.text = m_text;
		run.style.fontFamily = m_fontFamily;
		run.style.fontSize = m_fontSize * m_fontScale;
		run.style.color = m_color;
		run.style.bold = m_bold;
		run.style.italic = m_italic;
		run.style.underline = m_underline;
		pRuns = &scratch;
	}
	else if (m_fontScale < 0.9999f)
	{
		scratch = m_richRuns;
		for (FTextLayoutRun& run : scratch)
		{
			run.style.fontSize *= m_fontScale;
			run.inlineSize.x *= m_fontScale;
			run.inlineSize.y *= m_fontScale;
		}
		pRuns = &scratch;
	}
	FTextLayoutResult layout;
	if (!CTextLayout::Build(*pRuns, *m_pFontBackend, maximumWidth, m_singleLine,
		m_letterSpacing * m_fontScale, m_lineSpacing * m_fontScale, layout)) return false;
	for (const FTextLayoutLine& line : layout.lines) outSize.x = std::max(outSize.x, line.width);
	outSize.y = layout.height;
	if (m_outlineEnabled)
	{
		outSize.x += m_outlineSize * m_fontScale * 2.0f;
		outSize.y += m_outlineSize * m_fontScale * 2.0f;
	}
	if (m_shadowEnabled)
	{
		outSize.x += std::fabs(m_shadowOffset.x) * m_fontScale;
		outSize.y += std::fabs(m_shadowOffset.y) * m_fontScale;
	}
	return true;
}

void CTextNode::OnRender(CDrawList& drawList, const FClipState& clip)
{
	for (const std::shared_ptr<CDisplayObject>& displayObject : m_inlineDisplayObjects)
		if (displayObject) displayObject->SetVisible(false);

	if (m_text.empty())
	{
		if (m_editing)
		{
			const float height = m_pFontBackend != nullptr
				? m_pFontBackend->GetLineHeight(m_fontFamily.c_str(), m_fontSize) : m_fontSize;
			AppendSolidRect(drawList, WorldTransform(), { 0.0f, 0.0f, 1.0f, height },
				{ 1.0f, 1.0f, 1.0f, 1.0f }, WorldAlpha(), clip);
		}
		CContainer::OnRender(drawList, clip);
		return;
	}
	const float rasterScale = CalculateTextRasterScale(WorldTransform());
	const FMatrix2D textTransform =
		CompensateTextLayoutTransform(WorldTransform(), rasterScale);
	const FVec2 layoutSize = { Size().x * rasterScale, Size().y * rasterScale };
	if (m_pFontBackend != nullptr && m_fontSize > 0.0f)
	{
		if (m_layoutDirty || m_layoutWidth != layoutSize.x ||
			m_layoutRasterScale != rasterScale)
		{
			const std::vector<FTextLayoutRun>* pRuns = &m_richRuns;
			if (m_richRuns.empty())
			{
				m_layoutRunsScratch.clear();
				m_layoutRunsScratch.emplace_back();
				FTextLayoutRun& run = m_layoutRunsScratch.back();
				run.text = m_text;
				run.style.fontFamily = m_fontFamily;
				run.style.fontSize = m_fontSize * m_fontScale * rasterScale;
				run.style.color = m_color;
				run.style.bold = m_bold;
				run.style.italic = m_italic;
				run.style.underline = m_underline;
				pRuns = &m_layoutRunsScratch;
			}
			else if (std::fabs(m_fontScale * rasterScale - 1.0f) > 0.0001f)
			{
				m_layoutRunsScratch = m_richRuns;
				for (FTextLayoutRun& run : m_layoutRunsScratch)
				{
					run.style.fontSize *= m_fontScale * rasterScale;
					run.inlineSize.x *= m_fontScale * rasterScale;
					run.inlineSize.y *= m_fontScale * rasterScale;
				}
				pRuns = &m_layoutRunsScratch;
			}
			m_layoutWidth = layoutSize.x;
			m_layoutRasterScale = rasterScale;
			m_layoutDirty = false;
			if (!CTextLayout::Build(*pRuns, *m_pFontBackend, layoutSize.x, m_singleLine,
				m_letterSpacing * m_fontScale * rasterScale,
				m_lineSpacing * m_fontScale * rasterScale, m_layoutCache))
			{
				m_layoutCache.glyphs.clear();
				m_layoutCache.lines.clear();
				m_layoutCache.height = 0.0f;
			}
		}
		const FTextLayoutResult& layout = m_layoutCache;
		if (!layout.glyphs.empty())
		{
			float verticalOffset = 0.0f;
			if (m_verticalAlign == 1) verticalOffset = (layoutSize.y - layout.height) * 0.5f;
			else if (m_verticalAlign == 2) verticalOffset = layoutSize.y - layout.height;
			const auto inlineTop = [&](const FPlacedTextGlyph& placed)
			{
				const FTextLayoutLine& line = layout.lines[placed.line];
				float localTop = 0.0f;
				if (line.hasVisualBounds)
					localTop = (line.visualTop + line.visualBottom - placed.glyph.size.y) * 0.5f;
				else
				{
					const float contentHeight = std::max(0.0f, line.height
						- std::max(0.0f, m_lineSpacing * m_fontScale * rasterScale));
					localTop = std::max(0.0f, (contentHeight - placed.glyph.size.y) * 0.5f);
				}
				return placed.y + placed.shapingOffset.y + verticalOffset + localTop;
			};
			const uint16_t indices[6] = { 0, 1, 2, 0, 2, 3 };
			const size_t selectionEnd = m_selectionStart + m_selectionLength;
			if (m_editing && m_selectionLength != 0)
			{
				for (const FPlacedTextGlyph& placed : layout.glyphs)
				{
					const size_t placedEnd = placed.textIndex + std::max<size_t>(1, placed.textLength);
					if (placedEnd <= m_selectionStart || placed.textIndex >= selectionEnd) continue;
					float horizontalOffset = 0.0f;
					if (m_horizontalAlign == 1)
						horizontalOffset = (layoutSize.x - layout.lines[placed.line].width) * 0.5f;
					else if (m_horizontalAlign == 2)
						horizontalOffset = layoutSize.x - layout.lines[placed.line].width;
					AppendSolidRect(drawList, textTransform,
						{ placed.x + horizontalOffset, placed.y + verticalOffset,
							std::max(1.0f, placed.advance), layout.lines[placed.line].height },
						{ 0.15f, 0.45f, 0.95f, 0.55f }, WorldAlpha(), clip);
				}
			}
			if (m_shadowEnabled || m_outlineEnabled)
			{
				static const FVec2 outlineDirections[] = {
					{ -1.0f, -1.0f }, { 0.0f, -1.0f }, { 1.0f, -1.0f }, { -1.0f, 0.0f },
					{ 1.0f, 0.0f }, { -1.0f, 1.0f }, { 0.0f, 1.0f }, { 1.0f, 1.0f }
				};
				for (const FPlacedTextGlyph& placed : layout.glyphs)
				{
					float horizontalOffset = 0.0f;
					if (m_horizontalAlign == 1)
						horizontalOffset = (layoutSize.x - layout.lines[placed.line].width) * 0.5f;
					else if (m_horizontalAlign == 2)
						horizontalOffset = layoutSize.x - layout.lines[placed.line].width;
					if (m_shadowEnabled)
						AppendGlyph(drawList, textTransform, placed, horizontalOffset, verticalOffset,
							{ m_shadowOffset.x * m_fontScale * rasterScale,
								m_shadowOffset.y * m_fontScale * rasterScale },
							m_shadowColor, WorldAlpha(), clip);
					if (m_outlineEnabled)
						for (const FVec2& direction : outlineDirections)
							AppendGlyph(drawList, textTransform, placed, horizontalOffset, verticalOffset,
								{ direction.x * m_outlineSize * m_fontScale * rasterScale,
									direction.y * m_outlineSize * m_fontScale * rasterScale },
								m_outlineColor, WorldAlpha(), clip);
				}
			}
			for (const FPlacedTextGlyph& placed : layout.glyphs)
			{
				if (placed.glyph.size.x <= 0.0f || placed.glyph.size.y <= 0.0f) continue;
				float horizontalOffset = 0.0f;
				if (m_horizontalAlign == 1)
					horizontalOffset = (layoutSize.x - layout.lines[placed.line].width) * 0.5f;
				else if (m_horizontalAlign == 2)
					horizontalOffset = layoutSize.x - layout.lines[placed.line].width;
				if (!placed.inlineImage)
				{
					AppendGlyph(drawList, textTransform, placed, horizontalOffset,
						verticalOffset, {}, placed.style.color, WorldAlpha(), clip);
				}
				else if (placed.inlineDisplayObject)
				{
					if (placed.inlineRunIndex < m_inlineDisplayObjects.size())
					{
						const std::shared_ptr<CDisplayObject>& displayObject =
							m_inlineDisplayObjects[placed.inlineRunIndex];
						if (displayObject)
						{
							const float left = placed.x + placed.shapingOffset.x + horizontalOffset
								+ placed.glyph.bearing.x;
							const float top = inlineTop(placed);
							displayObject->SetPosition({ left / rasterScale, top / rasterScale });
							displayObject->SetSize({ placed.glyph.size.x / rasterScale,
								placed.glyph.size.y / rasterScale });
							displayObject->SetVisible(true);
						}
					}
				}
				else
				{
					const float left = placed.x + placed.shapingOffset.x + horizontalOffset
						+ placed.glyph.bearing.x;
					const float top = inlineTop(placed);
					const float right = left + placed.glyph.size.x;
					const float bottom = top + placed.glyph.size.y;
					const FRect& uv = placed.glyph.uv;
					const uint32_t color = PackPremultipliedColor(
						{ 1.0f, 1.0f, 1.0f, 1.0f }, WorldAlpha());
					FRenderVertex vertices[4] = {
						{ textTransform.TransformPoint({ left, top }), { uv.x, uv.y }, color },
						{ textTransform.TransformPoint({ right, top }), { uv.x + uv.width, uv.y }, color },
						{ textTransform.TransformPoint({ right, bottom }), { uv.x + uv.width, uv.y + uv.height }, color },
						{ textTransform.TransformPoint({ left, bottom }), { uv.x, uv.y + uv.height }, color }
					};
					FDrawState state;
					state.texture = placed.glyph.texture;
					state.blendMode = EBlendMode::NormalPremultiplied;
					state.clip = clip;
					state.shader = FDrawState::EShader::Rgba;
					drawList.Append(state, vertices, 4, indices, 6);
				}
				if (placed.style.underline)
					AppendSolidRect(drawList, textTransform,
						{ placed.x + horizontalOffset, placed.y + verticalOffset + placed.baseline,
							std::max(rasterScale, placed.advance),
							std::max(rasterScale, m_fontScale * rasterScale) },
						placed.style.color, WorldAlpha(), clip);
			}
			if (m_editing)
			{
				const size_t caretIndex = m_selectionStart + m_selectionLength;
				float caretX = 0.0f;
				float caretY = verticalOffset;
				float caretHeight = layout.lines.empty() ? m_fontSize * m_fontScale : layout.lines[0].height;
				size_t caretLine = 0;
				bool foundCaret = false;
				for (const FPlacedTextGlyph& placed : layout.glyphs)
				{
					const size_t textLength = std::max<size_t>(1, placed.textLength);
					const size_t placedEnd = placed.textIndex + textLength;
					if (caretIndex >= placed.textIndex && caretIndex <= placedEnd)
					{
						float fraction = static_cast<float>(caretIndex - placed.textIndex)
							/ static_cast<float>(textLength);
						if (placed.rightToLeft) fraction = 1.0f - fraction;
						caretX = placed.x + placed.advance * fraction;
						caretY = placed.y + verticalOffset;
						caretHeight = layout.lines[placed.line].height;
						caretLine = placed.line;
						foundCaret = true;
						break;
					}
					if (!foundCaret)
					{
						caretX = placed.x + placed.advance;
						caretY = placed.y + verticalOffset;
						caretHeight = layout.lines[placed.line].height;
						caretLine = placed.line;
					}
				}
				float horizontalOffset = 0.0f;
				if (m_horizontalAlign == 1)
					horizontalOffset = (layoutSize.x - layout.lines[caretLine].width) * 0.5f;
				else if (m_horizontalAlign == 2)
					horizontalOffset = layoutSize.x - layout.lines[caretLine].width;
				AppendSolidRect(drawList, textTransform,
					{ caretX + horizontalOffset, caretY, rasterScale, caretHeight },
					{ 1.0f, 1.0f, 1.0f, 1.0f }, WorldAlpha(), clip);
			}
			CContainer::OnRender(drawList, clip);
			return;
		}
	}

	const FVec2 origin = WorldTransform().TransformPoint({ 0.0f, 0.0f });
	const float scaleX = std::sqrt(WorldTransform().m00 * WorldTransform().m00
		+ WorldTransform().m10 * WorldTransform().m10);
	const float scaleY = std::sqrt(WorldTransform().m01 * WorldTransform().m01
		+ WorldTransform().m11 * WorldTransform().m11);
	FTextCommand command;
	command.text = m_text;
	command.fontFamily = m_fontFamily;
	command.bounds = { origin.x, origin.y, Size().x * scaleX, Size().y * scaleY };
	command.color = m_color;
	command.color.a *= WorldAlpha();
	command.clip = clip;
	command.fontSize = m_fontSize * m_fontScale * scaleY;
	command.letterSpacing = m_letterSpacing * m_fontScale * scaleX;
	command.lineSpacing = m_lineSpacing * m_fontScale * scaleY;
	command.horizontalAlign = m_horizontalAlign;
	command.verticalAlign = m_verticalAlign;
	command.singleLine = m_singleLine;
	command.bold = m_bold;
	command.italic = m_italic;
	command.underline = m_underline;
	drawList.AppendText(std::move(command));
	CContainer::OnRender(drawList, clip);
}
}
