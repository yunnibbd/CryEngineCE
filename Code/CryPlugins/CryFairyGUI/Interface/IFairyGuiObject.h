#pragma once

#include "FairyGuiEvents.h"

#include <cstdint>

namespace Cry::FairyGUI
{
struct IFairyGuiObject
{
	virtual ~IFairyGuiObject() = default;

	virtual SFairyGuiObjectHandle GetHandle() const = 0;
	virtual const char* GetName() const = 0;
	virtual SFairyGuiObjectHandle GetParent() const = 0;
	// Returns a direct child by its FairyGUI editor name. Non-component objects
	// return an invalid handle. Resolve the returned handle through
	// IFairyGuiSystem before using it.
	virtual SFairyGuiObjectHandle GetChild(const char* name) const = 0;
	virtual SFairyGuiObjectHandle GetChildAt(uint32_t index) const = 0;
	virtual uint32_t GetChildCount() const = 0;
	virtual void GetPosition(float& outX, float& outY) const = 0;
	virtual void GetSize(float& outWidth, float& outHeight) const = 0;
	// Returns the size authored for this object before runtime layout changes.
	virtual void GetInitialSize(float& outWidth, float& outHeight) const = 0;
	// Returns the measured content bounds for text objects. Non-text objects
	// return false and zero bounds.
	virtual bool GetTextContentSize(float& outWidth, float& outHeight) const = 0;
	virtual void GetScale(float& outX, float& outY) const = 0;
	virtual float GetRotation() const = 0;
	virtual bool IsVisible() const = 0;
	virtual const char* GetTextValue() const = 0;
	virtual const char* GetIconValue() const = 0;
	virtual void SetVisible(bool visible) = 0;
	virtual void SetPosition(float x, float y) = 0;
	virtual void SetSize(float width, float height) = 0;
	virtual void SetScale(float x, float y) = 0;
	virtual void SetRotation(float degrees) = 0;
	virtual void SetPivot(float x, float y, bool asAnchor = false) = 0;
	virtual void SetAlpha(float alpha) = 0;
	virtual void SetTouchable(bool touchable) = 0;
	// Moves this object above its siblings. Returns false when the object is not
	// attached to a component.
	virtual bool BringToFront() = 0;
	virtual void SetText(const char* text) = 0;
	virtual void SetIcon(const char* packageUrl) = 0;
	virtual void SetSelected(bool selected) = 0;
	virtual bool SetControllerPage(const char* controller, const char* page) = 0;
	virtual bool SetControllerIndex(const char* controller, int32_t index) = 0;
	virtual int32_t GetControllerIndex(const char* controller) const = 0;
	virtual bool SetNumericValue(double value) = 0;
	virtual double GetNumericValue() const = 0;
	virtual bool SetListSelectedIndex(int32_t index, bool additive = false) = 0;
	virtual int32_t GetListSelectedIndex() const = 0;
	virtual int32_t GetFirstVisibleListItem() const = 0;
	virtual bool ScrollListItemIntoView(int32_t index, bool alignToStart = false) = 0;
	virtual bool SetScrollPosition(float x, float y) = 0;
	virtual bool GetScrollPosition(float& outX, float& outY) const = 0;
	// Controls whether dragging may temporarily move beyond the scrollable
	// range. Disabling it gives list-like views a hard top/bottom boundary.
	virtual bool SetScrollBouncebackEnabled(bool enabled) = 0;
	virtual bool ScrollToTop() = 0;
	virtual bool ScrollToBottom() = 0;
	virtual SFairyGuiObjectHandle GetRefreshHeader() const = 0;
	virtual SFairyGuiObjectHandle GetRefreshFooter() const = 0;
	virtual bool LockRefreshHeader(float size) = 0;
	virtual bool LockRefreshFooter(float size) = 0;
	virtual SFairyGuiTransitionHandle PlayTransition(const char* name, uint32_t repeatCount = 1) = 0;
	virtual void StopTransition(SFairyGuiTransitionHandle transition) = 0;
	virtual SFairyGuiListenerHandle AddEventListener(
		EFairyGuiEventId eventId,
		FairyGuiEventCallback callback,
		void* pUserData) = 0;
	virtual void RemoveEventListener(SFairyGuiListenerHandle listener) = 0;
	virtual void Dispose() = 0;
};
}
