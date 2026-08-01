#include "ScrollPane.h"

#include "GComponent.h"
#include "GList.h"
#include "GScrollBar.h"
#include "../Controller/Controller.h"
#include "../Display/Container.h"

#include <algorithm>
#include <cmath>

namespace Cry::FairyGUI
{
namespace
{
constexpr float kPullReleaseSensitivity = 10.0f;
constexpr float kDragStartSensitivity = 5.0f;
}

CScrollPane::CScrollPane(CGComponent& owner)
	: m_owner(owner)
{
	m_downListener = owner.AddEventListenerEx(EFairyGuiEventId::PointerDown,
		&OnPointerDown, this, false, 0, false);
	m_moveListener = owner.AddEventListenerEx(EFairyGuiEventId::PointerMove,
		&OnPointerMove, this, false, 0, false);
	m_upListener = owner.AddEventListenerEx(EFairyGuiEventId::PointerUp,
		&OnPointerUp, this, false, 0, false);
	m_wheelListener = owner.AddEventListenerEx(EFairyGuiEventId::MouseWheel,
		&OnMouseWheel, this, false, 0, false);
	m_enterListener = owner.AddEventListenerEx(EFairyGuiEventId::PointerEnter,
		&OnPointerEnter, this, false, 0, false);
	m_leaveListener = owner.AddEventListenerEx(EFairyGuiEventId::PointerLeave,
		&OnPointerLeave, this, false, 0, false);
}

CScrollPane::~CScrollPane()
{
	m_owner.RemoveEventListener(m_downListener);
	m_owner.RemoveEventListener(m_moveListener);
	m_owner.RemoveEventListener(m_upListener);
	m_owner.RemoveEventListener(m_wheelListener);
	m_owner.RemoveEventListener(m_enterListener);
	m_owner.RemoveEventListener(m_leaveListener);
	if (m_inertiaTimer.IsValid()) m_owner.Context().Timers().Cancel(m_inertiaTimer);
}

Format::TResult<void> CScrollPane::Setup(const Format::FBufferView& data,
	const Format::FPackageData& packageData)
{
	Format::CByteBuffer buffer(data);
	buffer.SetVersion(packageData.header.version);
	buffer.SetStringTable(&packageData.stringTable);
	auto scrollType = buffer.ReadU8();
	auto display = buffer.ReadU8();
	auto flags = buffer.ReadI32();
	auto hasMargin = buffer.ReadBool();
	if (!scrollType || scrollType.Value() > 2 || !display || display.Value() > 3
		|| !flags || !hasMargin)
		return Format::TResult<void>::Failure(Format::MakeFuiError(
			Format::EFuiErrorCode::MalformedRecord, data.Offset(), "scroll pane header is invalid"));
	m_scrollType = scrollType.Value();
	m_scrollBarDisplay = display.Value();
	m_flags = flags.Value();
	if (hasMargin.Value())
	{
		auto top = buffer.ReadI32();
		auto bottom = buffer.ReadI32();
		auto left = buffer.ReadI32();
		auto right = buffer.ReadI32();
		if (!top || !bottom || !left || !right)
			return Format::TResult<void>::Failure(Format::MakeFuiError(
				Format::EFuiErrorCode::UnexpectedEnd, buffer.AbsoluteOffset(), "scroll bar margin is truncated"));
		m_scrollBarMargin = { static_cast<float>(left.Value()), static_cast<float>(top.Value()),
			static_cast<float>(right.Value()), static_cast<float>(bottom.Value()) };
	}
	auto verticalUrl = buffer.ReadStringRef();
	auto horizontalUrl = buffer.ReadStringRef();
	auto headerUrl = buffer.ReadStringRef();
	auto footerUrl = buffer.ReadStringRef();
	if (!verticalUrl || !horizontalUrl || !headerUrl || !footerUrl)
		return Format::TResult<void>::Failure(Format::MakeFuiError(
			Format::EFuiErrorCode::UnexpectedEnd, buffer.AbsoluteOffset(), "scroll pane resources are truncated"));
	m_verticalScrollBarUrl = verticalUrl.TakeValue();
	m_horizontalScrollBarUrl = horizontalUrl.TakeValue();
	m_headerUrl = headerUrl.TakeValue();
	m_footerUrl = footerUrl.TakeValue();
	m_snapToItem = (m_flags & 2) != 0;
	m_pageMode = (m_flags & 8) != 0;
	if ((m_flags & 16) != 0) m_touchEffect = true;
	else if ((m_flags & 32) != 0) m_touchEffect = false;
	if ((m_flags & 64) != 0) m_bouncebackEffect = true;
	else if ((m_flags & 128) != 0) m_bouncebackEffect = false;
	m_inertiaDisabled = (m_flags & 256) != 0;
	return Format::TResult<void>::Success();
}

void CScrollPane::SetContentSize(float width, float height)
{
	m_contentSize = { std::max(0.0f, width), std::max(0.0f, height) };
	ClampPosition();
	ApplyPosition();
	UpdateScrollBars();
}

void CScrollPane::SetBouncebackEffect(bool enabled)
{
	if (m_bouncebackEffect == enabled) return;
	m_bouncebackEffect = enabled;
	if (!enabled)
	{
		// A view can switch to a hard boundary while it is overscrolled or still
		// decelerating. Settle it immediately so no stale inertia later revives
		// the elastic motion.
		StopInertia(false);
	}
}

bool CScrollPane::AttachScrollBar(std::unique_ptr<CGScrollBar> scrollBar, bool vertical)
{
	if (!scrollBar || m_scrollBarDisplay == 3) return false;
	CGScrollBar* pBar = scrollBar.get();
	pBar->SetScrollPane(this, vertical);
	if (!m_owner.AddOverlay(std::move(scrollBar))) return false;
	if (vertical) m_pVerticalScrollBar = pBar;
	else m_pHorizontalScrollBar = pBar;
	m_owner.SetClipToBounds(IsClippingEnabled());
	UpdateScrollBars();
	return true;
}

bool CScrollPane::AttachRefreshBar(std::unique_ptr<CGComponent> refreshBar, bool header)
{
	if (!refreshBar) return false;
	CGComponent* pBar = refreshBar.get();
	pBar->SetVisible(false);
	if (!m_owner.AddOverlay(std::move(refreshBar))) return false;
	if (header) m_pHeader = pBar;
	else m_pFooter = pBar;
	UpdateRefreshBars();
	return true;
}

void CScrollPane::LockHeader(float size)
{
	size = std::max(0.0f, size);
	if (m_headerLockedSize == size) return;
	const bool horizontal = IsRefreshHorizontal();
	const float current = horizontal ? m_position.x : m_position.y;
	m_headerLockedSize = size;
	if (current <= 0.0f)
	{
		if (horizontal) m_position.x = -size;
		else m_position.y = -size;
		m_velocity = {};
		ApplyPosition();
		UpdateScrollBars();
	}
}

void CScrollPane::LockFooter(float size)
{
	size = std::max(0.0f, size);
	if (m_footerLockedSize == size) return;
	const bool horizontal = IsRefreshHorizontal();
	const FVec2 normalMaximum = MaximumPosition();
	const float current = horizontal ? m_position.x : m_position.y;
	const float normalEnd = horizontal ? normalMaximum.x : normalMaximum.y;
	m_footerLockedSize = size;
	if (current >= normalEnd)
	{
		const FVec2 settledMaximum = MaximumSettledPosition();
		if (horizontal) m_position.x = settledMaximum.x;
		else m_position.y = settledMaximum.y;
		m_velocity = {};
		ApplyPosition();
		UpdateScrollBars();
	}
}

void CScrollPane::UpdateScrollBars()
{
	const bool floating = (m_flags & 1024) != 0;
	const bool displayInDemand = (m_flags & 4) != 0;
	const bool displayAuto = m_scrollBarDisplay == 2;
	const float verticalWidth = m_pVerticalScrollBar != nullptr ? m_pVerticalScrollBar->Size().x : 0.0f;
	const float horizontalHeight = m_pHorizontalScrollBar != nullptr ? m_pHorizontalScrollBar->Size().y : 0.0f;
	const FVec2 viewSize = ViewSize();
	if (m_pVerticalScrollBar != nullptr)
	{
		const bool needed = m_contentSize.y > viewSize.y;
		m_pVerticalScrollBar->SetVisible((!displayInDemand || needed) && (!displayAuto || m_hover));
		m_pVerticalScrollBar->SetPosition((m_flags & 1) != 0 ? m_scrollBarMargin.left
			: m_owner.Size().x - verticalWidth - m_scrollBarMargin.right, m_scrollBarMargin.top);
		m_pVerticalScrollBar->SetSize(verticalWidth,
			std::max(0.0f, m_owner.Size().y - m_scrollBarMargin.top - m_scrollBarMargin.bottom
				- (floating ? 0.0f : horizontalHeight)));
		m_pVerticalScrollBar->SetDisplayPercent(m_contentSize.y > 0.0f
			? std::min(1.0f, viewSize.y / m_contentSize.y) : 1.0f);
		m_pVerticalScrollBar->SetScrollPercent(PercentY());
	}
	if (m_pHorizontalScrollBar != nullptr)
	{
		const bool needed = m_contentSize.x > viewSize.x;
		m_pHorizontalScrollBar->SetVisible((!displayInDemand || needed) && (!displayAuto || m_hover));
		m_pHorizontalScrollBar->SetPosition(m_scrollBarMargin.left,
			m_owner.Size().y - horizontalHeight - m_scrollBarMargin.bottom);
		m_pHorizontalScrollBar->SetSize(std::max(0.0f,
			m_owner.Size().x - m_scrollBarMargin.left - m_scrollBarMargin.right
				- (floating ? 0.0f : verticalWidth)), horizontalHeight);
		m_pHorizontalScrollBar->SetDisplayPercent(m_contentSize.x > 0.0f
			? std::min(1.0f, viewSize.x / m_contentSize.x) : 1.0f);
		m_pHorizontalScrollBar->SetScrollPercent(PercentX());
	}
}

FVec2 CScrollPane::ViewSize() const
{
	FVec2 result = { m_owner.Size().x - m_owner.Margin().left - m_owner.Margin().right,
		m_owner.Size().y - m_owner.Margin().top - m_owner.Margin().bottom };
	if ((m_flags & 1024) == 0)
	{
		if (m_pVerticalScrollBar != nullptr) result.x -= m_pVerticalScrollBar->Size().x;
		if (m_pHorizontalScrollBar != nullptr) result.y -= m_pHorizontalScrollBar->Size().y;
	}
	result.x = std::max(1.0f, result.x);
	result.y = std::max(1.0f, result.y);
	return result;
}

FVec2 CScrollPane::ContentOrigin() const
{
	float x = m_owner.Margin().left;
	if ((m_flags & 1) != 0 && (m_flags & 1024) == 0 && m_pVerticalScrollBar != nullptr)
		x += m_pVerticalScrollBar->Size().x;
	return { x, m_owner.Margin().top };
}

FRect CScrollPane::ClipRectangle() const
{
	const FVec2 origin = ContentOrigin();
	if (!DontClipMargin()) return { origin.x, origin.y, ViewSize().x, ViewSize().y };
	float left = (m_flags & 1) != 0 && (m_flags & 1024) == 0 && m_pVerticalScrollBar != nullptr
		? m_pVerticalScrollBar->Size().x : 0.0f;
	float right = (m_flags & 1) == 0 && (m_flags & 1024) == 0 && m_pVerticalScrollBar != nullptr
		? m_pVerticalScrollBar->Size().x : 0.0f;
	const float bottom = (m_flags & 1024) == 0 && m_pHorizontalScrollBar != nullptr
		? m_pHorizontalScrollBar->Size().y : 0.0f;
	return { left, 0.0f, std::max(0.0f, m_owner.Size().x - left - right),
		std::max(0.0f, m_owner.Size().y - bottom) };
}

void CScrollPane::ClampPosition()
{
	const FVec2 minimum = MinimumSettledPosition();
	const FVec2 maximum = MaximumSettledPosition();
	if (m_scrollType == 1) m_position.x = 0.0f;
	if (m_scrollType == 0) m_position.y = 0.0f;
	m_position.x = std::max(minimum.x, std::min(m_position.x, maximum.x));
	m_position.y = std::max(minimum.y, std::min(m_position.y, maximum.y));
}

FVec2 CScrollPane::MaximumPosition() const
{
	const FVec2 viewSize = ViewSize();
	return { std::max(0.0f, m_contentSize.x - viewSize.x),
		std::max(0.0f, m_contentSize.y - viewSize.y) };
}

FVec2 CScrollPane::MinimumSettledPosition() const
{
	FVec2 result;
	if (m_headerLockedSize > 0.0f)
	{
		if (IsRefreshHorizontal()) result.x = -m_headerLockedSize;
		else result.y = -m_headerLockedSize;
	}
	return result;
}

FVec2 CScrollPane::MaximumSettledPosition() const
{
	FVec2 result = MaximumPosition();
	if (m_footerLockedSize <= 0.0f) return result;
	const FVec2 viewSize = ViewSize();
	if (IsRefreshHorizontal())
	{
		result.x = result.x > 0.0f ? result.x + m_footerLockedSize
			: std::max(0.0f, m_contentSize.x + m_footerLockedSize - viewSize.x);
	}
	else
	{
		result.y = result.y > 0.0f ? result.y + m_footerLockedSize
			: std::max(0.0f, m_contentSize.y + m_footerLockedSize - viewSize.y);
	}
	return result;
}

void CScrollPane::ApplyPosition()
{
	const FVec2 origin = ContentOrigin();
	m_owner.ContentContainer()->SetPosition({ origin.x - m_position.x, origin.y - m_position.y });
	UpdateRefreshBars();
	m_owner.OnScrollPositionChanged(m_position);
}

void CScrollPane::ApplyDragPosition(float x, float y)
{
	if (m_scrollType == 1) x = 0.0f;
	if (m_scrollType == 0) y = 0.0f;
	const FVec2 maximum = MaximumPosition();
	auto elastic = [this](float value, float extent)
	{
		if (!m_bouncebackEffect) return std::max(0.0f, std::min(value, extent));
		if (value < 0.0f) return value * 0.5f;
		if (value > extent) return extent + (value - extent) * 0.5f;
		return value;
	};
	m_position = { elastic(x, maximum.x), elastic(y, maximum.y) };
	ApplyPosition();
	UpdateScrollBars();
}

void CScrollPane::StartInertia()
{
	if (m_inertiaDisabled)
	{
		StopInertia(true);
		return;
	}
	if (m_inertiaTimer.IsValid()) m_owner.Context().Timers().Cancel(m_inertiaTimer);
	m_inertiaTimer = m_owner.Context().Timers().Add(0.0f, 1.0f / 60.0f, 0,
		[this](SFairyGuiTimerHandle handle) { TickInertia(handle); }, m_owner.GetHandle());
}

void CScrollPane::StopInertia(bool snap)
{
	if (m_inertiaTimer.IsValid()) m_owner.Context().Timers().Cancel(m_inertiaTimer);
	m_inertiaTimer.Reset();
	m_hasInertiaTarget = false;
	ClampPosition();
	ApplyPosition();
	UpdateScrollBars();
	if (snap)
	{
		SnapToItem();
		// Page-mode panes may be moved exclusively through the drag/inertia
		// path, which bypasses SetPosition and therefore does not otherwise
		// publish the settled page to the bound controller.  The controller in
		// turn drives page indicators such as the three dots in the Bag demo.
		UpdatePageController();
	}
	if (m_scrollSessionActive)
	{
		m_scrollSessionActive = false;
		m_owner.DispatchEvent(EFairyGuiEventId::ScrollEnd);
	}
}

void CScrollPane::TickInertia(SFairyGuiTimerHandle handle)
{
	if (handle != m_inertiaTimer) return;
	const FVec2 minimum = MinimumSettledPosition();
	const FVec2 maximum = MaximumSettledPosition();
	const FVec2 clamped = m_hasInertiaTarget ? m_inertiaTarget
		: FVec2{ std::max(minimum.x, std::min(m_position.x, maximum.x)),
			std::max(minimum.y, std::min(m_position.y, maximum.y)) };
	const bool outside = clamped.x != m_position.x || clamped.y != m_position.y;
	if (outside)
	{
		m_velocity.x += (clamped.x - m_position.x) * 0.18f;
		m_velocity.y += (clamped.y - m_position.y) * 0.18f;
	}
	const float damping = outside ? 0.75f : 0.92f;
	m_velocity.x *= damping;
	m_velocity.y *= damping;
	m_position = m_position + m_velocity;
	if (!m_bouncebackEffect) ClampPosition();
	ApplyPosition();
	UpdateScrollBars();
	m_owner.DispatchEvent(EFairyGuiEventId::Scroll);
	const FVec2 updatedMinimum = MinimumSettledPosition();
	const FVec2 updatedMaximum = MaximumSettledPosition();
	const float outsideX = m_hasInertiaTarget ? std::fabs(m_position.x - m_inertiaTarget.x)
		: (m_position.x < updatedMinimum.x ? updatedMinimum.x - m_position.x
			: std::max(0.0f, m_position.x - updatedMaximum.x));
	const float outsideY = m_hasInertiaTarget ? std::fabs(m_position.y - m_inertiaTarget.y)
		: (m_position.y < updatedMinimum.y ? updatedMinimum.y - m_position.y
			: std::max(0.0f, m_position.y - updatedMaximum.y));
	if (std::fabs(m_velocity.x) < 0.05f && std::fabs(m_velocity.y) < 0.05f
		&& outsideX < 0.1f && outsideY < 0.1f)
		StopInertia(true);
}

void CScrollPane::SnapToItem()
{
	if (!m_snapToItem) return;
	const CGList* pList = dynamic_cast<const CGList*>(&m_owner);
	if (pList == nullptr || pList->ChildCount() == 0) return;
	const bool horizontal = m_scrollType == 0;
	float nearest = horizontal ? pList->ChildAt(0)->Position().x : pList->ChildAt(0)->Position().y;
	float distance = std::fabs((horizontal ? m_position.x : m_position.y) - nearest);
	for (size_t index = 1; index < pList->ChildCount(); ++index)
	{
		const CGObject* pChild = pList->ChildAt(index);
		const float candidate = horizontal ? pChild->Position().x : pChild->Position().y;
		const float candidateDistance = std::fabs((horizontal ? m_position.x : m_position.y) - candidate);
		if (candidateDistance < distance)
		{
			nearest = candidate;
			distance = candidateDistance;
		}
	}
	if (horizontal) SetPosition(nearest, m_position.y);
	else SetPosition(m_position.x, nearest);
}

void CScrollPane::SetPageController(CController* pController)
{
	m_pPageController = m_pageMode ? pController : nullptr;
	if (m_pPageController != nullptr)
		HandleControllerChanged(*m_pPageController);
}

void CScrollPane::HandleControllerChanged(CController& controller)
{
	if (!m_pageMode || m_pPageController != &controller || controller.SelectedIndex() < 0)
		return;
	const float page = static_cast<float>(controller.SelectedIndex());
	const FVec2 viewSize = ViewSize();
	if (m_scrollType == 0)
		SetPosition(page * viewSize.x, m_position.y, false);
	else
		SetPosition(m_position.x, page * viewSize.y, false);
}

void CScrollPane::UpdatePageController()
{
	if (!m_pageMode || m_pPageController == nullptr || m_pPageController->IsChanging())
		return;
	const FVec2 viewSize = ViewSize();
	const float extent = m_scrollType == 0 ? viewSize.x : viewSize.y;
	const float position = m_scrollType == 0 ? m_position.x : m_position.y;
	if (extent <= 0.0f) return;
	const int32_t page = static_cast<int32_t>(std::floor(position / extent + 0.5f));
	if (page >= 0 && static_cast<size_t>(page) < m_pPageController->PageCount()
		&& page != m_pPageController->SelectedIndex())
	{
		m_pPageController->SetSelectedIndex(page);
	}
}

void CScrollPane::SetPosition(float x, float y, bool dispatchEvent)
{
	const FVec2 previous = m_position;
	m_position = { x, y };
	ClampPosition();
	ApplyPosition();
	UpdateScrollBars();
	UpdatePageController();
	if (dispatchEvent && (previous.x != m_position.x || previous.y != m_position.y))
	{
		m_owner.DispatchEvent(EFairyGuiEventId::Changed);
		m_owner.DispatchEvent(EFairyGuiEventId::Scroll);
	}
}

void CScrollPane::ScrollBy(float deltaX, float deltaY)
{
	SetPosition(m_position.x + deltaX, m_position.y + deltaY);
}

void CScrollPane::SetPercentX(float percent)
{
	const float maximum = std::max(0.0f, m_contentSize.x - ViewSize().x);
	SetPosition(std::max(0.0f, std::min(1.0f, percent)) * maximum, m_position.y);
}

void CScrollPane::SetPercentY(float percent)
{
	const float maximum = std::max(0.0f, m_contentSize.y - ViewSize().y);
	SetPosition(m_position.x, std::max(0.0f, std::min(1.0f, percent)) * maximum);
}

void CScrollPane::ScrollToView(const FRect& rectangle)
{
	const FVec2 viewSize = ViewSize();
	float x = m_position.x;
	float y = m_position.y;
	if (rectangle.x < x) x = rectangle.x;
	else if (rectangle.x + rectangle.width > x + viewSize.x)
		x = rectangle.x + rectangle.width - viewSize.x;
	if (rectangle.y < y) y = rectangle.y;
	else if (rectangle.y + rectangle.height > y + viewSize.y)
		y = rectangle.y + rectangle.height - viewSize.y;
	SetPosition(x, y);
}

float CScrollPane::PercentX() const
{
	const float maximum = std::max(0.0f, m_contentSize.x - ViewSize().x);
	return maximum > 0.0f ? std::max(0.0f, std::min(1.0f, m_position.x / maximum)) : 0.0f;
}

float CScrollPane::PercentY() const
{
	const float maximum = std::max(0.0f, m_contentSize.y - ViewSize().y);
	return maximum > 0.0f ? std::max(0.0f, std::min(1.0f, m_position.y / maximum)) : 0.0f;
}

void CScrollPane::OnPointerDown(SFairyGuiEvent& event, void* pUserData)
{
	auto* pane = static_cast<CScrollPane*>(pUserData);
	if (!pane->m_touchEffect) return;
	// Match FairyGUI's captureTouch semantics: once a gesture begins inside a
	// scroll pane, route subsequent move/up events to the pane itself instead
	// of leaving capture on the deepest list item that happened to be hit.
	// Virtual lists can recycle that item while scrolling, and child controls
	// are also allowed to stop bubbling pointer events.
	// The innermost scroll pane captures first. Ancestor panes still initialize
	// the gesture and receive its events through bubbling, but must not replace
	// that capture before the movement direction is known.
	if (!event.pointerCaptureClaimed) event.CapturePointer();
	if (pane->m_inertiaTimer.IsValid()) pane->StopInertia(false);
	pane->m_dragging = true;
	pane->m_dragStarted = false;
	pane->m_dragPointer = event.pointerId;
	pane->m_dragStart = { event.stageX, event.stageY };
	pane->m_lastPointer = pane->m_dragStart;
	pane->m_velocity = {};
	pane->m_dragOrigin = pane->m_position;
	pane->m_scrollSessionActive = false;
}

void CScrollPane::OnPointerMove(SFairyGuiEvent& event, void* pUserData)
{
	auto* pane = static_cast<CScrollPane*>(pUserData);
	if (!pane->m_dragging || pane->m_dragPointer != event.pointerId) return;
	const FVec2 current = { event.stageX, event.stageY };
	if (!pane->m_dragStarted)
	{
		const float deltaX = current.x - pane->m_dragStart.x;
		const float deltaY = current.y - pane->m_dragStart.y;
		const float absoluteX = std::fabs(deltaX);
		const float absoluteY = std::fabs(deltaY);
		if (std::max(absoluteX, absoluteY) < kDragStartSensitivity) return;

		const bool acceptsDirection = pane->m_scrollType == 2
			|| (pane->m_scrollType == 0 && absoluteX >= absoluteY)
			|| (pane->m_scrollType == 1 && absoluteY > absoluteX);
		if (!acceptsDirection || event.pointerCaptureClaimed)
		{
			// A nested pane owns this gesture, or this pane scrolls on the other
			// axis. Cancel locally so a later hover move cannot revive the drag.
			pane->m_dragging = false;
			pane->m_velocity = {};
			return;
		}
		pane->m_dragStarted = true;
		event.CapturePointer();
	}
	pane->m_velocity = pane->m_lastPointer - current;
	pane->m_lastPointer = current;
	pane->ApplyDragPosition(pane->m_dragOrigin.x - (event.stageX - pane->m_dragStart.x),
		pane->m_dragOrigin.y - (event.stageY - pane->m_dragStart.y));
	pane->m_scrollSessionActive = true;
	pane->m_owner.DispatchEvent(EFairyGuiEventId::Scroll);
}

void CScrollPane::OnPointerUp(SFairyGuiEvent& event, void* pUserData)
{
	auto* pane = static_cast<CScrollPane*>(pUserData);
	if (pane->m_dragging && pane->m_dragPointer == event.pointerId)
	{
		pane->m_dragging = false;
		const bool dragStarted = pane->m_dragStarted;
		pane->m_dragStarted = false;
		if (!dragStarted)
		{
			pane->m_velocity = {};
			return;
		}
		const bool horizontal = pane->IsRefreshHorizontal();
		const FVec2 maximum = pane->MaximumPosition();
		const float position = horizontal ? pane->m_position.x : pane->m_position.y;
		const float normalMaximum = horizontal ? maximum.x : maximum.y;
		const bool outsideStart = position < 0.0f;
		const bool outsideEnd = position > normalMaximum;
		if (position < -kPullReleaseSensitivity)
			pane->m_owner.DispatchEvent(EFairyGuiEventId::PullDownRelease);
		else if (position > normalMaximum + kPullReleaseSensitivity)
			pane->m_owner.DispatchEvent(EFairyGuiEventId::PullUpRelease);
		if (outsideStart || outsideEnd)
		{
			const FVec2 minimum = pane->MinimumSettledPosition();
			const FVec2 settledMaximum = pane->MaximumSettledPosition();
			pane->m_inertiaTarget = {
				std::max(minimum.x, std::min(pane->m_position.x, settledMaximum.x)),
				std::max(minimum.y, std::min(pane->m_position.y, settledMaximum.y)) };
			pane->m_hasInertiaTarget = true;
			pane->m_velocity = {};
		}
		pane->StartInertia();
	}
}

void CScrollPane::OnMouseWheel(SFairyGuiEvent& event, void* pUserData)
{
	auto* pane = static_cast<CScrollPane*>(pUserData);
	if (pane->m_scrollBarDisplay == 3) return;
	const float delta = -event.wheelDelta * 0.25f;
	if (pane->m_scrollType == 0) pane->ScrollBy(delta, 0.0f);
	else pane->ScrollBy(0.0f, delta);
	pane->m_owner.DispatchEvent(EFairyGuiEventId::ScrollEnd);
	event.PreventDefault();
}

void CScrollPane::OnPointerEnter(SFairyGuiEvent&, void* pUserData)
{
	auto* pane = static_cast<CScrollPane*>(pUserData);
	pane->m_hover = true;
	pane->UpdateScrollBars();
}

void CScrollPane::OnPointerLeave(SFairyGuiEvent&, void* pUserData)
{
	auto* pane = static_cast<CScrollPane*>(pUserData);
	pane->m_hover = false;
	pane->UpdateScrollBars();
}

void CScrollPane::UpdateRefreshBars()
{
	const FVec2 origin = ContentOrigin();
	const FVec2 maximum = MaximumPosition();
	const FVec2 viewSize = ViewSize();
	const bool horizontal = IsRefreshHorizontal();
	const float position = horizontal ? m_position.x : m_position.y;
	const float normalMaximum = horizontal ? maximum.x : maximum.y;
	if (m_pHeader != nullptr)
	{
		const float extent = std::max(0.0f, -position);
		const bool visible = extent > 0.0f;
		m_pHeader->SetVisible(visible);
		m_pHeader->SetPosition(origin.x, origin.y);
		if (visible)
		{
			const FVec2 previousSize = m_pHeader->Size();
			if (horizontal) m_pHeader->SetSize(extent, viewSize.y);
			else m_pHeader->SetSize(viewSize.x, extent);
			if (m_pHeader->Size().x != previousSize.x || m_pHeader->Size().y != previousSize.y)
				m_pHeader->ResolveRelations();
		}
	}
	if (m_pFooter != nullptr)
	{
		const float extent = std::max(0.0f, position - normalMaximum);
		const bool visible = extent > 0.0f || (normalMaximum == 0.0f && m_footerLockedSize > 0.0f);
		m_pFooter->SetVisible(visible);
		if (visible)
		{
			const FVec2 previousSize = m_pFooter->Size();
			const float visibleExtent = extent > 0.0f ? extent
				: std::min(m_footerLockedSize, horizontal ? m_contentSize.x : m_contentSize.y);
			if (horizontal)
			{
				m_pFooter->SetPosition(origin.x + viewSize.x - visibleExtent, origin.y);
				m_pFooter->SetSize(visibleExtent, viewSize.y);
			}
			else
			{
				m_pFooter->SetPosition(origin.x, origin.y + viewSize.y - visibleExtent);
				m_pFooter->SetSize(viewSize.x, visibleExtent);
			}
			if (m_pFooter->Size().x != previousSize.x || m_pFooter->Size().y != previousSize.y)
				m_pFooter->ResolveRelations();
		}
	}
}
}
