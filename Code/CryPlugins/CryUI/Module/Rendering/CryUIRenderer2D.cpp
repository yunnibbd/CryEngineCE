#include "StdAfx.h"
#include "CryUIRenderer2D.h"

#include "Rendering/UIFontService.h"

#include <CryRenderer/IRenderer.h>
#include <CryRenderer/IRenderAuxGeom.h>

#include <algorithm>
#include <vector>

namespace CryUI
{

static bool IntersectRects(const CryUI::FRect& a, const CryUI::FRect& b, CryUI::FRect& out)
{
	const float x0 = std::max(a.x, b.x);
	const float y0 = std::max(a.y, b.y);
	const float x1 = std::min(a.x + a.w, b.x + b.w);
	const float y1 = std::min(a.y + a.h, b.y + b.h);

	if (x1 <= x0 || y1 <= y0)
	{
		out = CryUI::FRect(0, 0, 0, 0);
		return false;
	}

	out = CryUI::FRect(x0, y0, x1 - x0, y1 - y0);
	return true;
}

static bool ClipImageRectAndUV(
	const CryUI::FRect& srcRect,
	float inU0, float inV0, float inU1, float inV1,
	const CryUI::FRect& clipRect,
	CryUI::FRect& outRect,
	float& outU0, float& outV0, float& outU1, float& outV1)
{
	if (!IntersectRects(srcRect, clipRect, outRect))
	{
		return false;
	}

	if (srcRect.w <= 0.0f || srcRect.h <= 0.0f)
	{
		return false;
	}

	const float du = inU1 - inU0;
	const float dv = inV1 - inV0;

	const float leftT = (outRect.x - srcRect.x) / srcRect.w;
	const float rightT = (outRect.x + outRect.w - srcRect.x) / srcRect.w;
	const float topT = (outRect.y - srcRect.y) / srcRect.h;
	const float bottomT = (outRect.y + outRect.h - srcRect.y) / srcRect.h;

	outU0 = inU0 + du * leftT;
	outU1 = inU0 + du * rightT;
	outV0 = inV0 + dv * topT;
	outV1 = inV0 + dv * bottomT;

	return true;
}

CCryUIRenderer2D::CCryUIRenderer2D(CUIFontService* pFontService)
	: m_pFontService(pFontService ? pFontService : &CUIFontService::Get())
{
}

void CCryUIRenderer2D::SetFontService(CUIFontService* pFontService)
{
	m_pFontService = pFontService ? pFontService : &CUIFontService::Get();
}

void CCryUIRenderer2D::Render(const FDrawList& drawList)
{
	if (!gEnv || !gEnv->pRenderer)
	{
		return;
	}

	const int whiteTexId = gEnv->pRenderer->GetWhiteTextureId();

	std::vector<const FDrawElement*> elements;
	elements.reserve(drawList.GetElements().size());

	for (const auto& e : drawList.GetElements())
	{
		elements.push_back(&e);
	}

	std::stable_sort(
		elements.begin(),
		elements.end(),
		[](const FDrawElement* a, const FDrawElement* b)
		{
			if (a->layer != b->layer)
			{
				return a->layer < b->layer;
			}

			const bool aText = (a->type == EDrawElementType::Text);
			const bool bText = (b->type == EDrawElementType::Text);

			if (aText != bText)
			{
				return !aText && bText;
			}

			return false;
		});

	CUIFontService& fontService = m_pFontService ? *m_pFontService : CUIFontService::Get();

	for (const FDrawElement* pElement : elements)
	{
		if (!pElement)
		{
			continue;
		}

		const FDrawElement& e = *pElement;

		switch (e.type)
		{
		case EDrawElementType::Box:
		{
			FRect drawRect = e.rect;

			if (e.hasClipRect)
			{
				if (!IntersectRects(e.rect, e.clipRect, drawRect))
				{
					break;
				}
			}

			if (e.color.a <= 0.0001f)
			{
				break;
			}

			if (whiteTexId > 0)
			{
				IRenderAuxImage::Draw2dImage(
					drawRect.x,
					drawRect.y,
					drawRect.w,
					drawRect.h,
					whiteTexId,
					0.0f, 1.0f, 1.0f, 0.0f,
					0.0f,
					e.color.r,
					e.color.g,
					e.color.b,
					e.color.a,
					1.0f);
			}
			break;
		}

		case EDrawElementType::Text:
		{
			if (e.text.empty() || e.color.a <= 0.0001f)
			{
				break;
			}

			if (e.hasClipRect)
			{
				FRect visibleRect;
				if (!IntersectRects(e.rect, e.clipRect, visibleRect))
				{
					break;
				}
			}

			FUITextStyle style;
			style.fontName = e.fontName;
			style.fontSize = e.fontSize;
			style.color = e.color;
			style.multiline = e.multiline;
			style.wrap = e.wrap;
			style.charWidthScale = e.charWidthScale;
			style.proportional = e.proportional;

			const FRect* pClipRect = e.hasClipRect ? &e.clipRect : nullptr;
			fontService.DrawText(e.rect, e.text, style, pClipRect);
			break;
		}

		case EDrawElementType::Image:
		{
			if (e.textureId <= 0 || e.color.a <= 0.0001f)
			{
				break;
			}

			FRect drawRect;
			float u0 = e.u0;
			float v0 = e.v0;
			float u1 = e.u1;
			float v1 = e.v1;

			if (e.hasClipRect)
			{
				if (!ClipImageRectAndUV(
					e.rect,
					e.u0, e.v0, e.u1, e.v1,
					e.clipRect,
					drawRect,
					u0, v0, u1, v1))
				{
					break;
				}
			}
			else
			{
				drawRect = e.rect;
			}

			IRenderAuxImage::Draw2dImage(
				drawRect.x,
				drawRect.y,
				drawRect.w,
				drawRect.h,
				e.textureId,
				u0,
				v0,
				u1,
				v1,
				e.angle,
				e.color.r,
				e.color.g,
				e.color.b,
				e.color.a,
				1.0f);
			break;
		}

		default:
			break;
		}
	}
}

}