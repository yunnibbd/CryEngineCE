#include "GScrollBar.h"

#include "ScrollPane.h"
#include "../../Format/ByteBuffer.h"

#include <algorithm>
#include <cmath>

namespace Cry::FairyGUI
{
void CGScrollBar::SetScrollPane(CScrollPane* pTarget, bool vertical)
{
	m_pTarget = pTarget;
	m_vertical = vertical;
}

void CGScrollBar::SetDisplayPercent(float percent)
{
	if (m_pGrip == nullptr || m_pBar == nullptr) return;
	percent = std::max(0.0f, std::min(1.0f, percent));
	if (!m_fixedGripSize)
	{
		if (m_vertical) m_pGrip->SetSize(m_pGrip->Size().x, std::round(m_pBar->Size().y * percent));
		else m_pGrip->SetSize(std::round(m_pBar->Size().x * percent), m_pGrip->Size().y);
	}
	SetScrollPercent(m_vertical && m_pTarget != nullptr ? m_pTarget->PercentY()
		: (m_pTarget != nullptr ? m_pTarget->PercentX() : 0.0f));
}

void CGScrollBar::SetScrollPercent(float percent)
{
	if (m_pGrip == nullptr || m_pBar == nullptr) return;
	percent = std::max(0.0f, std::min(1.0f, percent));
	if (m_vertical)
	{
		const float range = std::max(0.0f, m_pBar->Size().y - m_pGrip->Size().y);
		m_pGrip->SetPosition(m_pGrip->Position().x, m_pBar->Position().y + range * percent);
	}
	else
	{
		const float range = std::max(0.0f, m_pBar->Size().x - m_pGrip->Size().x);
		m_pGrip->SetPosition(m_pBar->Position().x + range * percent, m_pGrip->Position().y);
	}
}

float CGScrollBar::MinimumSize() const
{
	if (m_vertical)
		return (m_pArrowOne != nullptr ? m_pArrowOne->Size().y : 0.0f)
			+ (m_pArrowTwo != nullptr ? m_pArrowTwo->Size().y : 0.0f);
	return (m_pArrowOne != nullptr ? m_pArrowOne->Size().x : 0.0f)
		+ (m_pArrowTwo != nullptr ? m_pArrowTwo->Size().x : 0.0f);
}

Format::TResult<void> CGScrollBar::SetupComponentExtension(const Format::FBufferView& data,
	const Format::FPackageData& packageData)
{
	if (data.IsValid())
	{
		Format::CByteBuffer buffer(data);
		buffer.SetVersion(packageData.header.version);
		buffer.SetStringTable(&packageData.stringTable);
		auto fixedGripSize = buffer.ReadBool();
		if (!fixedGripSize) return Format::TResult<void>::Failure(fixedGripSize.Error());
		m_fixedGripSize = fixedGripSize.Value();
	}
	m_pGrip = FindChildByName("grip");
	m_pBar = FindChildByName("bar");
	m_pArrowOne = FindChildByName("arrow1");
	m_pArrowTwo = FindChildByName("arrow2");
	if (!m_listenersInstalled)
	{
		AddEventListener(EFairyGuiEventId::PointerDown, &OnBarPointerDown, this);
		if (m_pGrip != nullptr)
		{
			m_pGrip->AddEventListener(EFairyGuiEventId::PointerDown, &OnGripPointerDown, this);
			m_pGrip->AddEventListener(EFairyGuiEventId::PointerMove, &OnGripPointerMove, this);
			m_pGrip->AddEventListener(EFairyGuiEventId::PointerUp, &OnGripPointerUp, this);
		}
		if (m_pArrowOne != nullptr) m_pArrowOne->AddEventListener(EFairyGuiEventId::PointerDown, &OnArrowOne, this);
		if (m_pArrowTwo != nullptr) m_pArrowTwo->AddEventListener(EFairyGuiEventId::PointerDown, &OnArrowTwo, this);
		m_listenersInstalled = true;
	}
	return Format::TResult<void>::Success();
}

void CGScrollBar::OnBarPointerDown(SFairyGuiEvent& event, void* pUserData)
{
	auto* bar = static_cast<CGScrollBar*>(pUserData);
	if (bar->m_pTarget == nullptr || bar->m_pGrip == nullptr
		|| event.target == bar->m_pGrip->GetHandle()) return;
	const FVec2 point = bar->DisplayObject()->GlobalToLocal({ event.stageX, event.stageY });
	if (bar->m_vertical)
		bar->m_pTarget->ScrollBy(0.0f, point.y < bar->m_pGrip->Position().y ? -80.0f : 80.0f);
	else bar->m_pTarget->ScrollBy(point.x < bar->m_pGrip->Position().x ? -80.0f : 80.0f, 0.0f);
	event.StopPropagation();
}

void CGScrollBar::OnGripPointerDown(SFairyGuiEvent& event, void* pUserData)
{
	auto* bar = static_cast<CGScrollBar*>(pUserData);
	bar->m_dragging = true;
	const FVec2 point = bar->DisplayObject()->GlobalToLocal({ event.stageX, event.stageY });
	bar->m_dragOffset = point - bar->m_pGrip->Position();
	event.StopPropagation();
}

void CGScrollBar::OnGripPointerMove(SFairyGuiEvent& event, void* pUserData)
{
	auto* bar = static_cast<CGScrollBar*>(pUserData);
	if (!bar->m_dragging || bar->m_pTarget == nullptr || bar->m_pBar == nullptr || bar->m_pGrip == nullptr) return;
	const FVec2 point = bar->DisplayObject()->GlobalToLocal({ event.stageX, event.stageY });
	if (bar->m_vertical)
	{
		const float range = bar->m_pBar->Size().y - bar->m_pGrip->Size().y;
		bar->m_pTarget->SetPercentY(range > 0.0f ? (point.y - bar->m_dragOffset.y - bar->m_pBar->Position().y) / range : 0.0f);
		bar->SetScrollPercent(bar->m_pTarget->PercentY());
	}
	else
	{
		const float range = bar->m_pBar->Size().x - bar->m_pGrip->Size().x;
		bar->m_pTarget->SetPercentX(range > 0.0f ? (point.x - bar->m_dragOffset.x - bar->m_pBar->Position().x) / range : 0.0f);
		bar->SetScrollPercent(bar->m_pTarget->PercentX());
	}
	event.StopPropagation();
}

void CGScrollBar::OnGripPointerUp(SFairyGuiEvent& event, void* pUserData)
{
	static_cast<CGScrollBar*>(pUserData)->m_dragging = false;
	event.StopPropagation();
}

void CGScrollBar::OnArrowOne(SFairyGuiEvent& event, void* pUserData)
{
	auto* bar = static_cast<CGScrollBar*>(pUserData);
	if (bar->m_pTarget != nullptr) bar->m_vertical ? bar->m_pTarget->ScrollBy(0.0f, -20.0f)
		: bar->m_pTarget->ScrollBy(-20.0f, 0.0f);
	event.StopPropagation();
}

void CGScrollBar::OnArrowTwo(SFairyGuiEvent& event, void* pUserData)
{
	auto* bar = static_cast<CGScrollBar*>(pUserData);
	if (bar->m_pTarget != nullptr) bar->m_vertical ? bar->m_pTarget->ScrollBy(0.0f, 20.0f)
		: bar->m_pTarget->ScrollBy(20.0f, 0.0f);
	event.StopPropagation();
}
}
