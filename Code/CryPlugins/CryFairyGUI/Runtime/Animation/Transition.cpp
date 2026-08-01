#include "Transition.h"

#include <limits>

#include "TransitionManager.h"
#include "../Controls/GComponent.h"
#include "../Controls/GImage.h"
#include "../Controls/GLoader.h"
#include "../Controls/GMovieClip.h"
#include "../Controls/GTextField.h"
#include "../Foundation/UIContext.h"

#include <algorithm>
#include <cmath>

namespace Cry::FairyGUI
{
namespace
{
Format::FFuiError TransitionError(const Format::CByteBuffer& buffer, const char* message)
{
	return Format::MakeFuiError(Format::EFuiErrorCode::MalformedRecord,
		buffer.AbsoluteOffset(), message);
}

Format::FFuiError UnsupportedTransitionError(const Format::CByteBuffer& buffer, const char* message)
{
	return Format::MakeFuiError(Format::EFuiErrorCode::UnsupportedItemType,
		buffer.AbsoluteOffset(), message);
}

bool SupportsTween(ETransitionActionType type)
{
	return type == ETransitionActionType::XY || type == ETransitionActionType::Size
		|| type == ETransitionActionType::Scale || type == ETransitionActionType::Pivot
		|| type == ETransitionActionType::Alpha || type == ETransitionActionType::Rotation
		|| type == ETransitionActionType::Color || type == ETransitionActionType::ColorFilter
		|| type == ETransitionActionType::Skew;
}

bool SupportsMotionPath(ETransitionActionType type)
{
	return type == ETransitionActionType::XY || type == ETransitionActionType::Size
		|| type == ETransitionActionType::Scale || type == ETransitionActionType::Skew;
}

FColor DecodeColor(uint32_t color)
{
	return { ((color >> 24) & 0xffu) / 255.0f,
		((color >> 16) & 0xffu) / 255.0f,
		((color >> 8) & 0xffu) / 255.0f,
		(color & 0xffu) / 255.0f };
}

FTweenValue ColorValue(uint32_t color)
{
	const FColor decoded = DecodeColor(color);
	return { decoded.r, decoded.g, decoded.b, decoded.a };
}
}

CTransition::CTransition(CGComponent& owner)
	: m_owner(owner)
{
}

CTransition::~CTransition()
{
	StopAll();
}

Format::TResult<void> CTransition::DecodeValue(Format::CByteBuffer& buffer,
	ETransitionActionType type, FValue& value, int32_t packageVersion)
{
	if (type == ETransitionActionType::XY || type == ETransitionActionType::Size
		|| type == ETransitionActionType::Pivot || type == ETransitionActionType::Skew)
	{
		auto first = buffer.ReadBool();
		auto second = buffer.ReadBool();
		auto x = buffer.ReadF32();
		auto y = buffer.ReadF32();
		if (!first || !second || !x || !y)
			return Format::TResult<void>::Failure(TransitionError(buffer, "transition vector value is truncated"));
		value.first = first.Value();
		value.second = second.Value();
		value.x = x.Value();
		value.y = y.Value();
		if (packageVersion >= 2 && type == ETransitionActionType::XY)
		{
			auto percent = buffer.ReadBool();
			if (!percent) return Format::TResult<void>::Failure(percent.Error());
			value.percent = percent.Value();
		}
	}
	else if (type == ETransitionActionType::Alpha || type == ETransitionActionType::Rotation)
	{
		auto scalar = buffer.ReadF32();
		if (!scalar) return Format::TResult<void>::Failure(scalar.Error());
		value.x = scalar.Value();
	}
	else if (type == ETransitionActionType::Scale)
	{
		auto x = buffer.ReadF32();
		auto y = buffer.ReadF32();
		if (!x || !y) return Format::TResult<void>::Failure(!x ? x.Error() : y.Error());
		value.x = x.Value();
		value.y = y.Value();
	}
	else if (type == ETransitionActionType::Color)
	{
		auto color = buffer.ReadU32();
		if (!color) return Format::TResult<void>::Failure(color.Error());
		value.color = color.Value();
	}
	else if (type == ETransitionActionType::Animation)
	{
		auto playing = buffer.ReadBool();
		auto frame = buffer.ReadI32();
		if (!playing || !frame) return Format::TResult<void>::Failure(!playing ? playing.Error() : frame.Error());
		value.first = playing.Value();
		value.integer = frame.Value();
	}
	else if (type == ETransitionActionType::Visible)
	{
		auto visible = buffer.ReadBool();
		if (!visible) return Format::TResult<void>::Failure(visible.Error());
		value.first = visible.Value();
	}
	else if (type == ETransitionActionType::Sound)
	{
		auto sound = buffer.ReadStringRef();
		auto volume = buffer.ReadF32();
		if (!sound || !volume) return Format::TResult<void>::Failure(!sound ? sound.Error() : volume.Error());
		value.text = sound.TakeValue();
		value.x = volume.Value();
	}
	else if (type == ETransitionActionType::Transition)
	{
		auto name = buffer.ReadStringRef();
		auto playTimes = buffer.ReadI32();
		if (!name || !playTimes) return Format::TResult<void>::Failure(!name ? name.Error() : playTimes.Error());
		value.text = name.TakeValue();
		value.integer = playTimes.Value();
	}
	else if (type == ETransitionActionType::Shake)
	{
		auto amplitude = buffer.ReadF32();
		auto duration = buffer.ReadF32();
		if (!amplitude || !duration) return Format::TResult<void>::Failure(!amplitude ? amplitude.Error() : duration.Error());
		value.x = amplitude.Value();
		value.y = duration.Value();
	}
	else if (type == ETransitionActionType::ColorFilter)
	{
		auto x = buffer.ReadF32();
		auto y = buffer.ReadF32();
		auto z = buffer.ReadF32();
		auto w = buffer.ReadF32();
		if (!x || !y || !z || !w)
			return Format::TResult<void>::Failure(TransitionError(buffer, "transition color filter is truncated"));
		value.x = x.Value(); value.y = y.Value(); value.z = z.Value(); value.w = w.Value();
	}
	else if (type == ETransitionActionType::Text || type == ETransitionActionType::Icon)
	{
		auto text = buffer.ReadStringRef();
		if (!text) return Format::TResult<void>::Failure(text.Error());
		value.text = text.TakeValue();
	}
	return Format::TResult<void>::Success();
}

Format::TResult<void> CTransition::Setup(const Format::FBufferView& data,
	const Format::FPackageData& packageData)
{
	Format::CByteBuffer buffer(data);
	buffer.SetVersion(packageData.header.version);
	buffer.SetStringTable(&packageData.stringTable);
	auto name = buffer.ReadStringRef();
	auto options = buffer.ReadI32();
	auto autoPlay = buffer.ReadBool();
	auto autoPlayTimes = buffer.ReadI32();
	auto autoPlayDelay = buffer.ReadF32();
	auto count = buffer.ReadI16();
	if (!name || !options || !autoPlay || !autoPlayTimes || !autoPlayDelay || !count
		|| count.Value() < 0)
	{
		return Format::TResult<void>::Failure(TransitionError(buffer,
			"transition header or item count is invalid"));
	}
	m_name = name.TakeValue();
	m_options = options.Value();
	m_autoPlay = autoPlay.Value();
	m_autoPlayTimes = autoPlayTimes.Value();
	m_autoPlayDelay = autoPlayDelay.Value();
	m_items.clear();
	m_items.reserve(static_cast<size_t>(count.Value()));
	m_totalDuration = 0.0f;
	m_hasInfiniteTween = false;
	for (int32_t index = 0; index < count.Value(); ++index)
	{
		auto dataLength = buffer.ReadU16();
		if (!dataLength || dataLength.Value() > buffer.Remaining())
			return Format::TResult<void>::Failure(TransitionError(buffer, "transition item exceeds its record"));
		auto recordView = buffer.ReadView(dataLength.Value());
		if (!recordView) return Format::TResult<void>::Failure(recordView.Error());
		Format::CByteBuffer record(recordView.Value());
		record.SetVersion(packageData.header.version);
		record.SetStringTable(&packageData.stringTable);
		auto block = record.SeekBlock(0, 0);
		if (!block || !block.Value())
			return Format::TResult<void>::Failure(TransitionError(record, "transition item block 0 is missing"));
		auto type = record.ReadU8();
		auto time = record.ReadF32();
		auto targetIndex = record.ReadI16();
		auto label = record.ReadStringRef();
		auto hasTween = record.ReadBool();
		if (!type || type.Value() > static_cast<uint8_t>(ETransitionActionType::Icon)
			|| !time || !targetIndex || !label || !hasTween)
			return Format::TResult<void>::Failure(TransitionError(record, "transition item block 0 is invalid"));
		FItem item;
		item.type = static_cast<ETransitionActionType>(type.Value());
		item.time = std::max(0.0f, time.Value());
		item.target = targetIndex.Value() < 0 ? m_owner.GetHandle()
			: (m_owner.ChildAt(static_cast<size_t>(targetIndex.Value())) != nullptr
				? m_owner.ChildAt(static_cast<size_t>(targetIndex.Value()))->GetHandle() : SFairyGuiObjectHandle{});
		if (!item.target.IsValid())
			return Format::TResult<void>::Failure(TransitionError(record, "transition target index is invalid"));
		item.label = label.TakeValue();
		item.hasTween = hasTween.Value();
		if (item.hasTween && !SupportsTween(item.type))
			return Format::TResult<void>::Failure(UnsupportedTransitionError(record,
				"this transition action cannot be tweened by the current runtime"));
		if (item.hasTween)
		{
			block = record.SeekBlock(0, 1);
			if (!block || !block.Value())
				return Format::TResult<void>::Failure(TransitionError(record, "transition tween block is missing"));
			auto duration = record.ReadF32();
			auto ease = record.ReadU8();
			auto repeat = record.ReadI32();
			auto yoyo = record.ReadBool();
			auto endLabel = record.ReadStringRef();
			if (!duration || !ease || ease.Value() > static_cast<uint8_t>(EEaseType::Custom)
				|| !repeat || !yoyo || !endLabel)
				return Format::TResult<void>::Failure(TransitionError(record, "transition tween config is invalid"));
			item.tween.duration = std::max(0.0f, duration.Value());
			item.tween.ease = static_cast<EEaseType>(ease.Value());
			item.tween.repeat = repeat.Value();
			item.tween.yoyo = yoyo.Value();
			m_hasInfiniteTween |= item.tween.repeat < 0;
			item.tween.endLabel = endLabel.TakeValue();
			block = record.SeekBlock(0, 2);
			if (!block || !block.Value()) return Format::TResult<void>::Failure(TransitionError(record, "transition start value is missing"));
			auto start = DecodeValue(record, item.type, item.tween.start, packageData.header.version);
			if (!start) return start;
			block = record.SeekBlock(0, 3);
			if (!block || !block.Value()) return Format::TResult<void>::Failure(TransitionError(record, "transition end value is missing"));
			auto end = DecodeValue(record, item.type, item.tween.end, packageData.header.version);
			if (!end) return end;
			if (packageData.header.version >= 2)
			{
				auto pathLength = record.ReadI32();
				if (!pathLength || pathLength.Value() < 0 || pathLength.Value() > 4096)
					return Format::TResult<void>::Failure(TransitionError(record, "transition path count is invalid"));
				if (pathLength.Value() > 0)
				{
					if (!SupportsMotionPath(item.type))
						return Format::TResult<void>::Failure(TransitionError(record,
							"transition motion path requires a vector tween"));
					std::vector<FMotionPathPoint> points;
					points.reserve(static_cast<size_t>(pathLength.Value()));
					for (int32_t point = 0; point < pathLength.Value(); ++point)
					{
						auto curve = record.ReadU8();
						if (!curve || curve.Value() > static_cast<uint8_t>(EMotionPathCurve::Straight))
							return Format::TResult<void>::Failure(TransitionError(record,
								"transition path curve type is invalid"));
						FMotionPathPoint pathPoint;
						pathPoint.curve = static_cast<EMotionPathCurve>(curve.Value());
						auto x = record.ReadF32(); auto y = record.ReadF32();
						if (!x || !y)
							return Format::TResult<void>::Failure(TransitionError(record,
								"transition path point is truncated"));
						pathPoint.position = { x.Value(), y.Value() };
						if (pathPoint.curve == EMotionPathCurve::Bezier
							|| pathPoint.curve == EMotionPathCurve::CubicBezier)
						{
							auto controlX = record.ReadF32(); auto controlY = record.ReadF32();
							if (!controlX || !controlY)
								return Format::TResult<void>::Failure(TransitionError(record,
									"transition path control point is truncated"));
							pathPoint.control1 = { controlX.Value(), controlY.Value() };
						}
						if (pathPoint.curve == EMotionPathCurve::CubicBezier)
						{
							auto controlX = record.ReadF32(); auto controlY = record.ReadF32();
							if (!controlX || !controlY)
								return Format::TResult<void>::Failure(TransitionError(record,
									"transition path second control point is truncated"));
							pathPoint.control2 = { controlX.Value(), controlY.Value() };
						}
						points.push_back(pathPoint);
					}
					if (!item.tween.path.Create(points))
						return Format::TResult<void>::Failure(TransitionError(record,
							"transition motion path is degenerate or invalid"));
					item.tween.hasPath = true;
				}
			}
			m_totalDuration = std::max(m_totalDuration, item.time + item.tween.duration
				* static_cast<float>(std::max(1, item.tween.repeat + 1)));
		}
		else
		{
			block = record.SeekBlock(0, 2);
			if (!block || !block.Value()) return Format::TResult<void>::Failure(TransitionError(record, "transition value is missing"));
			auto value = DecodeValue(record, item.type, item.value, packageData.header.version);
			if (!value) return value;
			const float actionDuration = item.type == ETransitionActionType::Shake ? item.value.y : 0.0f;
			m_totalDuration = std::max(m_totalDuration, item.time + actionDuration);
		}
		m_items.push_back(std::move(item));
	}
	return Format::TResult<void>::Success();
}

CGObject* CTransition::ResolveTarget(const FItem& item) const
{
	return m_owner.Context().Objects().ResolveAs<CGObject>(item.target);
}

bool CTransition::BuildTweenSpec(const FItem& item, FTweenSpec& spec) const
{
	CGObject* pTarget = ResolveTarget(item);
	if (pTarget == nullptr) return false;
	spec.target = item.target;
	spec.delay = item.time;
	spec.duration = item.tween.duration;
	spec.ease = item.tween.ease;
	spec.repeat = item.tween.repeat;
	spec.yoyo = item.tween.yoyo;
	const FValue& start = item.tween.start;
	const FValue& end = item.tween.end;
	if (item.type == ETransitionActionType::XY || item.type == ETransitionActionType::Size
		|| item.type == ETransitionActionType::Pivot || item.type == ETransitionActionType::Skew)
	{
		const FVec2 current = item.type == ETransitionActionType::XY ? pTarget->Position()
			: item.type == ETransitionActionType::Size ? pTarget->Size()
			: item.type == ETransitionActionType::Pivot ? pTarget->Pivot() : pTarget->Skew();
		auto coordinate = [&](const FValue& value, bool firstAxis)
		{
			const bool specified = firstAxis ? value.first : value.second;
			float result = firstAxis ? value.x : value.y;
			if (!specified) return firstAxis ? current.x : current.y;
			// FairyGUI stores XY transition values that target the transition owner
			// relative to the owner's position when the play cycle starts.  List
			// items therefore keep their independently assigned row positions while
			// running the same entrance transition.
			if (item.type == ETransitionActionType::XY && pTarget == &m_owner)
				return result + (firstAxis ? m_ownerBase.x : m_ownerBase.y);
			if (value.percent && pTarget->Parent() != nullptr)
				result *= firstAxis ? pTarget->Parent()->Size().x : pTarget->Parent()->Size().y;
			return result;
		};
		spec.from = { coordinate(start, true), coordinate(start, false) };
		spec.to = { coordinate(end, true), coordinate(end, false) };
		spec.property = item.type == ETransitionActionType::XY ? ETweenProperty::XY
			: item.type == ETransitionActionType::Size ? ETweenProperty::Size
			: item.type == ETransitionActionType::Pivot ? ETweenProperty::Pivot : ETweenProperty::Skew;
	}
	else if (item.type == ETransitionActionType::Scale)
	{
		spec.property = ETweenProperty::Scale;
		spec.from = { start.x, start.y };
		spec.to = { end.x, end.y };
	}
	else if (item.type == ETransitionActionType::Alpha || item.type == ETransitionActionType::Rotation)
	{
		spec.property = item.type == ETransitionActionType::Alpha ? ETweenProperty::Alpha : ETweenProperty::Rotation;
		spec.from.x = start.x;
		spec.to.x = end.x;
	}
	else if (item.type == ETransitionActionType::Color)
	{
		spec.property = ETweenProperty::Color;
		spec.from = ColorValue(start.color);
		spec.to = ColorValue(end.color);
	}
	else if (item.type == ETransitionActionType::ColorFilter)
	{
		// The reference Cocos2d runtime decodes and schedules color-filter
		// transitions, but its applyValue implementation intentionally leaves
		// them as a no-op. Preserve that compatibility until the Cry renderer
		// gains an offscreen color-matrix pass.
		spec.property = ETweenProperty::None;
		spec.from = { start.x, start.y, start.z, start.w };
		spec.to = { end.x, end.y, end.z, end.w };
	}
	else return false;
	if (item.tween.hasPath)
	{
		const FTweenValue base = spec.from;
		spec.property = ETweenProperty::None;
		spec.from = { 0.0f, 0.0f, base.x, base.y };
		spec.to = { 1.0f, 0.0f, base.x, base.y };
	}
	return true;
}

void CTransition::ApplyValue(CGObject& target, ETransitionActionType type, const FValue& value)
{
	if (type == ETransitionActionType::XY)
	{
		FVec2 position = target.Position();
		if (&target == &m_owner)
		{
			if (value.first) position.x = m_ownerBase.x + value.x;
			if (value.second) position.y = m_ownerBase.y + value.y;
		}
		else
		{
			if (value.first) position.x = value.x;
			if (value.second) position.y = value.y;
			if (value.percent && target.Parent() != nullptr)
			{
				if (value.first) position.x *= target.Parent()->Size().x;
				if (value.second) position.y *= target.Parent()->Size().y;
			}
		}
		target.SetPosition(position.x, position.y);
	}
	else if (type == ETransitionActionType::Size)
	{
		FVec2 size = target.Size();
		if (value.first) size.x = value.x;
		if (value.second) size.y = value.y;
		target.SetSize(size.x, size.y);
	}
	else if (type == ETransitionActionType::Scale) target.SetScale(value.x, value.y);
	else if (type == ETransitionActionType::Skew) target.SetSkew(value.x, value.y);
	else if (type == ETransitionActionType::Pivot) target.SetPivot(value.x, value.y, false);
	else if (type == ETransitionActionType::Alpha) target.SetAlpha(value.x);
	else if (type == ETransitionActionType::Rotation) target.SetRotation(value.x);
	else if (type == ETransitionActionType::Color)
	{
		const FColor color = DecodeColor(value.color);
		if (CGImage* pImage = dynamic_cast<CGImage*>(&target)) pImage->SetColor(color);
		else if (CGLoader* pLoader = dynamic_cast<CGLoader*>(&target)) pLoader->SetColor(color);
		else if (CGMovieClip* pMovie = dynamic_cast<CGMovieClip*>(&target)) pMovie->SetColor(color);
		else if (CGTextField* pText = dynamic_cast<CGTextField*>(&target)) pText->SetColor(color);
	}
	else if (type == ETransitionActionType::Visible) target.SetVisible(value.first);
	else if (type == ETransitionActionType::Animation)
	{
		if (auto* pMovieClip = dynamic_cast<CGMovieClip*>(&target))
		{
			pMovieClip->SetFrame(value.integer);
			pMovieClip->SetPlaying(value.first);
		}
		else if (auto* pLoader = dynamic_cast<CGLoader*>(&target))
		{
			pLoader->SetFrame(value.integer);
			pLoader->SetPlaying(value.first);
		}
	}
	else if (type == ETransitionActionType::Text) target.SetText(value.text.c_str());
	else if (type == ETransitionActionType::Icon) target.SetIcon(value.text.c_str());
	else if (type == ETransitionActionType::Sound)
	{
		if (IAudioBackend* pAudio = m_owner.Context().Services().pAudioBackend)
			pAudio->Play(value.text.c_str(), value.x);
	}
	else if (type == ETransitionActionType::Transition)
	{
		target.PlayTransition(value.text.c_str(), static_cast<uint32_t>(std::max(1, value.integer)));
	}
}

uint64_t CTransition::HandleKey(SFairyGuiTransitionHandle handle)
{
	return (static_cast<uint64_t>(handle.generation) << 32) | handle.index;
}

void CTransition::ScheduleCycle(SFairyGuiTransitionHandle handle, float delay)
{
	std::vector<STweenHandle>& tweens = m_playTweens[HandleKey(handle)];
	tweens.clear();
	m_ownerBase = m_owner.Position();
	CUIContext& context = m_owner.Context();
	for (size_t index = 0; index < m_items.size(); ++index)
	{
		const FItem& item = m_items[index];
		FTweenSpec spec;
		if (item.hasTween && BuildTweenSpec(item, spec))
		{
			spec.delay += delay;
			if (item.tween.hasPath)
			{
				spec.onUpdate = [&context, handle, index](STweenHandle, const FTweenValue& value)
				{
					context.Transitions().UpdateItem(handle, index,
						value.x, value.y, value.z, value.w);
				};
			}
			tweens.push_back(context.Tweens().Add(std::move(spec)));
		}
		else if (!item.hasTween && item.type == ETransitionActionType::Shake)
		{
			CGObject* pTarget = ResolveTarget(item);
			if (pTarget == nullptr) continue;
			spec.target = item.target;
			spec.property = ETweenProperty::None;
			spec.delay = delay + item.time;
			spec.duration = item.value.y;
			spec.ease = EEaseType::Linear;
			spec.from = { item.value.x, 0.0f, pTarget->Position().x, pTarget->Position().y };
			spec.to = { 0.0f, 1.0f, pTarget->Position().x, pTarget->Position().y };
			spec.onUpdate = [&context, handle, index](STweenHandle, const FTweenValue& value)
			{
				context.Transitions().UpdateItem(handle, index, value.x, value.y, value.z, value.w);
			};
			tweens.push_back(context.Tweens().Add(std::move(spec)));
		}
		else
		{
			spec.target = m_owner.GetHandle();
			spec.delay = delay + item.time;
			spec.onStart = [&context, handle, index](STweenHandle)
			{
				context.Transitions().ApplyItem(handle, index);
			};
			tweens.push_back(context.Tweens().Add(std::move(spec)));
		}
	}
	// An exported repeat value of -1 means that the tween never completes. The
	// upstream runtime keeps the owning transition active in this case, so its
	// completion callback must not be synthesized from the finite base duration.
	// PathDemo relies on this: its long motion paths loop until explicitly stopped.
	if (!m_hasInfiniteTween)
	{
		FTweenSpec completion;
		completion.target = m_owner.GetHandle();
		completion.delay = delay + m_totalDuration;
		completion.onComplete = [&context, handle](STweenHandle)
		{
			context.Transitions().CycleCompleted(handle);
		};
		tweens.push_back(context.Tweens().Add(std::move(completion)));
	}
}

void CTransition::ApplyItem(SFairyGuiTransitionHandle, size_t itemIndex)
{
	if (itemIndex >= m_items.size()) return;
	FItem& item = m_items[itemIndex];
	if (CGObject* pTarget = ResolveTarget(item)) ApplyValue(*pTarget, item.type, item.value);
}

void CTransition::ApplyCustomTween(SFairyGuiTransitionHandle, size_t itemIndex,
	const FTweenValue& value)
{
	if (itemIndex >= m_items.size()) return;
	FItem& item = m_items[itemIndex];
	CGObject* pTarget = ResolveTarget(item);
	if (pTarget == nullptr) return;
	if (item.tween.hasPath)
	{
		const FVec2 point = item.tween.path.PointAt(value.x);
		const float first = value.z + point.x;
		const float second = value.w + point.y;
		pTarget->BeginGearApply();
		if (item.type == ETransitionActionType::XY) pTarget->SetPosition(first, second);
		else if (item.type == ETransitionActionType::Size) pTarget->SetSize(first, second);
		else if (item.type == ETransitionActionType::Scale) pTarget->SetScale(first, second);
		else if (item.type == ETransitionActionType::Skew) pTarget->SetSkew(first, second);
		pTarget->EndGearApply();
		return;
	}
	constexpr float Pi = 3.14159265358979323846f;
	const float phase = value.y * Pi * 16.0f;
	pTarget->SetPosition(value.z + std::sin(phase) * value.x,
		value.w + std::cos(phase * 1.37f) * value.x);
}

void CTransition::CancelTweens(SFairyGuiTransitionHandle handle)
{
	const auto found = m_playTweens.find(HandleKey(handle));
	if (found == m_playTweens.end()) return;
	for (STweenHandle tween : found->second) m_owner.Context().Tweens().Kill(tween, false);
	found->second.clear();
}

void CTransition::OnPlayEnded(SFairyGuiTransitionHandle handle)
{
	m_playTweens.erase(HandleKey(handle));
}

SFairyGuiTransitionHandle CTransition::Play(uint32_t repeatCount, float delay)
{
	return m_owner.Context().Transitions().Start(*this, m_owner.GetHandle(), repeatCount, delay);
}

void CTransition::Stop(SFairyGuiTransitionHandle handle)
{
	m_owner.Context().Transitions().Stop(handle);
}

void CTransition::StopAll()
{
	std::vector<SFairyGuiTransitionHandle> handles;
	handles.reserve(m_playTweens.size());
	for (const auto& entry : m_playTweens)
		handles.push_back({ static_cast<uint32_t>(entry.first), static_cast<uint32_t>(entry.first >> 32) });
	for (SFairyGuiTransitionHandle handle : handles) Stop(handle);
	m_playTweens.clear();
}

void CTransition::StartAutoPlay()
{
	if (!m_autoPlay) return;
	const uint32_t times = m_autoPlayTimes < 0
		? std::numeric_limits<uint32_t>::max()
		: static_cast<uint32_t>(std::max(1, m_autoPlayTimes));
	if (m_autoPlayDelay <= 0.0f)
	{
		Play(times);
		return;
	}
	CUIContext& context = m_owner.Context();
	const SFairyGuiObjectHandle owner = m_owner.GetHandle();
	const std::string name = m_name;
	FTweenSpec delayed;
	delayed.target = owner;
	delayed.delay = m_autoPlayDelay;
	delayed.onComplete = [&context, owner, name, times](STweenHandle)
	{
		if (CGComponent* pOwner = context.Objects().ResolveAs<CGComponent>(owner))
			pOwner->PlayTransition(name.c_str(), times);
	};
	context.Tweens().Add(std::move(delayed));
}
}
