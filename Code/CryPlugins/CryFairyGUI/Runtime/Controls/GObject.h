#pragma once

#include "../../Interface/IFairyGuiObject.h"
#include "../Display/DisplayObject.h"
#include "../Events/EventDispatcher.h"
#include "../Foundation/UIContext.h"

#include <memory>
#include <string>
#include <vector>

namespace Cry::FairyGUI
{
class CGComponent;
class CGGroup;
class CController;
class CRelations;
class CGear;
class CUIPackage;

class CGObject : public IFairyGuiObject
{
public:
	CGObject(CUIContext& context, EObjectType type, std::shared_ptr<CDisplayObject> displayObject);
	~CGObject() override;

	SFairyGuiObjectHandle GetHandle() const override { return m_handle; }
	const char* GetName() const override { return m_name.c_str(); }
	SFairyGuiObjectHandle GetParent() const override;
	SFairyGuiObjectHandle GetChild(const char* name) const override
	{
		(void)name;
		return {};
	}
	SFairyGuiObjectHandle GetChildAt(uint32_t index) const override
	{
		(void)index;
		return {};
	}
	uint32_t GetChildCount() const override { return 0; }
	void GetPosition(float& outX, float& outY) const override
	{
		outX = Position().x;
		outY = Position().y;
	}
	void GetSize(float& outWidth, float& outHeight) const override
	{
		outWidth = Size().x;
		outHeight = Size().y;
	}
	void GetInitialSize(float& outWidth, float& outHeight) const override
	{
		outWidth = m_initialSize.x;
		outHeight = m_initialSize.y;
	}
	bool GetTextContentSize(float& outWidth, float& outHeight) const override
	{
		outWidth = 0.0f;
		outHeight = 0.0f;
		return false;
	}
	void GetScale(float& outX, float& outY) const override
	{
		outX = Scale().x;
		outY = Scale().y;
	}
	float GetRotation() const override { return Rotation(); }
	const char* GetTextValue() const override { return GetText().c_str(); }
	const char* GetIconValue() const override { return GetIcon().c_str(); }
	EObjectType Type() const { return m_type; }
	CDisplayObject* DisplayObject() const { return m_displayObject.get(); }
	const std::shared_ptr<CDisplayObject>& DisplayObjectShared() const { return m_displayObject; }
	CGComponent* Parent() const { return m_pParent; }
	CGGroup* Group() const { return m_pGroup; }
	bool IsDisposed() const { return m_disposed; }
	const FVec2& Position() const { return m_displayObject->Position(); }
	const FVec2& Size() const { return m_displayObject->Size(); }
	float Alpha() const { return m_displayObject->Alpha(); }
	float Rotation() const { return m_displayObject->Rotation(); }
	const FVec2& Scale() const { return m_displayObject->Scale(); }
	const FVec2& Skew() const { return m_displayObject->Skew(); }
	const FVec2& Pivot() const { return m_displayObject->Pivot(); }
	bool PivotAsAnchor() const { return m_displayObject->PivotAsAnchor(); }
	float XMin() const;
	float YMin() const;
	bool IsVisible() const override { return m_visible; }
	bool IsTouchable() const { return m_displayObject->IsTouchable(); }
	bool IsFocusable() const { return m_focusable; }
	CUIContext& Context() const { return m_context; }
	CRelations& Relations() const { return *m_relations; }

	void SetId(std::string id);
	const std::string& Id() const { return m_id; }
	void SetName(std::string name);
	const std::string& Name() const { return m_name; }

	void SetVisible(bool visible) override;
	void SetPosition(float x, float y) override;
	void SetXMin(float value);
	void SetYMin(float value);
	void SetInitialSize(float width, float height) { m_initialSize = { width, height }; }
	void SetSize(float width, float height) override;
	void SetSizeLimits(float minWidth, float maxWidth, float minHeight, float maxHeight);
	float MinWidth() const { return m_minWidth; }
	float MaxWidth() const { return m_maxWidth; }
	float MinHeight() const { return m_minHeight; }
	float MaxHeight() const { return m_maxHeight; }
	void SetScale(float x, float y) override;
	void SetSkew(float x, float y) { m_displayObject->SetSkew({ x, y }); }
	void SetRotation(float degrees) override;
	void SetPivot(float x, float y, bool asAnchor) override;
	virtual void SetAlpha(float alpha) override;
	void SetTouchable(bool touchable) override;
	bool BringToFront() override;
	void SetFocusable(bool focusable) { m_focusable = focusable; }
	void SetBlendMode(EBlendMode blendMode);
	void SetCustomData(std::string value) { m_customData = std::move(value); }
	const std::string& CustomData() const { return m_customData; }
	void SetResourceUrl(std::string value) { m_resourceUrl = std::move(value); }
	const std::string& ResourceUrl() const { return m_resourceUrl; }
	void SetTooltip(std::string value);
	const std::string& Tooltip() const { return m_tooltip; }
	void SetPackageOwner(std::shared_ptr<CUIPackage> package) { m_packageOwner = std::move(package); }
	const std::shared_ptr<CUIPackage>& PackageOwner() const { return m_packageOwner; }
	virtual void SetText(const char* text) override { (void)text; }
	virtual void SetIcon(const char* packageUrl) override { (void)packageUrl; }
	virtual const std::string& GetText() const;
	virtual const std::string& GetIcon() const;
	virtual void SetSelected(bool selected) override { (void)selected; }
	virtual bool SetControllerPage(const char* controller, const char* page) override;
	virtual bool SetControllerIndex(const char* controller, int32_t index) override
	{
		(void)controller;
		(void)index;
		return false;
	}
	virtual int32_t GetControllerIndex(const char* controller) const override
	{
		(void)controller;
		return -1;
	}
	bool SetNumericValue(double value) override { (void)value; return false; }
	double GetNumericValue() const override { return 0.0; }
	bool SetListSelectedIndex(int32_t index, bool additive) override
	{
		(void)index;
		(void)additive;
		return false;
	}
	int32_t GetListSelectedIndex() const override { return -1; }
	int32_t GetFirstVisibleListItem() const override { return -1; }
	bool ScrollListItemIntoView(int32_t index, bool alignToStart) override
	{
		(void)index;
		(void)alignToStart;
		return false;
	}
	virtual bool SetScrollPosition(float x, float y) override
	{
		(void)x;
		(void)y;
		return false;
	}
	virtual bool GetScrollPosition(float& outX, float& outY) const override
	{
		outX = 0.0f;
		outY = 0.0f;
		return false;
	}
	virtual bool SetScrollBouncebackEnabled(bool enabled) override
	{
		(void)enabled;
		return false;
	}
	virtual bool ScrollToTop() override { return false; }
	virtual bool ScrollToBottom() override { return false; }
	virtual SFairyGuiObjectHandle GetRefreshHeader() const override { return {}; }
	virtual SFairyGuiObjectHandle GetRefreshFooter() const override { return {}; }
	virtual bool LockRefreshHeader(float size) override { (void)size; return false; }
	virtual bool LockRefreshFooter(float size) override { (void)size; return false; }
	SFairyGuiTransitionHandle PlayTransition(const char* name, uint32_t repeatCount) override;
	void StopTransition(SFairyGuiTransitionHandle transition) override;
	SFairyGuiListenerHandle AddEventListener(EFairyGuiEventId eventId,
		FairyGuiEventCallback callback, void* pUserData) override;
	SFairyGuiListenerHandle AddEventListenerEx(EFairyGuiEventId eventId,
		FairyGuiEventCallback callback, void* pUserData, bool capture, int32_t priority, bool once);
	void RemoveEventListener(SFairyGuiListenerHandle listener) override;
	size_t ListenerCount() const { return m_events.ListenerCount(); }
	void Dispose() override;

	bool DispatchEvent(SFairyGuiEvent& event);
	bool DispatchEvent(EFairyGuiEventId eventId);
	virtual void HandleControllerChanged(CController& controller);
	bool AddGear(std::unique_ptr<CGear> gear);
	void SetGearVisible(uint32_t slot, bool visible, uint8_t condition);
	uint32_t AddDisplayLock();
	bool ReleaseDisplayLock(uint32_t token);
	size_t DisplayLockCount() const { return m_displayLocks.size(); }
	void SetGroup(CGGroup* pGroup);
	void SetGroupVisible(bool visible);
	void BeginGearApply() { m_gearApplying = true; }
	void EndGearApply() { m_gearApplying = false; }
	void SetGrayed(bool grayed) { m_grayed = grayed; }
	bool IsGrayed() const { return m_grayed; }

protected:
	friend class CGComponent;
	virtual void OnDispose() {}
	void DetachFromParent();
	static void OnTooltipEnter(SFairyGuiEvent& event, void* pUserData);
	static void OnTooltipLeave(SFairyGuiEvent& event, void* pUserData);

	CUIContext& m_context;
	SFairyGuiObjectHandle m_handle;
	EObjectType m_type = EObjectType::Unknown;
	std::shared_ptr<CDisplayObject> m_displayObject;
	std::shared_ptr<CUIPackage> m_packageOwner;
	std::unique_ptr<CRelations> m_relations;
	std::vector<std::unique_ptr<CGear>> m_gears;
	CGComponent* m_pParent = nullptr;
	CGGroup* m_pGroup = nullptr;
	CEventDispatcher m_events;
	std::string m_id;
	std::string m_name;
	std::string m_customData;
	std::string m_resourceUrl;
	std::string m_tooltip;
	SFairyGuiListenerHandle m_tooltipEnterListener;
	SFairyGuiListenerHandle m_tooltipLeaveListener;
	bool m_disposed = false;
	bool m_visible = true;
	bool m_groupVisible = true;
	bool m_gearVisiblePrimary = true;
	bool m_gearVisibleSecondary = true;
	uint8_t m_gearVisibleCondition = 0;
	bool m_grayed = false;
	bool m_gearApplying = false;
	bool m_focusable = false;
	uint32_t m_nextDisplayLock = 1;
	std::vector<uint32_t> m_displayLocks;
	float m_minWidth = 0.0f;
	float m_maxWidth = 0.0f;
	float m_minHeight = 0.0f;
	float m_maxHeight = 0.0f;
	FVec2 m_initialSize;
};
}
