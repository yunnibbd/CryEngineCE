#include "Gear.h"

#include "../Controller/Controller.h"
#include "../Controls/GButton.h"
#include "../Controls/GComponent.h"
#include "../Controls/GImage.h"
#include "../Controls/GLoader.h"
#include "../Controls/GMovieClip.h"
#include "../Controls/GTextField.h"

#include <algorithm>

namespace Cry::FairyGUI
{
namespace
{
FColor DecodeGearColor(uint32_t color)
{
	return { ((color >> 24) & 0xffu) / 255.0f,
		((color >> 16) & 0xffu) / 255.0f,
		((color >> 8) & 0xffu) / 255.0f,
		(color & 0xffu) / 255.0f };
}

uint32_t EncodeGearColor(const FColor& color)
{
	auto channel = [](float value)
	{
		return static_cast<uint32_t>(std::max(0.0f, std::min(1.0f, value)) * 255.0f + 0.5f);
	};
	return channel(color.r) << 24u | channel(color.g) << 16u
		| channel(color.b) << 8u | channel(color.a);
}

const FColor* ObjectColor(const CGObject& object)
{
	if (const auto* image = dynamic_cast<const CGImage*>(&object)) return &image->ImageNode()->Color();
	if (const auto* loader = dynamic_cast<const CGLoader*>(&object)) return &loader->ImageNode()->Color();
	if (const auto* movie = dynamic_cast<const CGMovieClip*>(&object)) return &movie->ImageNode()->Color();
	if (const auto* text = dynamic_cast<const CGTextField*>(&object)) return &text->Color();
	return nullptr;
}

void SetObjectColor(CGObject& object, const FColor& color)
{
	if (auto* image = dynamic_cast<CGImage*>(&object)) image->SetColor(color);
	else if (auto* loader = dynamic_cast<CGLoader*>(&object)) loader->SetColor(color);
	else if (auto* movie = dynamic_cast<CGMovieClip*>(&object)) movie->SetColor(color);
	else if (auto* text = dynamic_cast<CGTextField*>(&object)) text->SetColor(color);
}
}

CGear::CGear(CGObject& owner, uint8_t type)
	: m_owner(owner)
	, m_type(type)
{
	InitializeDefault();
}

CGear::~CGear()
{
	KillTweens();
}

void CGear::KillTweens()
{
	for (STweenHandle tween : m_activeTweens)
	{
		m_owner.Context().Tweens().Kill(tween, false);
	}
	m_activeTweens.clear();
	if (m_displayLockToken != 0)
	{
		m_owner.ReleaseDisplayLock(m_displayLockToken);
		m_displayLockToken = 0;
	}
}

void CGear::AddTween(ETweenProperty property, const FTweenValue& from,
	const FTweenValue& to)
{
	FTweenSpec spec;
	spec.target = m_owner.GetHandle();
	spec.property = property;
	spec.from = from;
	spec.to = to;
	spec.delay = m_tweenDelay;
	spec.duration = m_tweenDuration;
	spec.ease = m_easeType <= static_cast<uint8_t>(EEaseType::Custom)
		? static_cast<EEaseType>(m_easeType) : EEaseType::QuadOut;
	if (m_displayLockToken == 0)
	{
		m_displayLockToken = m_owner.AddDisplayLock();
	}
	spec.onComplete = [this](STweenHandle handle) { OnTweenComplete(handle); };
	m_activeTweens.push_back(m_owner.Context().Tweens().Add(std::move(spec)));
}

void CGear::OnTweenComplete(STweenHandle handle)
{
	m_activeTweens.erase(std::remove(m_activeTweens.begin(), m_activeTweens.end(), handle),
		m_activeTweens.end());
	if (m_activeTweens.empty() && m_displayLockToken != 0)
	{
		m_owner.ReleaseDisplayLock(m_displayLockToken);
		m_displayLockToken = 0;
	}
}

void CGear::InitializeDefault()
{
	const FVec2 position = m_owner.Position();
	const FVec2 size = m_owner.Size();
	const FVec2 scale = m_owner.Scale();
	m_default.x = position.x;
	m_default.y = position.y;
	if (m_type == 1 && m_owner.Parent() != nullptr)
	{
		const FVec2 parentSize = m_owner.Parent()->Size();
		m_default.z = parentSize.x != 0.0f ? position.x / parentSize.x : 0.0f;
		m_default.w = parentSize.y != 0.0f ? position.y / parentSize.y : 0.0f;
	}
	else if (m_type == 2)
	{
		m_default.x = size.x;
		m_default.y = size.y;
		m_default.z = scale.x;
		m_default.w = scale.y;
	}
	else if (m_type == 3)
	{
		m_default.x = m_owner.Alpha();
		m_default.y = m_owner.Rotation();
		m_default.first = m_owner.IsGrayed();
		m_default.second = m_owner.IsTouchable();
	}
	else if (m_type == 4)
	{
		if (const FColor* color = ObjectColor(m_owner)) m_default.color = EncodeGearColor(*color);
		if (const auto* text = dynamic_cast<const CGTextField*>(&m_owner))
			m_default.outlineColor = EncodeGearColor(text->TextNode()->OutlineColor());
	}
	else if (m_type == 5)
	{
		if (const auto* movie = dynamic_cast<const CGMovieClip*>(&m_owner))
		{
			m_default.first = movie->IsPlaying();
			m_default.integer = movie->Frame();
		}
		else if (const auto* loader = dynamic_cast<const CGLoader*>(&m_owner))
		{
			m_default.first = loader->IsPlaying();
			m_default.integer = loader->Frame();
		}
	}
	else if (m_type == 6)
	{
		m_default.text = m_owner.GetText();
	}
	else if (m_type == 7)
	{
		m_default.text = m_owner.GetIcon();
	}
	else if (m_type == 9)
	{
		if (const auto* text = dynamic_cast<const CGTextField*>(&m_owner))
			m_default.integer = static_cast<int32_t>(text->TextNode()->FontSize());
	}
}

Format::TResult<void> CGear::ReadState(Format::CByteBuffer& buffer, FState& state)
{
	if (m_type == 1)
	{
		auto x = buffer.ReadI32();
		auto y = buffer.ReadI32();
		if (!x || !y) return Format::TResult<void>::Failure(!x ? x.Error() : y.Error());
		state.x = static_cast<float>(x.Value());
		state.y = static_cast<float>(y.Value());
	}
	else if (m_type == 2)
	{
		auto width = buffer.ReadI32();
		auto height = buffer.ReadI32();
		auto scaleX = buffer.ReadF32();
		auto scaleY = buffer.ReadF32();
		if (!width || !height || !scaleX || !scaleY)
			return Format::TResult<void>::Failure(!width ? width.Error() : !height ? height.Error() : !scaleX ? scaleX.Error() : scaleY.Error());
		state.x = static_cast<float>(width.Value());
		state.y = static_cast<float>(height.Value());
		state.z = scaleX.Value();
		state.w = scaleY.Value();
	}
	else if (m_type == 3)
	{
		auto alpha = buffer.ReadF32();
		auto rotation = buffer.ReadF32();
		auto grayed = buffer.ReadBool();
		auto touchable = buffer.ReadBool();
		if (!alpha || !rotation || !grayed || !touchable)
			return Format::TResult<void>::Failure(!alpha ? alpha.Error() : !rotation ? rotation.Error() : !grayed ? grayed.Error() : touchable.Error());
		state.x = alpha.Value();
		state.y = rotation.Value();
		state.first = grayed.Value();
		state.second = touchable.Value();
	}
	else if (m_type == 4)
	{
		auto color = buffer.ReadU32();
		auto outline = buffer.ReadU32();
		if (!color || !outline) return Format::TResult<void>::Failure(!color ? color.Error() : outline.Error());
		state.color = color.Value();
		state.outlineColor = outline.Value();
	}
	else if (m_type == 5)
	{
		auto playing = buffer.ReadBool();
		auto frame = buffer.ReadI32();
		if (!playing || !frame) return Format::TResult<void>::Failure(!playing ? playing.Error() : frame.Error());
		state.first = playing.Value();
		state.integer = frame.Value();
	}
	else if (m_type == 6 || m_type == 7)
	{
		auto text = buffer.ReadStringRef();
		if (!text) return Format::TResult<void>::Failure(text.Error());
		state.text = text.TakeValue();
	}
	else if (m_type == 9)
	{
		auto fontSize = buffer.ReadI32();
		if (!fontSize) return Format::TResult<void>::Failure(fontSize.Error());
		state.integer = fontSize.Value();
	}
	return Format::TResult<void>::Success();
}

Format::TResult<void> CGear::Setup(Format::CByteBuffer& buffer,
	const Format::FPackageData& packageData)
{
	auto controllerIndex = buffer.ReadI16();
	if (!controllerIndex || m_owner.Parent() == nullptr)
	{
		return Format::TResult<void>::Failure(!controllerIndex ? controllerIndex.Error()
			: Format::MakeFuiError(Format::EFuiErrorCode::MissingReference,
				buffer.AbsoluteOffset(), "gear owner has no component parent"));
	}
	m_pController = m_owner.Parent()->ControllerAt(static_cast<size_t>(controllerIndex.Value()));
	if (m_pController == nullptr)
	{
		return Format::TResult<void>::Failure(Format::MakeFuiError(
			Format::EFuiErrorCode::MissingReference, buffer.AbsoluteOffset(), "gear controller index is invalid"));
	}
	auto count = buffer.ReadI16();
	if (!count || count.Value() < 0)
	{
		return Format::TResult<void>::Failure(!count ? count.Error() : Format::MakeFuiError(
			Format::EFuiErrorCode::InvalidCount, buffer.AbsoluteOffset() - 2, "gear state count is invalid"));
	}
	std::vector<std::string> statePages;
	statePages.reserve(static_cast<size_t>(count.Value()));
	if (m_type == 0 || m_type == 8)
	{
		for (int32_t index = 0; index < count.Value(); ++index)
		{
			auto page = buffer.ReadStringRef();
			if (!page) return Format::TResult<void>::Failure(page.Error());
			m_pages.push_back(page.TakeValue());
		}
	}
	else
	{
		for (int32_t index = 0; index < count.Value(); ++index)
		{
			auto page = buffer.ReadStringRef();
			if (!page) return Format::TResult<void>::Failure(page.Error());
			statePages.push_back(page.TakeValue());
			if (!statePages.back().empty())
			{
				FState state = m_default;
				auto result = ReadState(buffer, state);
				if (!result) return result;
				m_states[statePages.back()] = std::move(state);
			}
		}
		auto hasDefault = buffer.ReadBool();
		if (!hasDefault) return Format::TResult<void>::Failure(hasDefault.Error());
		if (hasDefault.Value())
		{
			auto result = ReadState(buffer, m_default);
			if (!result) return result;
		}
	}
	auto hasTween = buffer.ReadBool();
	if (!hasTween) return Format::TResult<void>::Failure(hasTween.Error());
	if (hasTween.Value())
	{
		auto ease = buffer.ReadU8();
		auto duration = buffer.ReadF32();
		auto delay = buffer.ReadF32();
		if (!ease || !duration || !delay)
			return Format::TResult<void>::Failure(!ease ? ease.Error() : !duration ? duration.Error() : delay.Error());
		m_tweenEnabled = true;
		m_easeType = ease.Value();
		m_tweenDuration = duration.Value();
		m_tweenDelay = delay.Value();
	}
	if (packageData.header.version >= 2 && m_type == 1)
	{
		auto hasPercent = buffer.ReadBool();
		if (!hasPercent) return Format::TResult<void>::Failure(hasPercent.Error());
		if (hasPercent.Value())
		{
			m_positionsInPercent = true;
			for (int32_t index = 0; index < count.Value(); ++index)
			{
				auto pageValue = buffer.ReadStringRef();
				if (!pageValue) return Format::TResult<void>::Failure(pageValue.Error());
				const std::string page = pageValue.TakeValue();
				if (page.empty()) continue;
				auto x = buffer.ReadF32();
				auto y = buffer.ReadF32();
				if (!x || !y) return Format::TResult<void>::Failure(!x ? x.Error() : y.Error());
				m_states[page].z = x.Value();
				m_states[page].w = y.Value();
			}
			auto hasDefault = buffer.ReadBool();
			if (!hasDefault) return Format::TResult<void>::Failure(hasDefault.Error());
			if (hasDefault.Value())
			{
				auto x = buffer.ReadF32();
				auto y = buffer.ReadF32();
				if (!x || !y) return Format::TResult<void>::Failure(!x ? x.Error() : y.Error());
				m_default.z = x.Value();
				m_default.w = y.Value();
			}
		}
	}
	else if (packageData.header.version >= 2 && m_type == 8)
	{
		auto condition = buffer.ReadU8();
		if (!condition) return Format::TResult<void>::Failure(condition.Error());
		m_displayCondition = condition.Value();
	}
	return Format::TResult<void>::Success();
}

const CGear::FState& CGear::CurrentState() const
{
	const auto iterator = m_states.find(m_pController->SelectedPageId());
	return iterator != m_states.end() ? iterator->second : m_default;
}

void CGear::ApplyVisibility()
{
	const bool connected = m_pages.empty()
		|| std::find(m_pages.begin(), m_pages.end(), m_pController->SelectedPageId()) != m_pages.end();
	m_owner.SetGearVisible(m_type == 8 ? 1u : 0u, connected, m_displayCondition);
}

void CGear::Apply()
{
	if (m_pController == nullptr)
	{
		return;
	}
	if (m_type == 0 || m_type == 8)
	{
		ApplyVisibility();
		return;
	}
	const FState& state = CurrentState();
	KillTweens();
	m_owner.BeginGearApply();
	if (m_type == 1)
	{
		FVec2 destination = { state.x, state.y };
		if (m_positionsInPercent && m_owner.Parent() != nullptr)
		{
			const FVec2 parentSize = m_owner.Parent()->Size();
			destination = { state.z * parentSize.x, state.w * parentSize.y };
		}
		if (m_tweenEnabled)
			AddTween(ETweenProperty::XY, { m_owner.Position().x, m_owner.Position().y },
				{ destination.x, destination.y });
		else m_owner.SetPosition(destination.x, destination.y);
	}
	else if (m_type == 2)
	{
		if (m_tweenEnabled)
		{
			AddTween(ETweenProperty::Size, { m_owner.Size().x, m_owner.Size().y }, { state.x, state.y });
			AddTween(ETweenProperty::Scale, { m_owner.Scale().x, m_owner.Scale().y }, { state.z, state.w });
		}
		else
		{
			m_owner.SetSize(state.x, state.y);
			m_owner.SetScale(state.z, state.w);
		}
	}
	else if (m_type == 3)
	{
		if (m_tweenEnabled)
		{
			AddTween(ETweenProperty::Alpha, { m_owner.Alpha() }, { state.x });
			AddTween(ETweenProperty::Rotation, { m_owner.Rotation() }, { state.y });
		}
		else
		{
			m_owner.SetAlpha(state.x);
			m_owner.SetRotation(state.y);
		}
		m_owner.SetGrayed(state.first);
		m_owner.SetTouchable(state.second);
	}
	else if (m_type == 4)
	{
		if (const FColor* pCurrentColor = ObjectColor(m_owner))
		{
			const FColor current = *pCurrentColor;
			const FColor destination = DecodeGearColor(state.color);
			if (auto* text = dynamic_cast<CGTextField*>(&m_owner))
				text->SetOutlineColor(DecodeGearColor(state.outlineColor));
			if (m_tweenEnabled)
			{
				AddTween(ETweenProperty::Color, { current.r, current.g, current.b, current.a },
					{ destination.r, destination.g, destination.b, destination.a });
			}
			else SetObjectColor(m_owner, destination);
		}
	}
	else if (m_type == 5)
	{
		if (auto* movie = dynamic_cast<CGMovieClip*>(&m_owner))
		{
			movie->SetFrame(state.integer);
			movie->SetPlaying(state.first);
		}
		else if (auto* loader = dynamic_cast<CGLoader*>(&m_owner))
		{
			loader->SetFrame(state.integer);
			loader->SetPlaying(state.first);
		}
	}
	else if (m_type == 6) m_owner.SetText(state.text.c_str());
	else if (m_type == 7) m_owner.SetIcon(state.text.c_str());
	else if (m_type == 9)
	{
		if (auto* text = dynamic_cast<CGTextField*>(&m_owner))
			text->SetFontSize(static_cast<float>(state.integer));
	}
	m_owner.EndGearApply();
}
}
