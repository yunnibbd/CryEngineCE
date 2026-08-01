#pragma once

#include "GComponent.h"
#include "GObjectPool.h"

#include <cstdint>
#include <functional>
#include <vector>

namespace Cry::FairyGUI
{
class CGList : public CGComponent
{
public:
	using FVirtualItemFactory = std::function<std::unique_ptr<CGObject>(size_t index)>;
	using FVirtualItemRenderer = std::function<void(size_t index, CGObject& item)>;
	using FVirtualItemResourceProvider = std::function<std::string(size_t index)>;

	explicit CGList(CUIContext& context, EObjectType type = EObjectType::List);
	Format::TResult<void> SetupList(const Format::FBufferView& data,
		const Format::FPackageData& packageData);
	Format::TResult<void> SetupComponentAfterAdd(const Format::FBufferView& data,
		const Format::FPackageData& packageData) override;
	bool AddChild(std::unique_ptr<CGObject> child) override;
	bool AddChildAt(std::unique_ptr<CGObject> child, size_t index) override;
	std::unique_ptr<CGObject> RemoveChild(CGObject* pChild) override;
	void SetSize(float width, float height) override;
	void LayoutItems();
	void SetSelectedIndex(int32_t index, bool additive = false);
	void SetSelectedIndexSilently(int32_t index, bool additive = false)
	{
		SetSelectedIndexInternal(index, additive, false, true);
	}
	bool SetListSelectedIndex(int32_t index, bool additive = false) override
	{
		SetSelectedIndex(index, additive);
		return true;
	}
	int32_t GetListSelectedIndex() const override { return SelectedIndex(); }
	int32_t GetFirstVisibleListItem() const override;
	bool ScrollListItemIntoView(int32_t index, bool alignToStart = false) override;
	int32_t SelectedIndex() const { return m_selectedIndices.empty() ? -1 : m_selectedIndices.front(); }
	const std::vector<int32_t>& SelectedIndices() const { return m_selectedIndices; }
	void SetSelectionController(CController* pController) { m_pSelectionController = pController; }
	CController* SelectionController() const { return m_pSelectionController; }
	void SetAlignment(uint8_t horizontal, uint8_t vertical);
	void SetFoldInvisibleItems(bool fold);
	void SetScrollItemToViewOnClick(bool enabled) { m_scrollItemToViewOnClick = enabled; }
	void SetDefaultItemUrl(std::string url) { m_defaultItemUrl = std::move(url); }
	const std::string& DefaultItemUrl() const { return m_defaultItemUrl; }
	bool EnableVirtual(size_t itemCount, float itemExtent, FVirtualItemFactory factory,
		FVirtualItemRenderer renderer = {}, FVirtualItemResourceProvider resourceProvider = {});
	void DisableVirtual();
	void SetVirtualItemCount(size_t itemCount);
	bool IsVirtual() const { return m_virtual; }
	bool IsHorizontalLayout() const { return m_layout == 1; }
	void RefreshVirtualItems();

protected:
	static void OnItemClick(SFairyGuiEvent& event, void* pUserData);
	int32_t DirectChildIndex(SFairyGuiObjectHandle target) const;
	void ApplySelection();
	void OnScrollPositionChanged(const FVec2& position) override;
	void HandleControllerChanged(CController& controller) override;

private:
	void SetSelectedIndexInternal(int32_t index, bool additive, bool dispatchEvent,
		bool synchronizeController);
	void ApplyContentAlignment(float contentWidth, float contentHeight);
	void UpdateArchOrder();
	uint8_t m_layout = 0;
	uint8_t m_selectionMode = 0;
	uint8_t m_horizontalAlign = 0;
	uint8_t m_verticalAlign = 0;
	int16_t m_lineGap = 0;
	int16_t m_columnGap = 0;
	int16_t m_lineCount = 0;
	int16_t m_columnCount = 0;
	bool m_autoResizeItem = true;
	bool m_scrollItemToViewOnClick = true;
	bool m_foldInvisibleItems = false;
	bool m_syncingSelectionController = false;
	FInsets m_margin;
	CController* m_pSelectionController = nullptr;
	std::vector<int32_t> m_selectedIndices;
	SFairyGuiListenerHandle m_clickListener;
	std::string m_defaultItemUrl;
	CGObjectPool m_itemPool;
	FVirtualItemFactory m_virtualFactory;
	FVirtualItemRenderer m_virtualRenderer;
	FVirtualItemResourceProvider m_virtualResourceProvider;
	size_t m_virtualItemCount = 0;
	size_t m_virtualFirst = 0;
	float m_virtualItemExtent = 0.0f;
	bool m_virtual = false;
	bool m_refreshingVirtual = false;
};
}
