#include "TweenManager.h"

#include "../Controls/GImage.h"
#include "../Controls/GLoader.h"
#include "../Controls/GMovieClip.h"
#include "../Controls/GObject.h"
#include "../Controls/GTextField.h"
#include "../Foundation/UIContext.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace Cry::FairyGUI
{
namespace
{
float Lerp(float start, float end, float amount)
{
	return start + (end - start) * amount;
}
}

uint32_t CTweenManager::NextGeneration(uint32_t generation)
{
	++generation;
	return generation == 0 ? 1 : generation;
}

STweenHandle CTweenManager::Add(FTweenSpec spec)
{
	spec.duration = std::max(0.0f, spec.duration);
	spec.delay = std::max(0.0f, spec.delay);
	for (size_t index = 0; index < m_slots.size(); ++index)
	{
		if (!m_slots[index].active)
		{
			FSlot& slot = m_slots[index];
			slot.spec = std::move(spec);
			slot.elapsed = 0.0f;
			slot.active = true;
			slot.started = false;
			return { static_cast<uint32_t>(index), slot.generation };
		}
	}
	FSlot slot;
	slot.spec = std::move(spec);
	slot.active = true;
	m_slots.push_back(std::move(slot));
	return { static_cast<uint32_t>(m_slots.size() - 1), m_slots.back().generation };
}

bool CTweenManager::Resolve(STweenHandle handle, size_t& outIndex) const
{
	if (!handle.IsValid() || handle.index >= m_slots.size()) return false;
	const FSlot& slot = m_slots[handle.index];
	if (!slot.active || slot.generation != handle.generation) return false;
	outIndex = handle.index;
	return true;
}

bool CTweenManager::IsActive(STweenHandle handle) const
{
	size_t index = 0;
	return Resolve(handle, index);
}

FTweenValue CTweenManager::ValueAt(const FSlot& slot, bool forceComplete) const
{
	if (forceComplete)
	{
		return slot.spec.yoyo && slot.spec.repeat > 0 && (slot.spec.repeat & 1) != 0
			? slot.spec.from : slot.spec.to;
	}
	float local = std::max(0.0f, slot.elapsed - slot.spec.delay);
	int32_t round = 0;
	float normalized = 1.0f;
	if (slot.spec.duration > 0.0f)
	{
		round = static_cast<int32_t>(std::floor(local / slot.spec.duration));
		if (slot.spec.repeat >= 0 && round > slot.spec.repeat)
		{
			round = slot.spec.repeat;
			normalized = 1.0f;
		}
		else
		{
			local -= static_cast<float>(round) * slot.spec.duration;
			normalized = std::min(local / slot.spec.duration, 1.0f);
		}
	}
	if (slot.spec.yoyo && (round & 1) != 0) normalized = 1.0f - normalized;
	const float eased = EvaluateEase(slot.spec.ease, normalized,
		slot.spec.easeOvershootOrAmplitude, slot.spec.easePeriod);
	FTweenValue value = {
		Lerp(slot.spec.from.x, slot.spec.to.x, eased),
		Lerp(slot.spec.from.y, slot.spec.to.y, eased),
		Lerp(slot.spec.from.z, slot.spec.to.z, eased),
		Lerp(slot.spec.from.w, slot.spec.to.w, eased)
	};
	if (slot.spec.snapping)
	{
		value.x = std::round(value.x);
		value.y = std::round(value.y);
		value.z = std::round(value.z);
		value.w = std::round(value.w);
	}
	return value;
}

bool CTweenManager::Apply(FSlot& slot, STweenHandle handle, const FTweenValue& value)
{
	CGObject* pTarget = m_context.Objects().ResolveAs<CGObject>(slot.spec.target);
	if (slot.spec.property != ETweenProperty::None && pTarget == nullptr) return false;
	if (pTarget != nullptr)
	{
		pTarget->BeginGearApply();
		switch (slot.spec.property)
		{
		case ETweenProperty::XY: pTarget->SetPosition(value.x, value.y); break;
		case ETweenProperty::Size: pTarget->SetSize(value.x, value.y); break;
		case ETweenProperty::Scale: pTarget->SetScale(value.x, value.y); break;
		case ETweenProperty::Pivot: pTarget->SetPivot(value.x, value.y, false); break;
		case ETweenProperty::Skew: pTarget->SetSkew(value.x, value.y); break;
		case ETweenProperty::Alpha: pTarget->SetAlpha(value.x); break;
		case ETweenProperty::Rotation: pTarget->SetRotation(value.x); break;
		case ETweenProperty::Color:
			if (CGImage* pImage = dynamic_cast<CGImage*>(pTarget))
				pImage->SetColor({ value.x, value.y, value.z, value.w });
			else if (CGLoader* pLoader = dynamic_cast<CGLoader*>(pTarget))
				pLoader->SetColor({ value.x, value.y, value.z, value.w });
			else if (CGMovieClip* pMovie = dynamic_cast<CGMovieClip*>(pTarget))
				pMovie->SetColor({ value.x, value.y, value.z, value.w });
			else if (CGTextField* pText = dynamic_cast<CGTextField*>(pTarget))
				pText->SetColor({ value.x, value.y, value.z, value.w });
			break;
		default: break;
		}
		pTarget->EndGearApply();
	}
	const auto callback = slot.spec.onUpdate;
	if (callback) callback(handle, value);
	return true;
}

void CTweenManager::Complete(size_t index, bool invokeCallback)
{
	if (index >= m_slots.size() || !m_slots[index].active) return;
	FSlot& slot = m_slots[index];
	const STweenHandle handle{ static_cast<uint32_t>(index), slot.generation };
	std::function<void(STweenHandle)> callback = invokeCallback ? slot.spec.onComplete : nullptr;
	slot.active = false;
	slot.started = false;
	slot.generation = NextGeneration(slot.generation);
	slot.spec = {};
	if (callback) callback(handle);
}

bool CTweenManager::Kill(STweenHandle handle, bool complete)
{
	size_t index = 0;
	if (!Resolve(handle, index)) return false;
	if (complete)
	{
		FTweenValue value = ValueAt(m_slots[index], true);
		if (!Apply(m_slots[index], handle, value))
		{
			Complete(index, false);
			return true;
		}
	}
	Complete(index, complete);
	return true;
}

void CTweenManager::KillTarget(SFairyGuiObjectHandle target, ETweenProperty property, bool complete)
{
	std::vector<STweenHandle> handles;
	for (size_t index = 0; index < m_slots.size(); ++index)
	{
		const FSlot& slot = m_slots[index];
		if (slot.active && slot.spec.target == target
			&& (property == ETweenProperty::None || slot.spec.property == property))
			handles.push_back({ static_cast<uint32_t>(index), slot.generation });
	}
	for (STweenHandle handle : handles) Kill(handle, complete);
}

void CTweenManager::Update(float deltaTime)
{
	if (deltaTime <= 0.0f) return;
	m_updating = true;
	const size_t count = m_slots.size();
	for (size_t index = 0; index < count; ++index)
	{
		if (index >= m_slots.size() || !m_slots[index].active) continue;
		FSlot& slot = m_slots[index];
		const STweenHandle handle{ static_cast<uint32_t>(index), slot.generation };
		slot.elapsed += deltaTime;
		if (slot.elapsed < slot.spec.delay) continue;
		if (!slot.started)
		{
			slot.started = true;
			auto callback = slot.spec.onStart;
			if (callback) callback(handle);
			if (!IsActive(handle)) continue;
		}
		FSlot& current = m_slots[index];
		const float totalDuration = current.spec.repeat < 0 ? -1.0f
			: current.spec.delay + current.spec.duration * static_cast<float>(current.spec.repeat + 1);
		const bool ended = current.spec.duration <= 0.0f
			|| (totalDuration >= 0.0f && current.elapsed >= totalDuration);
		const FTweenValue value = ValueAt(current, ended);
		if (!Apply(current, handle, value))
		{
			Complete(index, false);
			continue;
		}
		if (IsActive(handle) && ended) Complete(index, true);
	}
	m_updating = false;
}

void CTweenManager::Clear()
{
	for (FSlot& slot : m_slots)
	{
		if (slot.active) slot.generation = NextGeneration(slot.generation);
		slot.active = false;
		slot.started = false;
		slot.spec = {};
	}
}

size_t CTweenManager::ActiveCount() const
{
	return static_cast<size_t>(std::count_if(m_slots.begin(), m_slots.end(),
		[](const FSlot& slot) { return slot.active; }));
}
}
