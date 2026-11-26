#include "InputRouter.h"

#include "../Controls/GComponent.h"
#include "../Controls/GProgressBar.h"
#include "../Controls/GTextInput.h"
#include "../Display/Stage.h"
#include "../Foundation/UIContext.h"

#include <cmath>
#include <limits>
#include <utility>

namespace Cry::FairyGUI
{
CInputRouter::CInputRouter(CUIContext& context, CStage& stage, CGComponent& root)
	: m_context(context)
	, m_stage(stage)
	, m_root(root)
	, m_dragDrop(context, root)
{
}

void CInputRouter::Queue(const FPointerInput& input)
{
	FQueuedInput queued; queued.type = FQueuedInput::EType::Pointer; queued.pointer = input;
	m_pending.push_back(std::move(queued));
}

void CInputRouter::Queue(const FKeyInput& input)
{
	FQueuedInput queued; queued.type = FQueuedInput::EType::Key; queued.key = input;
	m_pending.push_back(std::move(queued));
}

void CInputRouter::Queue(const FTextInput& input)
{
	FQueuedInput queued; queued.type = FQueuedInput::EType::Text; queued.text = input;
	m_pending.push_back(std::move(queued));
}

void CInputRouter::Queue(const FImeInput& input)
{
	FQueuedInput queued; queued.type = FQueuedInput::EType::Ime; queued.ime = input;
	m_pending.push_back(std::move(queued));
}

void CInputRouter::Update()
{
	std::vector<FQueuedInput> pending;
	pending.swap(m_pending);
	for (const FQueuedInput& input : pending)
	{
		switch (input.type)
		{
		case FQueuedInput::EType::Pointer: Process(input.pointer); break;
		case FQueuedInput::EType::Key: Process(input.key); break;
		case FQueuedInput::EType::Text: Process(input.text); break;
		case FQueuedInput::EType::Ime: Process(input.ime); break;
		}
	}
}

bool CInputRouter::SetPointerCapture(uint32_t pointerId, SFairyGuiObjectHandle target)
{
	if (Resolve(target) == nullptr)
	{
		return false;
	}
	m_pointers[pointerId].captured = target;
	return true;
}

void CInputRouter::ReleasePointerCapture(uint32_t pointerId)
{
	const auto iterator = m_pointers.find(pointerId);
	if (iterator != m_pointers.end())
	{
		iterator->second.captured.Reset();
	}
}

size_t CInputRouter::PointerCaptureCount() const
{
	size_t count = 0;
	for (const auto& entry : m_pointers)
	{
		if (Resolve(entry.second.captured) != nullptr)
		{
			++count;
		}
	}
	return count;
}

void CInputRouter::AccumulateRuntimeStats(SFairyGuiRuntimeStats& stats) const
{
	stats.queuedInputCount = static_cast<uint32_t>(QueuedInputCount());
	stats.pointerStateCount = static_cast<uint32_t>(PointerStateCount());
	stats.pointerCaptureCount = static_cast<uint32_t>(PointerCaptureCount());
	stats.dragDropActive = m_dragDrop.IsDragging();
}

void CInputRouter::Reset()
{
	m_pending.clear();
	m_dragDrop.Cancel();
	m_pointers.clear();
	m_context.Focus().Reset();
}

CGObject* CInputRouter::FindFocusable(CGObject* pObject) const
{
	while (pObject != nullptr && !pObject->IsFocusable()) pObject = pObject->Parent();
	return pObject;
}

bool CInputRouter::IsNavigationCandidate(const CGObject& object) const
{
	if (object.IsDisposed() || !object.IsFocusable() || object.IsGrayed()
		|| !object.IsTouchable() || object.Size().x <= 0.0f || object.Size().y <= 0.0f)
	{
		return false;
	}
	for (const CGObject* pCurrent = &object; pCurrent != nullptr; pCurrent = pCurrent->Parent())
	{
		if (!pCurrent->IsVisible() || pCurrent->DisplayObject() == nullptr
			|| !pCurrent->DisplayObject()->IsVisible())
		{
			return false;
		}
	}
	return true;
}

void CInputRouter::CollectFocusable(CGComponent& component, std::vector<CGObject*>& output) const
{
	for (size_t index = 0; index < component.ChildCount(); ++index)
	{
		CGObject* const pChild = component.ChildAt(index);
		if (pChild == nullptr) continue;
		if (IsNavigationCandidate(*pChild)) output.push_back(pChild);
		if (auto* pComponent = dynamic_cast<CGComponent*>(pChild))
			CollectFocusable(*pComponent, output);
	}
}

bool CInputRouter::MoveFocus(EKeyCode direction)
{
	std::vector<CGObject*> candidates;
	CollectFocusable(m_root, candidates);
	if (candidates.empty())
	{
		m_context.Focus().ClearFocus();
		return false;
	}

	CGObject* const pCurrent = m_context.Focus().FocusedObject();
	if (direction == EKeyCode::Tab || pCurrent == nullptr || !IsNavigationCandidate(*pCurrent))
	{
		if (pCurrent != nullptr && direction == EKeyCode::Tab)
		{
			for (size_t index = 0; index < candidates.size(); ++index)
			{
				if (candidates[index] == pCurrent)
					return m_context.Focus().SetFocus(candidates[(index + 1) % candidates.size()]);
			}
		}
		return m_context.Focus().SetFocus(candidates.front());
	}

	const FRect currentBounds = pCurrent->DisplayObject()->WorldBounds();
	const FVec2 currentCenter = { currentBounds.x + currentBounds.width * 0.5f,
		currentBounds.y + currentBounds.height * 0.5f };
	CGObject* pBest = nullptr;
	float bestScore = std::numeric_limits<float>::max();
	for (CGObject* pCandidate : candidates)
	{
		if (pCandidate == pCurrent) continue;
		const FRect bounds = pCandidate->DisplayObject()->WorldBounds();
		const FVec2 center = { bounds.x + bounds.width * 0.5f,
			bounds.y + bounds.height * 0.5f };
		const float deltaX = center.x - currentCenter.x;
		const float deltaY = center.y - currentCenter.y;
		float primary = 0.0f;
		float secondary = 0.0f;
		switch (direction)
		{
		case EKeyCode::Left: primary = -deltaX; secondary = std::fabs(deltaY); break;
		case EKeyCode::Right: primary = deltaX; secondary = std::fabs(deltaY); break;
		case EKeyCode::Up: primary = -deltaY; secondary = std::fabs(deltaX); break;
		case EKeyCode::Down: primary = deltaY; secondary = std::fabs(deltaX); break;
		default: return false;
		}
		if (primary <= 0.5f) continue;
		const float score = primary + secondary * 2.0f;
		if (score < bestScore)
		{
			bestScore = score;
			pBest = pCandidate;
		}
	}
	return pBest != nullptr && m_context.Focus().SetFocus(pBest);
}

void CInputRouter::ActivateFocusedObject(CGObject& object) const
{
	object.DispatchEvent(EFairyGuiEventId::Click);
}

CGObject* CInputRouter::Resolve(SFairyGuiObjectHandle handle) const
{
	return m_context.Objects().ResolveAs<CGObject>(handle);
}

SFairyGuiObjectHandle CInputRouter::HitTest(const FVec2& screenPosition) const
{
	CDisplayObject* pDisplayObject = m_stage.HitTest(screenPosition);
	while (pDisplayObject != nullptr)
	{
		if (CGObject* pOwner = pDisplayObject->Owner())
		{
			return pOwner->GetHandle();
		}
		pDisplayObject = pDisplayObject->Parent();
	}
	return {};
}

void CInputRouter::Dispatch(SFairyGuiObjectHandle target, EFairyGuiEventId eventId,
	const FPointerInput& input)
{
	CGObject* pTarget = Resolve(target);
	if (pTarget == nullptr)
	{
		return;
	}
	const FVec2 stagePosition = m_root.DisplayObject()->GlobalToLocal(input.screenPosition);
	SFairyGuiEvent event;
	event.id = eventId;
	event.stageX = stagePosition.x;
	event.stageY = stagePosition.y;
	event.wheelDelta = input.wheelDelta;
	event.pointerId = input.pointerId;
	event.modifiers = input.modifiers;
	event.pPointerCaptureContext = this;
	event.pointerCaptureCallback = &CapturePointerFromEvent;
	event.pointerReleaseCallback = &ReleasePointerFromEvent;
	pTarget->DispatchEvent(event);
}

bool CInputRouter::CapturePointerFromEvent(void* pContext, uint32_t pointerId,
	SFairyGuiObjectHandle target)
{
	return pContext != nullptr
		&& static_cast<CInputRouter*>(pContext)->SetPointerCapture(pointerId, target);
}

void CInputRouter::ReleasePointerFromEvent(void* pContext, uint32_t pointerId)
{
	if (pContext != nullptr)
	{
		static_cast<CInputRouter*>(pContext)->ReleasePointerCapture(pointerId);
	}
}

void CInputRouter::UpdateHover(FPointerState& state, SFairyGuiObjectHandle hit,
	const FPointerInput& input)
{
	if (Resolve(state.hovered) == nullptr)
	{
		state.hovered.Reset();
	}
	if (state.hovered == hit)
	{
		return;
	}
	const SFairyGuiObjectHandle previous = state.hovered;
	state.hovered = hit;
	Dispatch(previous, EFairyGuiEventId::PointerLeave, input);
	Dispatch(hit, EFairyGuiEventId::PointerEnter, input);
}

void CInputRouter::Process(const FPointerInput& input)
{
	FPointerState& state = m_pointers[input.pointerId];
	state.screenPosition = input.screenPosition;
	const SFairyGuiObjectHandle hit = HitTest(input.screenPosition);
	UpdateHover(state, hit, input);

	if (Resolve(state.captured) == nullptr)
	{
		state.captured.Reset();
	}
	if (Resolve(state.pressed) == nullptr)
	{
		state.pressed.Reset();
	}

	switch (input.type)
	{
	case FPointerInput::EType::Move:
		Dispatch(state.captured.IsValid() ? state.captured : hit,
			EFairyGuiEventId::PointerMove, input);
		m_dragDrop.OnPointerMove(input);
		break;
	case FPointerInput::EType::Down:
		state.pressed = state.captured.IsValid() ? state.captured : hit;
		state.downScreenPosition = input.screenPosition;
		m_context.Focus().SetFocus(FindFocusable(Resolve(state.pressed)));
		if (!state.captured.IsValid())
		{
			state.captured = state.pressed;
		}
		Dispatch(state.pressed, EFairyGuiEventId::PointerDown, input);
		break;
	case FPointerInput::EType::Up:
	{
		const bool wasDragging = m_dragDrop.IsDragging(input.pointerId);
		const SFairyGuiObjectHandle releaseTarget = state.captured.IsValid() ? state.captured : hit;
		Dispatch(releaseTarget, EFairyGuiEventId::PointerUp, input);
		if (wasDragging)
		{
			m_dragDrop.OnPointerUp(hit, input);
		}
		else if (state.pressed.IsValid()
			&& std::fabs(input.screenPosition.x - state.downScreenPosition.x) <= 50.0f
			&& std::fabs(input.screenPosition.y - state.downScreenPosition.y) <= 50.0f)
		{
			Dispatch(state.pressed, EFairyGuiEventId::Click, input);
		}
		state.pressed.Reset();
		state.captured.Reset();
		break;
	}
	case FPointerInput::EType::DoubleClick:
		Dispatch(state.captured.IsValid() ? state.captured : hit,
			EFairyGuiEventId::DoubleClick, input);
		break;
	case FPointerInput::EType::Wheel:
		Dispatch(hit, EFairyGuiEventId::MouseWheel, input);
		break;
	case FPointerInput::EType::Cancel:
		Dispatch(state.captured.IsValid() ? state.captured : state.pressed,
			EFairyGuiEventId::PointerUp, input);
		state.pressed.Reset();
		state.captured.Reset();
		m_dragDrop.Cancel(input.pointerId);
		break;
	}
}

void CInputRouter::Process(const FKeyInput& input)
{
	CGObject* pTarget = m_context.Focus().FocusedObject();
	if (input.type == FKeyInput::EType::Down)
	{
		const bool directional = input.key == EKeyCode::Left || input.key == EKeyCode::Right
			|| input.key == EKeyCode::Up || input.key == EKeyCode::Down;
		const bool adjustsFocusedSlider = directional && pTarget != nullptr
			&& pTarget->Type() == EObjectType::Slider;
		if (input.key == EKeyCode::Tab
			|| (directional && !adjustsFocusedSlider
				&& dynamic_cast<CGTextInput*>(pTarget) == nullptr))
		{
			MoveFocus(input.key);
			pTarget = m_context.Focus().FocusedObject();
		}
		if (!input.repeated && pTarget != nullptr
			&& (input.key == EKeyCode::Enter || input.key == EKeyCode::Space))
		{
			ActivateFocusedObject(*pTarget);
		}
		if (pTarget != nullptr && adjustsFocusedSlider)
		{
			auto* const pProgress = dynamic_cast<CGProgressBar*>(pTarget);
			if (pProgress != nullptr)
			{
				const double range = pProgress->Maximum() - pProgress->Minimum();
				const double delta = range > 0.0 ? range * 0.01 : 1.0;
				pProgress->SetNumericValue(pProgress->GetNumericValue()
					+ ((input.key == EKeyCode::Left || input.key == EKeyCode::Down) ? -delta : delta));
				pProgress->DispatchEvent(EFairyGuiEventId::Changed);
			}
		}
	}
	if (pTarget == nullptr) return;
	SFairyGuiEvent event;
	event.id = input.type == FKeyInput::EType::Down ? EFairyGuiEventId::KeyDown : EFairyGuiEventId::KeyUp;
	event.keyCode = static_cast<uint16_t>(input.key);
	event.modifiers = input.modifiers;
	pTarget->DispatchEvent(event);
}

void CInputRouter::Process(const FTextInput& input)
{
	CGObject* pTarget = m_context.Focus().FocusedObject();
	if (pTarget == nullptr || input.codepoint == 0) return;
	SFairyGuiEvent event;
	event.id = EFairyGuiEventId::TextInput;
	event.codepoint = input.codepoint;
	pTarget->DispatchEvent(event);
}

void CInputRouter::Process(const FImeInput& input)
{
	auto* pTarget = dynamic_cast<CGTextInput*>(m_context.Focus().FocusedObject());
	if (pTarget != nullptr) pTarget->HandleIme(input);
}
}
