#include "StdAfx.h"
#include "Canvas.h"

#include <algorithm>
#include <numeric>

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
	if (item.aspectRatio > 0.0f)
	{
		const float minimum = std::max(item.minimum.x, item.minimum.y * item.aspectRatio);
		const float maximum = std::min(item.maximum.x, item.maximum.y * item.aspectRatio);
		const float widthFromHeight = size.y * item.aspectRatio;
		const float width = size.x <= 0.0f ? widthFromHeight
			: size.y <= 0.0f ? size.x : std::min(size.x, widthFromHeight);
		const float constrained = clamp_tpl(width, minimum, maximum);
		return Vec2(constrained, constrained / item.aspectRatio);
	}
	return Vec2(clamp_tpl(size.x, item.minimum.x, item.maximum.x), clamp_tpl(size.y, item.minimum.y, item.maximum.y));
}

Vec2 Margins(const SElement& item)
{
	return Vec2(item.margin.x + item.margin.z, item.margin.y + item.margin.w);
}

SRect Inset(const SRect& rect, const Vec4& padding)
{
	return { rect.position + Vec2(padding.x, padding.y), NonNegative(rect.size - Vec2(padding.x + padding.z, padding.y + padding.w)) };
}

SRect Anchored(const SRect& slot, const SElement& item, const Vec2& preferred, bool alignGridSlot = false)
{
	const SRect area = Inset(slot, item.margin);
	const Vec2 span = item.anchorMax - item.anchorMin;
	const auto axisSize = [](float span, float available, float explicitSize, float desired, ESlotAlignment alignment)
	{
		if (alignment == ESlotAlignment::Stretch)
			return available;
		return alignment == ESlotAlignment::Anchor && span > 0 ? span * available + explicitSize : desired;
	};
	const ESlotAlignment x = alignGridSlot ? item.slotAlignX : ESlotAlignment::Anchor;
	const ESlotAlignment y = alignGridSlot ? item.slotAlignY : ESlotAlignment::Anchor;
	const Vec2 size = ClampSize(Vec2(
		axisSize(slot.size.x > 0 ? span.x : 0, area.size.x, item.size.x, preferred.x, x),
		axisSize(slot.size.y > 0 ? span.y : 0, area.size.y, item.size.y, preferred.y, y)), item);
	const auto offset = [](float available, float size, float anchor, float pivot, ESlotAlignment alignment)
	{
		switch (alignment)
		{
		case ESlotAlignment::Anchor: return available * anchor - size * pivot;
		case ESlotAlignment::Center: return (available - size) * 0.5f;
		case ESlotAlignment::End: return available - size;
		default: return 0.0f;
		}
	};
	return { area.position + item.position + Vec2(
		offset(area.size.x, size.x, item.anchorMin.x, item.pivot.x, x),
		offset(area.size.y, size.y, item.anchorMin.y, item.pivot.y, y)), size };
}

struct SGridCell
{
	int element;
	Vec2i cell;
	Vec2i span;
};

struct SGridPlan
{
	std::vector<SGridCell> cells;
	std::vector<float> rowStarts;
	Vec2 preferred = Vec2(ZERO);
};

SGridPlan PlanGrid(const SCanvas& canvas, int first, int end, const SLayout& layout)
{
	SGridPlan plan;
	std::vector<uint64> occupied;
	const auto columns = [](const SGridCell& slot)
	{
		return (~uint64(0) >> (MaxGridColumns - slot.span.x)) << slot.cell.x;
	};
	const auto reserve = [&](const SGridCell& slot)
	{
		const int endRow = slot.cell.y + slot.span.y;
		if (endRow > static_cast<int>(occupied.size()))
			occupied.resize(endRow, 0);
		const uint64 mask = columns(slot);
		for (int row = slot.cell.y; row < endRow; ++row)
			occupied[row] |= mask;
	};
	for (int i = canvas.definition.LayoutItem(first, end); i < end; i = canvas.definition.LayoutItem(canvas.definition.elements[i].subtreeEnd, end))
	{
		if (!canvas.ParticipatesInLayout(i))
			continue;
		const SElement& item = canvas.definition.elements[i];
		plan.cells.push_back({ i, item.gridCell, item.gridSpan });
		if (item.gridCell.x >= 0)
			reserve(plan.cells.back());
	}

	// Reserve authored cells first. Automatic placement follows hierarchy order in the remaining space.
	int next = 0;
	int usedColumns = 0;
	float columnWidth = 0.0f;
	for (SGridCell& slot : plan.cells)
	{
		if (slot.cell.x < 0)
		{
			for (;; ++next)
			{
				slot.cell = Vec2i(next % layout.columns, next / layout.columns);
				if (slot.cell.x + slot.span.x > layout.columns)
					continue;
				const uint64 mask = columns(slot);
				const int endRow = std::min(slot.cell.y + slot.span.y, static_cast<int>(occupied.size()));
				if (slot.cell.y >= endRow || std::none_of(occupied.begin() + slot.cell.y, occupied.begin() + endRow,
				    [mask](uint64 row) { return (row & mask) != 0; }))
					break;
			}
			reserve(slot);
			++next;
		}
		const Vec2 measured = canvas.states[slot.element].preferred + Margins(canvas.definition.elements[slot.element]);
		columnWidth = std::max(columnWidth, (measured.x - layout.gap * (slot.span.x - 1)) / slot.span.x);
		usedColumns = std::max(usedColumns, slot.cell.x + slot.span.x);
	}
	if (plan.cells.empty())
		return plan;

	std::vector<float> heights(occupied.size());
	for (const SGridCell& slot : plan.cells)
	{
		if (slot.span.y == 1)
		{
			const float height = canvas.states[slot.element].preferred.y + Margins(canvas.definition.elements[slot.element]).y;
			heights[slot.cell.y] = std::max(heights[slot.cell.y], height);
		}
	}
	for (const SGridCell& slot : plan.cells)
	{
		if (slot.span.y <= 1)
			continue;
		auto start = heights.begin() + slot.cell.y;
		const auto end = start + slot.span.y;
		const float height = canvas.states[slot.element].preferred.y + Margins(canvas.definition.elements[slot.element]).y;
		const float available = std::accumulate(start, end, layout.gap * (slot.span.y - 1));
		const float extra = std::max(0.0f, height - available) / slot.span.y;
		for (; start != end; ++start)
			*start += extra;
	}
	plan.rowStarts.reserve(heights.size() + 1);
	plan.rowStarts.push_back(0.0f);
	for (float height : heights)
		plan.rowStarts.push_back(plan.rowStarts.back() + height + layout.gap);
	plan.preferred = Vec2(columnWidth * usedColumns + layout.gap * (usedColumns - 1), plan.rowStarts.back() - layout.gap);
	return plan;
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
	if (from.curve)
	{
		const Vec4& handles = *from.curve;
		const auto cubic = [](float t, float first, float second)
		{
			const float u = 1.0f - t;
			return 3.0f * u * u * t * first + 3.0f * u * t * t * second + t * t * t;
		};
		float low = 0.0f, high = 1.0f;
		for (int iteration = 0; iteration < 16; ++iteration)
		{
			const float middle = (low + high) * 0.5f;
			if (cubic(middle, handles.x, handles.z) < alpha)
				low = middle;
			else
				high = middle;
		}
		alpha = cubic((low + high) * 0.5f, handles.y, handles.w);
	}
	else switch (track.easing)
	{
	case EEasing::EaseIn: alpha *= alpha; break;
	case EEasing::EaseOut: alpha = alpha * (2.0f - alpha); break;
	case EEasing::Smooth: alpha = alpha * alpha * (3.0f - 2.0f * alpha); break;
	default: break;
	}
	return from.value + (next->value - from.value) * alpha;
}

uint32 MultiplyColor(uint32 color, float opacity)
{
	uint32 result = 0;
	for (uint32 shift = 0; shift < 32; shift += 8)
		result |= static_cast<uint32>(((color >> shift) & 0xffu) * opacity) << shift;
	return result;
}

int InteractionAnimation(const SElement& element, const SCanvas::SVisualInteraction& interaction)
{
	const auto has = [&element](EInteractionClip event)
	{
		return !element.interactionAnimations[static_cast<size_t>(event)].name.empty();
	};
	if (interaction.disabled)
		return has(EInteractionClip::Disabled) ? static_cast<int>(EInteractionClip::Disabled) : -1;
	if (interaction.pressed && has(EInteractionClip::Pressed))
		return static_cast<int>(EInteractionClip::Pressed);
	if (interaction.hovered && has(EInteractionClip::Hover))
		return static_cast<int>(EInteractionClip::Hover);
	if (interaction.focused && has(EInteractionClip::Focused))
		return static_cast<int>(EInteractionClip::Focused);
	return -1;
}

void UpdateInteractionAnimation(const SElement& element, SElementState& state, const SCanvas::SVisualInteraction& interaction, bool justShown)
{
	const int next = InteractionAnimation(element, interaction);
	if (!justShown && next == state.interactionAnimation)
		return;
	state.interactionAnimation = next;
	if (next >= 0)
	{
		const auto& animation = element.interactionAnimations[next];
		state.activeAnimation = animation.name;
		state.activeAnimationDuration = animation.duration;
		state.animationTime = 0.0;
		state.animationDirection = 1;
		state.animationFromInteraction = true;
	}
	else if (state.animationFromInteraction)
	{
		state.activeAnimation.clear();
		state.animationTime = element.animateOnShow ? 0.0 : -1.0;
		state.animationDirection = element.animateOnShow ? 1 : 0;
		state.animationFromInteraction = false;
	}
}

}

uint32 SCanvas::SVisualInteraction::Color(const SElement& element) const
{
	const uint32 normal = checked ? element.checkedColor : element.color;
	if (disabled)
		return element.disabledColor ? element.disabledColor : MultiplyColor(normal, 0.5f);
	if (pressed)
		return element.pressedColor;
	if (hovered && !checked)
		return element.hoverColor;
	return focused && element.focusedColor ? element.focusedColor : normal;
}

uint32 SCanvas::SVisualInteraction::TextColor(const SElement& element) const
{
	if (!element.disabled)
	{
		if (pressed && element.pressedTextColor)
			return *element.pressedTextColor;
		if (hovered && element.hoverTextColor)
			return *element.hoverTextColor;
		if (focused && element.focusedTextColor)
			return *element.focusedTextColor;
		if (checked && element.checkedTextColor)
			return *element.checkedTextColor;
	}
	return element.textColor;
}

uint32 InterpolateColor(uint32 start, uint32 end, float alpha)
{
	uint32 result = 0;
	for (uint32 shift = 0; shift < 32; shift += 8)
	{
		const float from = static_cast<float>((start >> shift) & 0xffu);
		const float to = static_cast<float>((end >> shift) & 0xffu);
		result |= static_cast<uint32>(from + (to - from) * alpha + 0.5f) << shift;
	}
	return result;
}

float AnimationPosition(EAnimationPlayback playback, float duration, double seconds, bool repeat)
{
	if (!repeat || playback == EAnimationPlayback::Once || seconds <= duration || duration <= 0.0f)
		return static_cast<float>(std::min(seconds, static_cast<double>(duration)));
	if (playback == EAnimationPlayback::Loop)
		return static_cast<float>(std::fmod(seconds, duration));
	const double phase = std::fmod(seconds, 2.0 * duration);
	return static_cast<float>(phase <= duration ? phase : 2.0 * duration - phase);
}

bool SRect::Contains(const Vec2& point) const
{
	const Vec2 offset = point - position;
	return offset.x >= 0 && offset.y >= 0 && offset.x < size.x && offset.y < size.y;
}

Vec2 SVisualTransform::Unmap(const Vec2& value) const
{
	if (!active)
		return value;
	const Vec2 local = value - translation;
	const double determinant = double(x.x) * y.y - double(x.y) * y.x;
	if (std::abs(determinant) < 0.00000001)
		return Vec2(FLT_MAX, FLT_MAX);
	return Vec2(float((double(local.x) * y.y - double(local.y) * y.x) / determinant),
	            float((double(x.x) * local.y - double(x.y) * local.x) / determinant));
}

SRect SVisualTransform::Bounds(const SRect& rect) const
{
	if (!active)
		return rect;
	const Vec2 corner = Map(rect.position);
	const Vec2 width = x * rect.size.x;
	const Vec2 height = y * rect.size.y;
	return { corner + Vec2(std::min(0.0f, width.x) + std::min(0.0f, height.x),
	                      std::min(0.0f, width.y) + std::min(0.0f, height.y)),
	         Vec2(std::abs(width.x) + std::abs(height.x), std::abs(width.y) + std::abs(height.y)) };
}

bool SRect::ContainsRounded(const Vec2& point, float radius) const
{
	if (!Contains(point))
		return false;
	radius = std::min(radius, std::min(size.x, size.y) * 0.5f);
	const Vec2 pointInRect = point - position;
	const Vec2 closest(clamp_tpl(pointInRect.x, radius, size.x - radius),
	                   clamp_tpl(pointInRect.y, radius, size.y - radius));
	return (pointInRect - closest).GetLengthSquared() <= radius * radius;
}

SRect SRect::Intersect(const SRect& other) const
{
	const Vec2 start(std::max(position.x, other.position.x), std::max(position.y, other.position.y));
	const Vec2 end(std::min(position.x + size.x, other.position.x + other.size.x),
	               std::min(position.y + size.y, other.position.y + other.size.y));
	return { start, NonNegative(end - start) };
}

bool SCanvas::SampleAnimationTrack(const char* element, const char* clip, const char* input, ETrackProperty property, float time, Vec4& value) const
{
	const int index = FindElement(element);
	if (index < 0 || !std::isfinite(time))
		return false;
	for (const SAnimationTrack& track : definition.elements[index].tracks)
	{
		if (track.property == property && track.animation == (clip ? clip : "") && track.input == (input ? input : ""))
		{
			value = SampleTrack(track, time);
			if (property == ETrackProperty::Color)
			{
				// Rendering interpolates premultiplied BGRA. Authoring uses straight RGBA.
				const float toStraight = value.w > 0.0f ? 255.0f / value.w : 0.0f;
				value = Vec4(value.z * toStraight, value.y * toStraight, value.x * toStraight, value.w);
			}
			return true;
		}
	}
	return false;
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

bool SCanvas::SetSafeArea(const Vec4* insets)
{
	if (insets && (!insets->IsValid() || insets->x < 0 || insets->y < 0 || insets->z < 0 || insets->w < 0
		|| insets->x + insets->z >= 1.0f || insets->y + insets->w >= 1.0f))
		return false;
	if (insets ? m_safeArea && *m_safeArea == *insets : !m_safeArea)
		return true;
	m_safeArea = insets ? std::optional<Vec4>(*insets) : std::nullopt;
	m_layoutDirty = true;
	InvalidatePaint();
	return true;
}

Vec4 SCanvas::EffectiveSafeArea(const Vec2& size) const
{
	return m_safeArea ? Vec4(m_safeArea->x * size.x, m_safeArea->y * size.y,
		m_safeArea->z * size.x, m_safeArea->w * size.y) : definition.safeArea;
}

bool SCanvas::GetAnchorGeometry(int index, SElementAnchorGeometry& geometry) const
{
	if (definition.version != 2 || !IsVisible(index) || scale <= 0.0f)
		return false;
	const SElement& element = definition.elements[index];
	const int parent = element.layoutParent;
	const SLayout& layout = parent >= 0 ? definition.elements[parent].layout : definition.layout;
	if (layout.mode != ELayout::Absolute)
		return false;
	const SRect root{ Vec2(ZERO), definition.scaleMode == EScaleMode::Fit ? definition.size : clientSize / scale };
	const SRect bounds = Inset(Inset(parent >= 0 ? states[parent].bounds : Inset(root, EffectiveSafeArea(root.size)), layout.padding),
	                           element.margin);
	const Vec2 offset = parent >= 0 ? states[parent].transformOrigin : Vec2(ZERO);
	const float parentScale = scale * (parent >= 0 ? states[parent].transformScale : 1.0f);
	const Vec2 start = origin + offset * scale + bounds.position * parentScale;
	geometry.parentSize = bounds.size * parentScale;
	geometry.minimum = start + Vec2(geometry.parentSize.x * element.anchorMin.x, geometry.parentSize.y * element.anchorMin.y);
	geometry.maximum = start + Vec2(geometry.parentSize.x * element.anchorMax.x, geometry.parentSize.y * element.anchorMax.y);
	return geometry.parentSize.x > 0.0f && geometry.parentSize.y > 0.0f;
}

void SCanvas::UpdateLayout()
{
	if (!m_layoutDirty)
	{
		if (m_scrolledContainers.empty())
			return;
		std::sort(m_scrolledContainers.begin(), m_scrolledContainers.end());
		int visitedEnd = 0;
		for (int index : m_scrolledContainers)
		{
			if (index < visitedEnd || !ParticipatesInLayout(index))
				continue;
			const SElement& element = definition.elements[index];
			const SElementState& state = states[index];
			Arrange(index, element.layout, state.bounds, state.clip);
			visitedEnd = element.subtreeEnd;
		}
		m_scrolledContainers.clear();
		++layoutPasses;
		UpdateGroupBounds();
		UpdateVisuals(0);
		return;
	}
	m_layoutDirty = false;
	m_scrolledContainers.clear();
	const int count = static_cast<int>(states.size());
	for (int i = 0; i < count; ++i)
		ResolveNodeVisibility(i);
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
		if (ParticipatesInLayout(i))
			states[i].preferred = Measure(i);
	const SRect root{ Vec2(ZERO), definition.scaleMode == EScaleMode::Fit ? definition.size : viewport.size };
	const SRect safe = Inset(root, EffectiveSafeArea(root.size));
	m_rootClip = viewport.Intersect(safe);
	if (definition.layout.clip || definition.layout.mode == ELayout::Scroll)
		m_rootClip = m_rootClip.Intersect(Inset(safe, definition.layout.padding));
	Arrange(-1, definition.layout, safe, m_rootClip);
	UpdateGroupBounds();
	UpdateVisuals(0);
}

void SCanvas::UpdateGroupBounds()
{
	for (auto group = definition.layoutGroups.rbegin(); group != definition.layoutGroups.rend(); ++group)
	{
		SElementState& state = states[*group];
		state.bounds = {};
		bool first = true;
		for (int i = *group + 1; i < definition.elements[*group].subtreeEnd; i = definition.elements[i].subtreeEnd)
		{
			if (!ParticipatesInLayout(i))
				continue;
			const SElementState& item = states[i];
			const SRect child{ item.layoutOffset + item.bounds.position * item.layoutScale, item.bounds.size * item.layoutScale };
			if (first)
				state.bounds = child;
			else
			{
				const Vec2 start = state.bounds.position;
				const Vec2 end = start + state.bounds.size;
				const Vec2 childEnd = child.position + child.size;
				state.bounds.position = Vec2(std::min(start.x, child.position.x), std::min(start.y, child.position.y));
				state.bounds.size = Vec2(std::max(end.x, childEnd.x), std::max(end.y, childEnd.y)) - state.bounds.position;
			}
			state.clip = states[i].clip;
			first = false;
		}
	}
}

void SCanvas::SetMeasuredContent(int index, const Vec2& size)
{
	SElementState& state = states[index];
	if (state.measuredContent != size)
	{
		state.measuredContent = size;
		m_layoutDirty = true;
	}
}

void SCanvas::ResolveNodeVisibility(int index)
{
	const SElement& item = definition.elements[index];
	SElementState& state = states[index];
	const SElementState* parent = item.parent >= 0 ? &states[item.parent] : nullptr;
	const SNodeVisibility previous = state.visibility;
	ENodeVisibility local = state.visibilityOverride != ENodeVisibility::Inherit ? state.visibilityOverride : item.visibility;
	if (local == ENodeVisibility::Inherit)
		local = item.startsHidden && item.group.empty() ? ENodeVisibility::Collapsed : ENodeVisibility::Visible;
	const int source = item.visibilitySourceIndex;
	const int sourceValue = source < 0 ? item.visibilityChoiceIndex
		: definition.elements[source].type == EElementType::ToggleButton ? int(states[source].checked) : states[source].selected;

	state.visibility = { local, local == ENodeVisibility::Visible ? EVisibilityCause::None : EVisibilityCause::Node, false };
	if (state.previewVisibility != ENodeVisibility::Inherit)
		state.visibility = { state.previewVisibility, EVisibilityCause::Preview, false };
	else if (local != ENodeVisibility::Collapsed && !IsGroupVisible(item))
		state.visibility = { ENodeVisibility::Collapsed, EVisibilityCause::Group, false };
	else if (local != ENodeVisibility::Collapsed && sourceValue != item.visibilityChoiceIndex)
		state.visibility = { ENodeVisibility::Collapsed, EVisibilityCause::Condition, false };

	if (parent && (parent->visibility.effective == ENodeVisibility::Collapsed
	               || (parent->visibility.effective == ENodeVisibility::Hidden && state.visibility.effective == ENodeVisibility::Visible)))
		state.visibility = { parent->visibility.effective, EVisibilityCause::Parent, false };
	if (item.contextOnly && state.visibility.effective == ENodeVisibility::Visible)
		state.visibility = { ENodeVisibility::Collapsed, EVisibilityCause::Popup, false };

	state.hitTestChildren = item.hitTest != ENodeHitTest::None && (!parent || parent->hitTestChildren);
	state.visibility.hitTestable = IsVisible(index) && state.hitTestChildren && item.hitTest == ENodeHitTest::SelfAndChildren;
	if (state.visibility.effective != previous.effective || state.visibility.cause != previous.cause
	    || state.visibility.hitTestable != previous.hitTestable)
		++visibilityRevision;
}

void SCanvas::UpdateVisuals(float dt)
{
	UpdateAnimationCues(dt);
	if (m_playback == ECanvasPlaybackState::Playing)
	{
		m_playhead += dt;
		if (!PreviewAnimationLoops() && m_playhead >= PreviewAnimationDuration())
		{
			m_playhead = PreviewAnimationDuration();
			m_playback = ECanvasPlaybackState::Paused;
		}
	}
	for (size_t i = 0; i < states.size(); ++i)
	{
		SElementState& state = states[i];
		const SElement& element = definition.elements[i];
		const bool fadeOnHide = element.fadeOut > 0.0f && !reduceMotion && m_playback == ECanvasPlaybackState::Live;
		if (!IsVisible(static_cast<int>(i)))
		{
			// Retain the last rendered bounds while the image fades out.
			if (fadeOnHide && state.visibilityOpacity > 0.0f)
			{
				const float opacity = std::max(0.0f, state.visibilityOpacity - dt / element.fadeOut);
				state.opacity *= opacity / state.visibilityOpacity;
				state.visibilityOpacity = opacity;
			}
			else
			{
				state.opacity = 0.0f;
				state.visibilityOpacity = 0.0f;
			}
			state.wasVisible = false;
			state.visibleTime = 0.0f;
			continue;
		}
		const bool justShown = !state.wasVisible;
		const SVisualInteraction interaction = VisualInteraction(static_cast<int>(i));
		if (m_playback == ECanvasPlaybackState::Live)
			UpdateInteractionAnimation(element, state, interaction, justShown);
		if (justShown && element.animateOnShow && state.activeAnimation.empty())
		{
			state.animationTime = 0.0f;
			state.animationDirection = 1;
		}
		state.wasVisible = true;
		state.visibleTime += dt;
		const bool repeat = element.playback != EAnimationPlayback::Once;
		const bool live = m_playback == ECanvasPlaybackState::Live;
		const string& active = live ? state.activeAnimation : m_previewAnimation;
		const float duration = active.empty() ? element.animationDuration : live ? state.activeAnimationDuration : m_namedPreviewDuration;
		if (state.animationDirection && m_playback == ECanvasPlaybackState::Live)
		{
			if (reduceMotion)
				state.animationTime = state.animationDirection > 0 && !repeat ? duration : 0.0;
			else if (repeat && state.animationDirection > 0)
				state.animationTime += dt;
			else
				state.animationTime = clamp_tpl(state.animationTime + dt * state.animationDirection, 0.0, static_cast<double>(duration));
			if ((state.animationDirection > 0 && !repeat && state.animationTime >= duration)
			    || (state.animationDirection < 0 && state.animationTime <= 0.0))
				state.animationDirection = 0;
		}
		const uint32 targetColor = interaction.Color(element);
		const uint32 targetTextColor = (element.stateSourceIndex >= 0
			? VisualInteraction(element.stateSourceIndex) : interaction).TextColor(element);
		if (justShown || reduceMotion || element.stateDuration <= 0.0f)
		{
			state.stateColor = state.stateColorFrom = state.stateColorTarget = targetColor;
			state.stateTextColor = state.stateTextColorFrom = state.stateTextColorTarget = targetTextColor;
		}
		else
		{
			if (targetColor != state.stateColorTarget || targetTextColor != state.stateTextColorTarget)
			{
				state.stateColorFrom = state.stateColor;
				state.stateColorTarget = targetColor;
				state.stateTextColorFrom = state.stateTextColor;
				state.stateTextColorTarget = targetTextColor;
				state.stateElapsed = 0.0f;
			}
			state.stateElapsed = std::min(state.stateElapsed + dt, element.stateDuration);
			const float t = state.stateElapsed / element.stateDuration;
			const float blend = t * t * (3.0f - 2.0f * t);
			state.stateColor = InterpolateColor(state.stateColorFrom, targetColor, blend);
			state.stateTextColor = InterpolateColor(state.stateTextColorFrom, targetTextColor, blend);
		}
		if (element.fadeIn <= 0.0f || reduceMotion)
			state.visibilityOpacity = 1.0f;
		else if (fadeOnHide)
			state.visibilityOpacity = std::min(1.0f, state.visibilityOpacity + dt / element.fadeIn);
		else
		{
			const float fadeTime = m_playback == ECanvasPlaybackState::Live ? state.visibleTime
				: static_cast<float>(std::min(m_playhead, static_cast<double>(element.fadeIn)));
			state.visibilityOpacity = std::min(1.0f, fadeTime / element.fadeIn);
		}
		state.opacity = state.presentation.opacity * state.visibilityOpacity;
		state.hasAnimationColor = false;
		Vec2 offset = state.presentation.offset;
		Vec2 scaleXY(1, 1);
		float rotation = 0.0f;
		float scaleFactor = state.presentation.scale;
		const double animationTime = m_playback == ECanvasPlaybackState::Live ? state.animationTime : m_playhead;
		const bool loopTrack = active.empty() || live;
		for (const SAnimationTrack& track : element.tracks)
		{
			if (track.inputIndex < 0 && (animationTime < 0.0 || track.animation != active))
				continue;
			const float time = track.inputIndex >= 0 ? m_animationInputs[track.inputIndex]
				: reduceMotion ? (repeat ? 0.0f : duration)
				: AnimationPosition(element.playback, duration, animationTime, loopTrack && (!live || state.animationDirection > 0));
			const Vec4 value = SampleTrack(track, time);
			switch (track.property)
			{
			case ETrackProperty::Opacity: state.opacity *= value.x; break;
			case ETrackProperty::Offset: offset += Vec2(value.x, value.y); break;
			case ETrackProperty::Scale: scaleFactor *= value.x; break;
			case ETrackProperty::Rotation: rotation += value.x; break;
			case ETrackProperty::ScaleXY:
				scaleXY.x *= value.x;
				scaleXY.y *= value.y;
				break;
			case ETrackProperty::Color:
				state.hasAnimationColor = true;
				state.animationColor = static_cast<uint32>(value.x) | (static_cast<uint32>(value.y) << 8)
					| (static_cast<uint32>(value.z) << 16) | (static_cast<uint32>(value.w) << 24);
				break;
			}
		}
		const Vec2 pivot = state.bounds.position + state.bounds.size * 0.5f;
		state.transformOrigin = state.layoutOffset + (offset + pivot * (1.0f - scaleFactor)) * state.layoutScale;
		state.transformScale = scaleFactor * state.layoutScale;
		state.visualClip = m_rootClip;
		state.geometryTransform = {};
		if (element.parent >= 0)
		{
			const SElementState& parent = states[element.parent];
			state.transformOrigin = parent.transformOrigin + state.transformOrigin * parent.transformScale;
			state.transformScale *= parent.transformScale;
			state.opacity *= parent.opacity;
			state.visualClip = parent.childClip;
			state.geometryTransform = parent.geometryTransform;
		}
		const Vec2 size = state.presentation.size.IsZero() ? state.bounds.size : state.presentation.size;
		state.visualBounds = { state.transformOrigin + state.bounds.position * state.transformScale,
		                       size * state.transformScale };
		if (rotation != 0.0f || scaleXY.x != 1.0f || scaleXY.y != 1.0f)
		{
			const float angle = DEG2RAD(rotation);
			const float cosine = std::cos(angle);
			const float sine = std::sin(angle);
			const Vec2 x = Vec2(cosine, sine) * scaleXY.x;
			const Vec2 y = Vec2(-sine, cosine) * scaleXY.y;
			const Vec2 center = state.visualBounds.position + state.visualBounds.size * 0.5f;
			const SVisualTransform parent = state.geometryTransform;
			state.geometryTransform = { parent.Vector(x), parent.Vector(y),
				parent.Map(center - x * center.x - y * center.y), true };
		}
		state.childClip = state.visualClip;
		if (element.mask != EMaskShape::None)
			state.childClip = state.childClip.Intersect(state.geometryTransform.Bounds(state.visualBounds));
		if (element.layout.clip || element.layout.mode == ELayout::Scroll)
			state.childClip = state.childClip.Intersect(state.geometryTransform.Bounds(Inset(state.visualBounds,
				element.layout.padding * state.transformScale)));
	}
}

Vec2 SCanvas::Measure(int index) const
{
	const SElement& item = definition.elements[index];
	const SLayout& layout = item.layout;
	const bool horizontal = layout.mode == ELayout::Horizontal;
	const bool vertical = layout.mode == ELayout::Vertical || layout.mode == ELayout::Scroll;
	const bool wrap = layout.mode == ELayout::Wrap;
	Vec2 preferred = states[index].measuredContent;
	float rowHeight = 0.0f;
	float rowWidth = 0.0f;
	const float wrapWidth = std::max(0.0f, (item.size.x > 0.0f ? item.size.x : item.maximum.x)
		- layout.padding.x - layout.padding.z);
	int children = 0;
	for (int child = definition.LayoutItem(index + 1, item.subtreeEnd); layout.mode != ELayout::Grid && child < item.subtreeEnd;
	     child = definition.LayoutItem(definition.elements[child].subtreeEnd, item.subtreeEnd))
	{
		if (!ParticipatesInLayout(child))
			continue;
		const Vec2 size = states[child].preferred + Margins(definition.elements[child]);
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
		else if (wrap)
		{
			if (rowWidth > 0.0f && rowWidth + layout.gap + size.x > wrapWidth)
			{
				preferred.x = std::max(preferred.x, rowWidth);
				preferred.y += rowHeight + layout.gap;
				rowWidth = rowHeight = 0.0f;
			}
			rowWidth += (rowWidth > 0.0f ? layout.gap : 0.0f) + size.x;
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
	if (layout.mode == ELayout::Grid)
	{
		const SGridPlan grid = PlanGrid(*this, index + 1, item.subtreeEnd, layout);
		if (!grid.cells.empty())
		{
			preferred.x = grid.preferred.x;
			preferred.y += grid.preferred.y;
		}
	}
	if (wrap)
	{
		preferred.x = std::max(preferred.x, rowWidth);
		preferred.y += rowHeight;
	}
	if (layout.mode == ELayout::ScaleToFit)
		preferred = layout.referenceSize;
	preferred += Vec2(layout.padding.x + layout.padding.z, layout.padding.y + layout.padding.w);
	if (item.size.x > 0 && (!item.fitContent || preferred.x <= 0)) preferred.x = item.size.x;
	if (item.size.y > 0 && (!item.fitContent || preferred.y <= 0)) preferred.y = item.size.y;
	return ClampSize(preferred, item);
}

void SCanvas::Arrange(int parent, const SLayout& layout, const SRect& bounds, const SRect& clip)
{
	const int first = parent + 1;
	const int end = parent < 0 ? static_cast<int>(states.size()) : definition.elements[parent].subtreeEnd;
	const SRect area = Inset(bounds, layout.padding);
	const bool scaleToFit = layout.mode == ELayout::ScaleToFit;
	const SRect reference{ area.position, scaleToFit ? layout.referenceSize : area.size };
	const float fit = scaleToFit ? std::min(area.size.x / reference.size.x, area.size.y / reference.size.y) : 1.0f;
	const Vec2 fitOffset = area.position * (1.0f - fit) + (area.size - reference.size * fit) * 0.5f;
	const bool scroll = layout.mode == ELayout::Scroll;
	const bool horizontal = layout.mode == ELayout::Horizontal;
	const bool vertical = layout.mode == ELayout::Vertical || scroll;
	const bool linear = horizontal || vertical;
	const bool grid = layout.mode == ELayout::Grid;
	const bool wrap = layout.mode == ELayout::Wrap;
	const SRect childClip = layout.clip || scroll ? area.Intersect(clip) : clip;
	float spare = 0.0f;
	float weight = 0.0f;
	float occupied = 0.0f;
	int count = 0;
	if (linear)
	{
		for (int i = definition.LayoutItem(first, end); i < end; i = definition.LayoutItem(definition.elements[i].subtreeEnd, end))
		{
			if (!ParticipatesInLayout(i))
				continue;
			const Vec2 size = states[i].preferred + Margins(definition.elements[i]);
			occupied += (horizontal ? size.x : size.y) + (count ? layout.gap : 0.0f);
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
	const SGridPlan gridPlan = grid ? PlanGrid(*this, first, end, layout) : SGridPlan{};
	size_t nextGridCell = 0;
	float rowHeight = 0.0f;
	float rowWidth = 0.0f;
	for (int i = definition.LayoutItem(first, end); i < end; i = definition.LayoutItem(definition.elements[i].subtreeEnd, end))
	{
		SElementState& state = states[i];
		if (!ParticipatesInLayout(i))
			continue;
		const SElement& item = definition.elements[i];
		const Vec2 margin = Margins(item);
		state.layoutScale = fit;
		state.layoutOffset = fitOffset;
		if (linear)
		{
			const float expansion = !scroll && weight > 0 ? spare * item.flex / weight : 0.0f;
			if (horizontal)
			{
				const float width = ClampSize(Vec2(state.preferred.x + expansion, state.preferred.y), item).x;
				const SRect slot{ area.position + Vec2(offset, 0), Vec2(0, area.size.y) };
				state.bounds = Anchored(slot, item, Vec2(width, state.preferred.y));
				offset += state.bounds.size.x + margin.x + layout.gap;
			}
			else
			{
				const float height = ClampSize(Vec2(state.preferred.x, state.preferred.y + expansion), item).y;
				const SRect slot{ area.position + Vec2(0, offset), Vec2(area.size.x, 0) };
				state.bounds = Anchored(slot, item, Vec2(state.preferred.x, height));
				offset += state.bounds.size.y + margin.y + layout.gap;
			}
		}
		else if (grid)
		{
			const SGridCell& slot = gridPlan.cells[nextGridCell++];
			const float top = gridPlan.rowStarts[slot.cell.y];
			const SRect cell{ area.position + Vec2(slot.cell.x * (cellWidth + layout.gap), top),
				Vec2(slot.span.x * (cellWidth + layout.gap) - layout.gap,
				     gridPlan.rowStarts[slot.cell.y + slot.span.y] - top - layout.gap) };
			state.bounds = Anchored(cell, item, state.preferred, true);
		}
		else if (wrap)
		{
			const float width = std::min(state.preferred.x, std::max(0.0f, area.size.x - margin.x));
			if (rowWidth > 0.0f && rowWidth + layout.gap + width + margin.x > area.size.x)
			{
				offset += rowHeight + layout.gap;
				rowWidth = rowHeight = 0.0f;
			}
			if (rowWidth > 0.0f)
				rowWidth += layout.gap;
			const SRect slot{ area.position + Vec2(rowWidth, offset), Vec2(ZERO) };
			state.bounds = Anchored(slot, item, Vec2(width, state.preferred.y));
			rowWidth += state.bounds.size.x + margin.x;
			rowHeight = std::max(rowHeight, state.bounds.size.y + margin.y);
		}
		else
		{
			Vec2 preferred = state.preferred;
			if (layout.mode == ELayout::Overlay)
			{
				if (item.size.x == 0 && item.anchorMin.x == item.anchorMax.x) preferred.x = std::max(0.0f, area.size.x - margin.x);
				if (item.size.y == 0 && item.anchorMin.y == item.anchorMax.y) preferred.y = std::max(0.0f, area.size.y - margin.y);
			}
			state.bounds = Anchored(reference, item, preferred);
		}
		state.clip = childClip;
		if (item.subtreeEnd > i + 1)
			Arrange(i, item.layout, state.bounds, childClip);
	}
}
}
