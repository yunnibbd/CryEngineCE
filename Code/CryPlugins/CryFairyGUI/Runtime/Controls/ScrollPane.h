#pragma once

#include "../../Format/OwnedBuffer.h"
#include "../../Format/ByteBuffer.h"
#include "../../Format/PackageData.h"
#include "../../Format/Result.h"
#include "../../Interface/FairyGuiEvents.h"
#include "../Foundation/UIMath.h"
#include "../Animation/TimerScheduler.h"

#include <cstdint>
#include <memory>
#include <string>

namespace Cry::FairyGUI
{
class CGComponent;
class CGScrollBar;
class CController;

class CScrollPane
{
public:
	explicit CScrollPane(CGComponent& owner);
	~CScrollPane();
	Format::TResult<void> Setup(const Format::FBufferView& data,
		const Format::FPackageData& packageData);
	void SetContentSize(float width, float height);
	void SetPosition(float x, float y, bool dispatchEvent = true);
	void ScrollBy(float deltaX, float deltaY);
	void SetPercentX(float percent);
	void SetPercentY(float percent);
	void ScrollToView(const FRect& rectangle);
	void SetBouncebackEffect(bool enabled);
	float PercentX() const;
	float PercentY() const;
	const FVec2& Position() const { return m_position; }
	const FVec2& ContentSize() const { return m_contentSize; }
	FVec2 ViewSize() const;
	bool IsPageMode() const { return m_pageMode; }
	CController* PageController() const { return m_pPageController; }
	void SetPageController(CController* pController);
	void HandleControllerChanged(CController& controller);
	const std::string& VerticalScrollBarUrl() const { return m_verticalScrollBarUrl; }
	const std::string& HorizontalScrollBarUrl() const { return m_horizontalScrollBarUrl; }
	const std::string& HeaderUrl() const { return m_headerUrl; }
	const std::string& FooterUrl() const { return m_footerUrl; }
	CGComponent* Header() const { return m_pHeader; }
	CGComponent* Footer() const { return m_pFooter; }
	void LockHeader(float size);
	void LockFooter(float size);
	float HeaderLockedSize() const { return m_headerLockedSize; }
	float FooterLockedSize() const { return m_footerLockedSize; }
	bool AttachScrollBar(std::unique_ptr<CGScrollBar> scrollBar, bool vertical);
	bool AttachRefreshBar(std::unique_ptr<CGComponent> refreshBar, bool header);
	bool IsClippingEnabled() const { return (m_flags & 512) == 0; }
	bool DontClipMargin() const { return (m_flags & 2048) != 0; }
	FRect ClipRectangle() const;

private:
	static void OnPointerDown(SFairyGuiEvent& event, void* pUserData);
	static void OnPointerMove(SFairyGuiEvent& event, void* pUserData);
	static void OnPointerUp(SFairyGuiEvent& event, void* pUserData);
	static void OnMouseWheel(SFairyGuiEvent& event, void* pUserData);
	static void OnPointerEnter(SFairyGuiEvent& event, void* pUserData);
	static void OnPointerLeave(SFairyGuiEvent& event, void* pUserData);
	void ClampPosition();
	FVec2 MaximumPosition() const;
	FVec2 MinimumSettledPosition() const;
	FVec2 MaximumSettledPosition() const;
	bool IsRefreshHorizontal() const { return m_scrollType == 0; }
	FVec2 ContentOrigin() const;
	void ApplyPosition();
	void ApplyDragPosition(float x, float y);
	void StartInertia();
	void StopInertia(bool snap);
	void TickInertia(SFairyGuiTimerHandle handle);
	void SnapToItem();
	void UpdatePageController();
	void UpdateScrollBars();
	void UpdateRefreshBars();

	CGComponent& m_owner;
	FVec2 m_position;
	FVec2 m_contentSize;
	FVec2 m_dragStart;
	FVec2 m_dragOrigin;
	FVec2 m_lastPointer;
	FVec2 m_velocity;
	FVec2 m_inertiaTarget;
	FInsets m_scrollBarMargin;
	float m_headerLockedSize = 0.0f;
	float m_footerLockedSize = 0.0f;
	std::string m_verticalScrollBarUrl;
	std::string m_horizontalScrollBarUrl;
	std::string m_headerUrl;
	std::string m_footerUrl;
	CGScrollBar* m_pVerticalScrollBar = nullptr;
	CGScrollBar* m_pHorizontalScrollBar = nullptr;
	CGComponent* m_pHeader = nullptr;
	CGComponent* m_pFooter = nullptr;
	CController* m_pPageController = nullptr;
	uint32_t m_dragPointer = 0;
	uint8_t m_scrollType = 1;
	uint8_t m_scrollBarDisplay = 0;
	int32_t m_flags = 0;
	bool m_pageMode = false;
	bool m_touchEffect = true;
	bool m_bouncebackEffect = true;
	bool m_inertiaDisabled = false;
	bool m_snapToItem = false;
	bool m_hover = false;
	bool m_dragging = false;
	bool m_dragStarted = false;
	bool m_scrollSessionActive = false;
	bool m_hasInertiaTarget = false;
	SFairyGuiTimerHandle m_inertiaTimer;
	SFairyGuiListenerHandle m_downListener;
	SFairyGuiListenerHandle m_moveListener;
	SFairyGuiListenerHandle m_upListener;
	SFairyGuiListenerHandle m_wheelListener;
	SFairyGuiListenerHandle m_enterListener;
	SFairyGuiListenerHandle m_leaveListener;
};
}
