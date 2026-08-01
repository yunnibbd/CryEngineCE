#pragma once

#include "GObject.h"
#include "../Display/Container.h"
#include "../../Format/PackageData.h"
#include "../../Format/Result.h"

#include <memory>
#include <string>
#include <vector>

namespace Cry::FairyGUI
{
class CController;
class CTransition;
class CScrollPane;

class CGComponent : public CGObject
{
public:
	explicit CGComponent(CUIContext& context, EObjectType type = EObjectType::Component);
	CGComponent(CUIContext& context, EObjectType type, std::shared_ptr<CContainer> displayContainer);
	~CGComponent() override;

	virtual bool AddChild(std::unique_ptr<CGObject> child);
	virtual bool AddChildAt(std::unique_ptr<CGObject> child, size_t index);
	bool AddOverlay(std::unique_ptr<CGObject> child);
	virtual std::unique_ptr<CGObject> RemoveChild(CGObject* pChild);
	bool SetChildIndex(CGObject* pChild, size_t index);
	void SetChildrenRenderOrder(EChildrenRenderOrder order);
	EChildrenRenderOrder ChildrenRenderOrder() const { return m_childrenRenderOrder; }
	void SetApexIndex(int32_t index);
	int32_t ApexIndex() const { return m_apexIndex; }
	int32_t ChildIndex(const CGObject* pChild) const;
	void DetachChild(CGObject* pChild);
	CGObject* ChildAt(size_t index) const;
	CGObject* FindChildByName(const char* name) const;
	SFairyGuiObjectHandle GetChild(const char* name) const override;
	SFairyGuiObjectHandle GetChildAt(uint32_t index) const override
	{
		CGObject* const pChild = ChildAt(static_cast<size_t>(index));
		return pChild != nullptr ? pChild->GetHandle() : SFairyGuiObjectHandle{};
	}
	uint32_t GetChildCount() const override { return static_cast<uint32_t>(ChildCount()); }
	CGObject* FindChildById(const char* id) const;
	size_t ChildCount() const { return m_children.size(); }
	size_t CollectDisposedChildren();
	CContainer* DisplayContainer() const { return static_cast<CContainer*>(m_displayObject.get()); }
	CContainer* ContentContainer() const { return m_contentContainer.get(); }
	CScrollPane* ScrollPane() const { return m_scrollPane.get(); }
	bool SetupScrollPane(const Format::FBufferView& data, const Format::FPackageData& packageData,
		Format::FFuiError& outError);
	void SetSize(float width, float height) override;
	void SetMargin(const FInsets& margin);
	const FInsets& Margin() const { return m_margin; }
	FVec2 ViewSize() const;
	void SetClipToBounds(bool enabled);
	void SetClipSoftness(const FVec2& softness);
	const FVec2& ClipSoftness() const { return m_clipSoftness; }
	virtual Format::TResult<void> SetupComponentExtension(const Format::FBufferView& data,
		const Format::FPackageData& packageData);
	virtual Format::TResult<void> SetupComponentAfterAdd(const Format::FBufferView& data,
		const Format::FPackageData& packageData);
	void RefreshContentBounds();
	virtual void OnScrollPositionChanged(const FVec2& position) { (void)position; }
	CController* ControllerAt(size_t index) const;
	CController* FindController(const char* name) const;
	bool AddController(std::unique_ptr<CController> controller);
	void ApplyController(CController& controller);
	void ApplyAllControllers();
	void HandleControllerChanged(CController& controller) override;
	bool SetControllerPage(const char* controller, const char* page) override;
	bool SetControllerIndex(const char* controller, int32_t index) override;
	int32_t GetControllerIndex(const char* controller) const override;
	bool SetScrollPosition(float x, float y) override;
	bool GetScrollPosition(float& outX, float& outY) const override;
	bool SetScrollBouncebackEnabled(bool enabled) override;
	bool ScrollToTop() override;
	bool ScrollToBottom() override;
	SFairyGuiObjectHandle GetRefreshHeader() const override;
	SFairyGuiObjectHandle GetRefreshFooter() const override;
	bool LockRefreshHeader(float size) override;
	bool LockRefreshFooter(float size) override;
	CTransition* FindTransition(const char* name) const;
	bool AddTransition(std::unique_ptr<CTransition> transition);
	void StartAutoTransitions();
	SFairyGuiTransitionHandle PlayTransition(const char* name, uint32_t repeatCount) override;
	void StopTransition(SFairyGuiTransitionHandle transition) override;
	bool HasRelationCycle() const;
	bool ResolveRelations(uint32_t maximumIterations = 8);

protected:
	void OnDispose() override;

private:
	struct FChildIdEntry
	{
		uint64_t hash = 0;
		SFairyGuiObjectHandle handle;
	};
	friend class CGObject;
	void OnChildIdChanged(CGObject& child, const std::string& previousId);
	void RebuildChildIdEntry(const std::string& id);
	void RemoveChildIdHandle(SFairyGuiObjectHandle handle);
	static uint64_t HashChildId(const char* id);
	bool ApplyRelationsPass(bool includeSelf = true);
	void RebuildDisplayOrder();
	void UpdateClipRectangle();
	std::vector<std::unique_ptr<CGObject>> m_children;
	std::vector<FChildIdEntry> m_childById;
	std::vector<std::unique_ptr<CGObject>> m_overlays;
	std::vector<std::unique_ptr<CController>> m_controllers;
	std::vector<std::unique_ptr<CTransition>> m_transitions;
	std::shared_ptr<CContainer> m_contentContainer;
	std::unique_ptr<CScrollPane> m_scrollPane;
	FInsets m_margin;
	FVec2 m_clipSoftness;
	bool m_clipToBounds = false;
	EChildrenRenderOrder m_childrenRenderOrder = EChildrenRenderOrder::Ascent;
	int32_t m_apexIndex = 0;
};
}
