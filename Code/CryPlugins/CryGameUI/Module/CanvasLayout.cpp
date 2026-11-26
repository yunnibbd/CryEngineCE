#include "StdAfx.h"
#include "Canvas.h"

#include <algorithm>

namespace Cry::GameUI
{
namespace
{
Vec2 NonNegative(const Vec2& size)
{
	return Vec2(std::max(0.0f, size.x), std::max(0.0f, size.y));
}

Vec2 ClampSize(const Vec2& size, const SElement& item)
{
	return Vec2(clamp_tpl(size.x, item.minimum.x, item.maximum.x), clamp_tpl(size.y, item.minimum.y, item.maximum.y));
}

SRect Inset(const SRect& rect, const Vec4& padding)
{
	return { rect.position + Vec2(padding.x, padding.y), NonNegative(rect.size - Vec2(padding.x + padding.z, padding.y + padding.w)) };
}

SRect Anchored(const SRect& slot, const SElement& item, const Vec2& preferred)
{
	const Vec2 span = item.anchorMax - item.anchorMin;
	const Vec2 size = ClampSize(Vec2(span.x > 0 && slot.size.x > 0 ? span.x * slot.size.x + item.size.x : preferred.x,
	                                 span.y > 0 && slot.size.y > 0 ? span.y * slot.size.y + item.size.y : preferred.y), item);
	const Vec2 anchor(item.anchorMin.x * slot.size.x, item.anchorMin.y * slot.size.y);
	return { slot.position + anchor + item.position - Vec2(item.pivot.x * size.x, item.pivot.y * size.y), size };
}

Vec4 SampleTrack(const SAnimationTrack& track, float time)
{
	const auto next = std::upper_bound(track.keys.begin(), track.keys.end(), time,
		[](float position, const SAnimationKey& key) { return position < key.time; });
	if (next == track.keys.begin())
		return next->value;
	if (next == track.keys.end())
		return track.keys.back().value;
	const SAnimationKey& from = *std::prev(next);
	float alpha = (time - from.time) / (next->time - from.time);
	switch (track.easing)
	{
	case EEasing::EaseIn: alpha *= alpha; break;
	case EEasing::EaseOut: alpha = alpha * (2.0f - alpha); break;
	case EEasing::Smooth: alpha = alpha * alpha * (3.0f - 2.0f * alpha); break;
	default: break;
	}
	return from.value + (next->value - from.value) * alpha;
}
}

bool SRect::Contains(const Vec2& point) const
{
	const Vec2 offset = point - position;
	return offset.x >= 0 && offset.y >= 0 && offset.x < size.x && offset.y < size.y;
}

SRect SRect::Intersect(const SRect& other) const
{
	const Vec2 start(std::max(position.x, other.position.x), std::max(position.y, other.position.y));
	const Vec2 end(std::min(position.x + size.x, other.position.x + other.size.x),
	               std::min(position.y + size.y, other.position.y + other.size.y));
	return { start, NonNegative(end - start) };
}

void SCanvas::SetClientSize(const Vec2& size)
{
	if (clientSize == size)
		return;
	clientSize = size;
	scale = size.IsValid() && size.x > 0 && size.y > 0 ?
		std::min(size.x / definition.size.x, size.y / definition.size.y) : 0.0f;
	if (scale > 0 && definition.scaleMode == EScaleMode::Pixel)
		scale = 1.0f;
	origin = definition.scaleMode == EScaleMode::Fit ? (size - definition.size * scale) * 0.5f : Vec2(ZERO);
	m_layoutDirty = true;
}

void SCanvas::UpdateLayout()
{
	if (!m_layoutDirty)
		return;
	m_layoutDirty = false;
	const int count = static_cast<int>(states.size());
	for (int i = 0; i < count; ++i)
	{
		const SElement& item = definition.elements[i];
		states[i].visible = IsGroupVisible(item) && (item.parent < 0 || states[item.parent].visible);
	}
	if (scale <= 0)
		return;
	++layoutPasses;

	const SRect viewport{ -origin / scale, clientSize / scale };
	m_rootClip = viewport;
	if (definition.version == 1)
	{
		for (int i = 0; i < count; ++i)
		{
			const SElement& item = definition.elements[i];
			states[i].bounds = { item.position, item.size };
			states[i].clip = viewport;
		}
		UpdateVisuals(0);
		return;
	}
	for (int i = count - 1; i >= 0; --i)
		if (states[i].visible)
			states[i].preferred = Measure(i);
	const SRect root{ Vec2(ZERO), definition.scaleMode == EScaleMode::Fit ? definition.size : viewport.size };
	const SRect safe = Inset(root, definition.safeArea);
	m_rootClip = viewport.Intersect(safe);
	if (definition.layout.clip || definition.layout.mode == ELayout::Scroll)
		m_rootClip = m_rootClip.Intersect(Inset(safe, definition.layout.padding));
	Arrange(-1, definition.layout, safe, m_rootClip);
	UpdateVisuals(0);
}

void SCanvas::UpdateVisuals(float dt)
{
	for (size_t i = 0; i < states.size(); ++i)
	{
		SElementState& state = states[i];
		const SElement& element = definition.elements[i];
		if (!state.visible)
		{
			state.wasVisible = false;
			state.visibleTime = 0.0f;
			continue;
		}
		if (!state.wasVisible && element.animateOnShow)
		{
			state.animationTime = 0.0f;
			state.animationDirection = 1;
		}
		state.wasVisible = true;
		state.visibleTime += dt;
		if (state.animationDirection)
		{
			state.animationTime = clamp_tpl(state.animationTime + dt * state.animationDirection, 0.0f, element.animationDuration);
			if ((state.animationDirection > 0 && state.animationTime >= element.animationDuration)
			    || (state.animationDirection < 0 && state.animationTime <= 0))
				state.animationDirection = 0;
		}
		state.opacity = element.fadeIn > 0.0f ? std::min(1.0f, state.visibleTime / element.fadeIn) : 1.0f;
		state.hasAnimationColor = false;
		Vec2 offset(ZERO);
		float scaleFactor = 1.0f;
		if (state.animationTime >= 0.0f)
			for (const SAnimationTrack& track : element.tracks)
			{
				const Vec4 value = SampleTrack(track, state.animationTime);
				switch (track.property)
				{
				case ETrackProperty::Opacity: state.opacity *= value.x; break;
				case ETrackProperty::Offset: offset = Vec2(value.x, value.y); break;
				case ETrackProperty::Scale: scaleFactor = value.x; break;
				case ETrackProperty::Color:
					state.hasAnimationColor = true;
					state.animationColor = static_cast<uint32>(value.x) | (static_cast<uint32>(value.y) << 8)
						| (static_cast<uint32>(value.z) << 16) | (static_cast<uint32>(value.w) << 24);
					break;
				}
			}
		const Vec2 pivot = state.bounds.position + state.bounds.size * 0.5f;
		state.transformOrigin = offset + pivot * (1.0f - scaleFactor);
		state.transformScale = scaleFactor;
		state.visualClip = m_rootClip;
		if (element.parent >= 0)
		{
			const SElementState& parent = states[element.parent];
			state.transformOrigin = parent.transformOrigin + state.transformOrigin * parent.transformScale;
			state.transformScale *= parent.transformScale;
			state.opacity *= parent.opacity;
			state.visualClip = parent.childClip;
		}
		state.visualBounds = { state.transformOrigin + state.bounds.position * state.transformScale,
		                       state.bounds.size * state.transformScale };
		state.childClip = state.visualClip;
		if (element.layout.clip || element.layout.mode == ELayout::Scroll)
			state.childClip = state.childClip.Intersect(Inset(state.visualBounds, element.layout.padding * state.transformScale));
	}
}

Vec2 SCanvas::Measure(int index) const
{
	const SElement& item = definition.elements[index];
	const SLayout& layout = item.layout;
	const bool horizontal = layout.mode == ELayout::Horizontal;
	const bool vertical = layout.mode == ELayout::Vertical || layout.mode == ELayout::Scroll;
	Vec2 preferred(ZERO);
	float gridWidth = 0.0f;
	float rowHeight = 0.0f;
	int children = 0;
	for (int child = index + 1; child < item.subtreeEnd; child = definition.elements[child].subtreeEnd)
	{
		if (!states[child].visible)
			continue;
		const Vec2 size = states[child].preferred;
		if (horizontal)
		{
			preferred.x += size.x + (children ? layout.gap : 0.0f);
			preferred.y = std::max(preferred.y, size.y);
		}
		else if (vertical)
		{
			preferred.x = std::max(preferred.x, size.x);
			preferred.y += size.y + (children ? layout.gap : 0.0f);
		}
		else if (layout.mode == ELayout::Grid)
		{
			gridWidth = std::max(gridWidth, size.x);
			if (children % layout.columns == 0 && children)
			{
				preferred.y += rowHeight + layout.gap;
				rowHeight = 0.0f;
			}
			rowHeight = std::max(rowHeight, size.y);
		}
		else
		{
			const Vec2 edge = size + definition.elements[child].position;
			preferred.x = std::max(preferred.x, edge.x);
			preferred.y = std::max(preferred.y, edge.y);
		}
		++children;
	}
	if (layout.mode == ELayout::Grid && children)
	{
		const int columns = std::min(layout.columns, children);
		preferred.x = gridWidth * columns + layout.gap * (columns - 1);
		preferred.y += rowHeight;
	}
	preferred += Vec2(layout.padding.x + layout.padding.z, layout.padding.y + layout.padding.w);
	if (item.size.x > 0) preferred.x = item.size.x;
	if (item.size.y > 0) preferred.y = item.size.y;
	return ClampSize(preferred, item);
}

void SCanvas::Arrange(int parent, const SLayout& layout, const SRect& bounds, const SRect& clip)
{
	const int first = parent + 1;
	const int end = parent < 0 ? static_cast<int>(states.size()) : definition.elements[parent].subtreeEnd;
	const SRect area = Inset(bounds, layout.padding);
	const bool scroll = layout.mode == ELayout::Scroll;
	const bool horizontal = layout.mode == ELayout::Horizontal;
	const bool vertical = layout.mode == ELayout::Vertical || scroll;
	const bool linear = horizontal || vertical;
	const bool grid = layout.mode == ELayout::Grid;
	const SRect childClip = layout.clip || scroll ? area.Intersect(clip) : clip;
	float spare = 0.0f;
	float weight = 0.0f;
	float occupied = 0.0f;
	int count = 0;
	if (linear)
	{
		for (int i = first; i < end; i = definition.elements[i].subtreeEnd)
		{
			if (!states[i].visible)
				continue;
			occupied += (horizontal ? states[i].preferred.x : states[i].preferred.y) + (count ? layout.gap : 0.0f);
			weight += definition.elements[i].flex;
			++count;
		}
		spare = std::max(0.0f, (horizontal ? area.size.x : area.size.y) - occupied);
	}
	float offset = 0.0f;
	if (scroll && parent >= 0)
	{
		SElementState& state = states[parent];
		state.scrollLimit = std::max(0.0f, occupied - area.size.y);
		state.scroll = std::min(state.scroll, state.scrollLimit);
		offset = -state.scroll;
	}
	const float cellWidth = std::max(0.0f, (area.size.x - layout.gap * (layout.columns - 1)) / layout.columns);
	int column = 0;
	float rowHeight = 0.0f;
	for (int i = first; i < end; i = definition.elements[i].subtreeEnd)
	{
		SElementState& state = states[i];
		if (!state.visible)
			continue;
		const SElement& item = definition.elements[i];
		if (linear)
		{
			const float expansion = !scroll && weight > 0 ? spare * item.flex / weight : 0.0f;
			if (horizontal)
			{
				const float width = ClampSize(Vec2(state.preferred.x + expansion, state.preferred.y), item).x;
				const SRect slot{ area.position + Vec2(offset, 0), Vec2(0, area.size.y) };
				state.bounds = Anchored(slot, item, Vec2(width, state.preferred.y));
				offset += width + layout.gap;
			}
			else
			{
				const float height = ClampSize(Vec2(state.preferred.x, state.preferred.y + expansion), item).y;
				const SRect slot{ area.position + Vec2(0, offset), Vec2(area.size.x, 0) };
				state.bounds = Anchored(slot, item, Vec2(state.preferred.x, height));
				offset += height + layout.gap;
			}
		}
		else if (grid)
		{
			if (column == 0)
			{
				rowHeight = 0.0f;
				for (int cell = i, items = 0; cell < end && items < layout.columns; cell = definition.elements[cell].subtreeEnd)
					if (states[cell].visible)
					{
						rowHeight = std::max(rowHeight, states[cell].preferred.y);
						++items;
					}
			}
			const SRect cell{ area.position + Vec2(column * (cellWidth + layout.gap), offset), Vec2(cellWidth, rowHeight) };
			state.bounds = Anchored(cell, item, state.preferred);
			if (++column == layout.columns)
			{
				column = 0;
				offset += rowHeight + layout.gap;
			}
		}
		else
		{
			Vec2 preferred = state.preferred;
			if (layout.mode == ELayout::Overlay)
			{
				if (item.size.x == 0 && item.anchorMin.x == item.anchorMax.x) preferred.x = area.size.x;
				if (item.size.y == 0 && item.anchorMin.y == item.anchorMax.y) preferred.y = area.size.y;
			}
			state.bounds = Anchored(area, item, preferred);
		}
		state.clip = childClip;
		if (item.subtreeEnd > i + 1)
			Arrange(i, item.layout, state.bounds, childClip);
	}
}
}
