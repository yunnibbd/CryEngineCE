#include "DragDropManager.h"

#include "../Controls/GComponent.h"
#include "../Controls/GObject.h"
#include "../Foundation/UIContext.h"

namespace Cry::FairyGUI
{
CDragDropManager::CDragDropManager(CUIContext& context, CGComponent& root)
	: m_context(context)
	, m_root(root)
{
}

CGObject* CDragDropManager::Resolve(SFairyGuiObjectHandle handle) const
{
	return m_context.Objects().ResolveAs<CGObject>(handle);
}

void CDragDropManager::Dispatch(SFairyGuiObjectHandle target, EFairyGuiEventId eventId,
	SFairyGuiObjectHandle dragSource, const FPointerInput& input)
{
	CGObject* pTarget = Resolve(target);
	if (pTarget == nullptr) return;
	const FVec2 stagePosition = m_root.DisplayObject()->GlobalToLocal(input.screenPosition);
	SFairyGuiEvent event;
	event.id = eventId;
	event.dragSource = dragSource;
	event.stageX = stagePosition.x;
	event.stageY = stagePosition.y;
	event.pointerId = input.pointerId;
	event.modifiers = input.modifiers;
	pTarget->DispatchEvent(event);
}

bool CDragDropManager::StartDrag(SFairyGuiObjectHandle source,
	SFairyGuiObjectHandle visualAgent, uint32_t pointerId, const FVec2& screenPosition,
	const FVec2& grabOffset)
{
	Cancel();
	CGObject* pSource = Resolve(source);
	CGObject* pAgent = Resolve(visualAgent);
	if (pSource == nullptr || pAgent == nullptr || pAgent->Parent() != &m_root) return false;
	m_source = source;
	m_agent = visualAgent;
	m_pointerId = pointerId;
	m_grabOffset = grabOffset;
	m_agentWasTouchable = pAgent->IsTouchable();
	m_agentWasVisible = pAgent->IsVisible();
	pAgent->SetTouchable(false);
	pAgent->SetVisible(true);
	OnPointerMove({ FPointerInput::EType::Move, pointerId, screenPosition });
	FPointerInput start;
	start.type = FPointerInput::EType::Down;
	start.pointerId = pointerId;
	start.screenPosition = screenPosition;
	Dispatch(source, EFairyGuiEventId::DragStart, source, start);
	return Resolve(m_source) != nullptr;
}

void CDragDropManager::RestoreAgent()
{
	if (CGObject* pAgent = Resolve(m_agent))
	{
		pAgent->SetTouchable(m_agentWasTouchable);
		pAgent->SetVisible(m_agentWasVisible);
	}
}

void CDragDropManager::Cancel()
{
	RestoreAgent();
	m_source.Reset();
	m_agent.Reset();
	m_pointerId = 0;
}

void CDragDropManager::Cancel(uint32_t pointerId)
{
	if (IsDragging(pointerId)) Cancel();
}

void CDragDropManager::OnPointerMove(const FPointerInput& input)
{
	if (!IsDragging(input.pointerId)) return;
	CGObject* pAgent = Resolve(m_agent);
	CGObject* pSource = Resolve(m_source);
	if (pAgent == nullptr || pSource == nullptr)
	{
		Cancel();
		return;
	}
	const FVec2 rootPosition = m_root.DisplayObject()->GlobalToLocal(input.screenPosition);
	pAgent->SetPosition(rootPosition.x - m_grabOffset.x, rootPosition.y - m_grabOffset.y);
	Dispatch(m_source, EFairyGuiEventId::DragMove, m_source, input);
}

void CDragDropManager::OnPointerUp(SFairyGuiObjectHandle dropTarget,
	const FPointerInput& input)
{
	if (!IsDragging(input.pointerId)) return;
	const SFairyGuiObjectHandle source = m_source;
	RestoreAgent();
	m_source.Reset();
	m_agent.Reset();
	Dispatch(source, EFairyGuiEventId::DragEnd, source, input);
	if (Resolve(source) != nullptr && Resolve(dropTarget) != nullptr)
		Dispatch(dropTarget, EFairyGuiEventId::Drop, source, input);
	m_pointerId = 0;
}
}
