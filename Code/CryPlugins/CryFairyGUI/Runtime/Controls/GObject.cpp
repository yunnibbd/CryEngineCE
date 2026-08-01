#include "GObject.h"

#include "GComponent.h"
#include "GRoot.h"
#include "GGroup.h"
#include "../Layout/Relations.h"
#include "../Gears/Gear.h"

#include <algorithm>
#include <vector>

namespace Cry::FairyGUI
{
SFairyGuiObjectHandle CGObject::GetParent() const
{
	return m_pParent != nullptr ? m_pParent->GetHandle() : SFairyGuiObjectHandle{};
}

bool CGObject::BringToFront()
{
	return m_pParent != nullptr && m_pParent->ChildCount() > 0
		&& m_pParent->SetChildIndex(this, m_pParent->ChildCount() - 1);
}

CGObject::CGObject(CUIContext& context, EObjectType type, std::shared_ptr<CDisplayObject> displayObject)
	: m_context(context)
	, m_handle(context.Objects().Insert(this))
	, m_type(type)
	, m_displayObject(std::move(displayObject))
{
	m_relations = std::make_unique<CRelations>(*this);
	if (m_displayObject)
	{
		m_displayObject->SetOwner(this);
	}
}

CGObject::~CGObject()
{
	Dispose();
}

void CGObject::SetId(std::string id)
{
	if (m_id == id)
		return;
	std::string previousId = std::move(m_id);
	m_id = std::move(id);
	if (m_pParent != nullptr)
		m_pParent->OnChildIdChanged(*this, previousId);
}

void CGObject::SetName(std::string name)
{
	m_name = std::move(name);
	if (m_displayObject)
	{
		m_displayObject->SetName(m_name);
	}
}

void CGObject::SetVisible(bool visible)
{
	m_visible = visible;
	if (m_displayObject)
	{
		const bool gearVisible = m_gearVisibleCondition == 0
			? m_gearVisiblePrimary && m_gearVisibleSecondary
			: m_gearVisiblePrimary || m_gearVisibleSecondary;
		m_displayObject->SetVisible(visible && m_groupVisible
			&& (gearVisible || !m_displayLocks.empty()));
	}
}

void CGObject::SetGroup(CGGroup* pGroup)
{
	m_pGroup = pGroup;
	SetGroupVisible(pGroup == nullptr || pGroup->IsVisible());
}

void CGObject::SetGroupVisible(bool visible)
{
	m_groupVisible = visible;
	SetVisible(m_visible);
}

void CGObject::HandleControllerChanged(CController& controller)
{
	for (const std::unique_ptr<CGear>& gear : m_gears)
	{
		if (gear->UsesController(controller))
		{
			gear->Apply();
		}
	}
}

const std::string& CGObject::GetText() const
{
	static const std::string empty;
	return empty;
}

const std::string& CGObject::GetIcon() const
{
	static const std::string empty;
	return empty;
}

bool CGObject::AddGear(std::unique_ptr<CGear> gear)
{
	if (!gear)
	{
		return false;
	}
	for (const std::unique_ptr<CGear>& existing : m_gears)
	{
		if (existing->Type() == gear->Type())
		{
			return false;
		}
	}
	m_gears.push_back(std::move(gear));
	return true;
}

void CGObject::SetGearVisible(uint32_t slot, bool visible, uint8_t condition)
{
	if (slot == 0)
	{
		m_gearVisiblePrimary = visible;
	}
	else
	{
		m_gearVisibleSecondary = visible;
		m_gearVisibleCondition = condition;
	}
	SetVisible(m_visible);
}

uint32_t CGObject::AddDisplayLock()
{
	uint32_t token = m_nextDisplayLock++;
	if (token == 0)
	{
		token = m_nextDisplayLock++;
	}
	m_displayLocks.push_back(token);
	SetVisible(m_visible);
	return token;
}

bool CGObject::ReleaseDisplayLock(uint32_t token)
{
	const auto lock = std::find(m_displayLocks.begin(), m_displayLocks.end(), token);
	if (lock == m_displayLocks.end())
	{
		return false;
	}
	m_displayLocks.erase(lock);
	SetVisible(m_visible);
	return true;
}

void CGObject::SetPosition(float x, float y)
{
	if (m_displayObject)
	{
		m_displayObject->SetPosition({ x, y });
	}
}

float CGObject::XMin() const
{
	return PivotAsAnchor() ? Position().x - Size().x * Pivot().x : Position().x;
}

float CGObject::YMin() const
{
	return PivotAsAnchor() ? Position().y - Size().y * Pivot().y : Position().y;
}

void CGObject::SetXMin(float value)
{
	SetPosition(PivotAsAnchor() ? value + Size().x * Pivot().x : value, Position().y);
}

void CGObject::SetYMin(float value)
{
	SetPosition(Position().x, PivotAsAnchor() ? value + Size().y * Pivot().y : value);
}

void CGObject::SetSize(float width, float height)
{
	if (m_displayObject)
	{
		width = std::max(width, m_minWidth);
		height = std::max(height, m_minHeight);
		if (m_maxWidth > 0.0f) width = std::min(width, m_maxWidth);
		if (m_maxHeight > 0.0f) height = std::min(height, m_maxHeight);
		const FVec2 oldSize = m_displayObject->Size();
		if (!m_displayObject->PivotAsAnchor())
		{
			const FVec2 pivot = m_displayObject->Pivot();
			if (pivot.x != 0.0f || pivot.y != 0.0f)
			{
				const FVec2 oldPosition = m_displayObject->Position();
				m_displayObject->SetPosition({ oldPosition.x - pivot.x * (width - oldSize.x),
					oldPosition.y - pivot.y * (height - oldSize.y) });
			}
		}
		m_displayObject->SetSize({ width, height });
	}
}

void CGObject::SetSizeLimits(float minWidth, float maxWidth, float minHeight, float maxHeight)
{
	m_minWidth = std::max(0.0f, minWidth);
	m_minHeight = std::max(0.0f, minHeight);
	m_maxWidth = maxWidth > 0.0f ? std::max(maxWidth, m_minWidth) : 0.0f;
	m_maxHeight = maxHeight > 0.0f ? std::max(maxHeight, m_minHeight) : 0.0f;
	if (m_displayObject)
	{
		const FVec2 current = m_displayObject->Size();
		SetSize(current.x, current.y);
	}
}

void CGObject::SetScale(float x, float y)
{
	if (m_displayObject)
	{
		m_displayObject->SetScale({ x, y });
	}
}

void CGObject::SetRotation(float degrees)
{
	if (m_displayObject)
	{
		m_displayObject->SetRotation(degrees);
	}
}

void CGObject::SetPivot(float x, float y, bool asAnchor)
{
	if (m_displayObject)
	{
		m_displayObject->SetPivot({ x, y }, asAnchor);
	}
}

void CGObject::SetAlpha(float alpha)
{
	if (m_displayObject)
	{
		m_displayObject->SetAlpha(alpha);
	}
}

void CGObject::SetTouchable(bool touchable)
{
	if (m_displayObject)
	{
		m_displayObject->SetTouchable(touchable);
	}
}

void CGObject::SetBlendMode(EBlendMode blendMode)
{
	if (m_displayObject)
	{
		m_displayObject->SetBlendMode(blendMode);
	}
}

bool CGObject::SetControllerPage(const char* controller, const char* page)
{
	(void)controller;
	(void)page;
	return false;
}

SFairyGuiTransitionHandle CGObject::PlayTransition(const char* name, uint32_t repeatCount)
{
	(void)name;
	(void)repeatCount;
	return {};
}

void CGObject::StopTransition(SFairyGuiTransitionHandle transition)
{
	(void)transition;
}

SFairyGuiListenerHandle CGObject::AddEventListener(EFairyGuiEventId eventId,
	FairyGuiEventCallback callback, void* pUserData)
{
	return AddEventListenerEx(eventId, callback, pUserData, false, 0, false);
}

SFairyGuiListenerHandle CGObject::AddEventListenerEx(EFairyGuiEventId eventId,
	FairyGuiEventCallback callback, void* pUserData, bool capture, int32_t priority, bool once)
{
	return m_disposed ? SFairyGuiListenerHandle{}
		: m_events.AddListener(eventId, callback, pUserData, capture, priority, once);
}

void CGObject::RemoveEventListener(SFairyGuiListenerHandle listener)
{
	m_events.RemoveListener(listener);
}

void CGObject::Dispose()
{
	if (m_disposed)
	{
		return;
	}
	m_context.Focus().OnObjectDisposing(*this);
	m_context.Timers().CancelTarget(m_handle);
	m_context.Tweens().KillTarget(m_handle);
	m_disposed = true;
	OnDispose();
	DetachFromParent();
	m_events.RemoveAllListeners();
	m_gears.clear();
	m_displayLocks.clear();
	m_relations.reset();
	m_packageOwner.reset();
	if (m_displayObject)
	{
		m_displayObject->SetOwner(nullptr);
	}
	if (m_handle.IsValid())
	{
		m_context.Objects().Remove(m_handle);
		m_handle.Reset();
	}
	m_displayObject.reset();
}

bool CGObject::DispatchEvent(SFairyGuiEvent& event)
{
	if (m_disposed)
	{
		return false;
	}
	event.target = m_handle;
	std::vector<SFairyGuiObjectHandle> path;
	for (CGObject* pObject = this; pObject != nullptr; pObject = pObject->Parent())
	{
		path.push_back(pObject->GetHandle());
	}

	event.phase = EFairyGuiEventPhase::Capture;
	for (auto iterator = path.rbegin(); iterator != path.rend() && !event.propagationStopped; ++iterator)
	{
		CGObject* pObject = m_context.Objects().ResolveAs<CGObject>(*iterator);
		if (pObject == nullptr || pObject == this)
		{
			continue;
		}
		event.currentTarget = pObject->GetHandle();
		event.immediatePropagationStopped = false;
		pObject->m_events.DispatchLocal(event, true);
	}

	if (!event.propagationStopped && !m_disposed)
	{
		event.phase = EFairyGuiEventPhase::Target;
		event.currentTarget = m_handle;
		event.immediatePropagationStopped = false;
		m_events.DispatchLocal(event, true);
		if (!event.immediatePropagationStopped)
		{
			m_events.DispatchLocal(event, false);
		}
	}

	event.phase = EFairyGuiEventPhase::Bubble;
	for (size_t index = 1; index < path.size() && !event.propagationStopped; ++index)
	{
		CGObject* pObject = m_context.Objects().ResolveAs<CGObject>(path[index]);
		if (pObject == nullptr)
		{
			continue;
		}
		event.currentTarget = pObject->GetHandle();
		event.immediatePropagationStopped = false;
		pObject->m_events.DispatchLocal(event, false);
	}
	return event.defaultPrevented;
}

bool CGObject::DispatchEvent(EFairyGuiEventId eventId)
{
	SFairyGuiEvent event;
	event.id = eventId;
	return DispatchEvent(event);
}

void CGObject::DetachFromParent()
{
	if (m_pParent != nullptr)
	{
		m_pParent->DetachChild(this);
	}
}

void CGObject::SetTooltip(std::string value)
{
	m_tooltip = std::move(value);
	if (m_tooltip.empty())
	{
		RemoveEventListener(m_tooltipEnterListener);
		RemoveEventListener(m_tooltipLeaveListener);
		m_tooltipEnterListener = {};
		m_tooltipLeaveListener = {};
		return;
	}
	if (!m_tooltipEnterListener.IsValid())
		m_tooltipEnterListener = AddEventListener(EFairyGuiEventId::PointerEnter, &OnTooltipEnter, this);
	if (!m_tooltipLeaveListener.IsValid())
		m_tooltipLeaveListener = AddEventListener(EFairyGuiEventId::PointerLeave, &OnTooltipLeave, this);
}

void CGObject::OnTooltipEnter(SFairyGuiEvent&, void* pUserData)
{
	auto* object = static_cast<CGObject*>(pUserData);
	if (CGRoot* root = CGRoot::FindFor(object)) root->ShowTooltips(object->m_tooltip, object);
}

void CGObject::OnTooltipLeave(SFairyGuiEvent&, void* pUserData)
{
	auto* object = static_cast<CGObject*>(pUserData);
	if (CGRoot* root = CGRoot::FindFor(object)) root->HideTooltips();
}
}
