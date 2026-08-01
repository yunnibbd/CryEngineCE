#include "GList.h"

#include "GButton.h"
#include "ScrollPane.h"
#include "../../Format/ByteBuffer.h"
#include "../Controller/Controller.h"
#include "../Layout/VirtualListLayout.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace Cry::FairyGUI
{
namespace
{
void ResolveResizedItemRelations(CGObject& item, const FVec2& previousSize)
{
	const FVec2 currentSize = item.Size();
	if (currentSize.x == previousSize.x && currentSize.y == previousSize.y)
	{
		return;
	}
	if (CGComponent* const pComponent = dynamic_cast<CGComponent*>(&item))
	{
		// A list can resize an exported component after construction. Relations
		// anchored to that component (for example a swipe row's action buttons)
		// must settle before its nested scroll pane recomputes the content bounds.
		pComponent->ResolveRelations();
	}
}

void ResolveRenderedItemRelations(CGObject& item)
{
	if (CGComponent* const pComponent = dynamic_cast<CGComponent*>(&item))
	{
		// Item renderers are allowed to change nested text/image sizes. Those
		// changes must settle the component's authored relations even when the
		// pooled root item already has the correct list width and height.
		pComponent->ResolveRelations();
	}
}
}

CGList::CGList(CUIContext& context, EObjectType type)
	: CGComponent(context, type)
{
	m_clickListener = AddEventListenerEx(EFairyGuiEventId::Click,
		&OnItemClick, this, false, 0, false);
}

Format::TResult<void> CGList::SetupList(const Format::FBufferView& data,
	const Format::FPackageData& packageData)
{
	Format::CByteBuffer buffer(data);
	buffer.SetVersion(packageData.header.version);
	buffer.SetStringTable(&packageData.stringTable);
	auto found = buffer.SeekBlock(0, 5);
	if (!found) return Format::TResult<void>::Failure(found.Error());
	if (!found.Value()) return Format::TResult<void>::Success();
	auto layout = buffer.ReadU8();
	auto selection = buffer.ReadU8();
	auto align = buffer.ReadU8();
	auto verticalAlign = buffer.ReadU8();
	auto lineGap = buffer.ReadI16();
	auto columnGap = buffer.ReadI16();
	auto lineCount = buffer.ReadI16();
	auto columnCount = buffer.ReadI16();
	auto autoResize = buffer.ReadBool();
	auto renderOrder = buffer.ReadU8();
	auto apex = buffer.ReadI16();
	auto hasMargin = buffer.ReadBool();
	if (!layout || layout.Value() > 4 || !selection || selection.Value() > 3
		|| !align || align.Value() > 2 || !verticalAlign || verticalAlign.Value() > 2
		|| !lineGap || !columnGap || !lineCount || !columnCount || !autoResize
		|| !renderOrder || renderOrder.Value() > 2 || !apex || apex.Value() < 0 || !hasMargin)
		return Format::TResult<void>::Failure(Format::MakeFuiError(
			Format::EFuiErrorCode::MalformedRecord, buffer.AbsoluteOffset(), "list setup is invalid"));
	m_layout = layout.Value();
	m_selectionMode = selection.Value();
	m_horizontalAlign = align.Value();
	m_verticalAlign = verticalAlign.Value();
	m_lineGap = lineGap.Value();
	m_columnGap = columnGap.Value();
	m_lineCount = lineCount.Value();
	m_columnCount = columnCount.Value();
	m_autoResizeItem = autoResize.Value();
	SetChildrenRenderOrder(static_cast<EChildrenRenderOrder>(renderOrder.Value()));
	SetApexIndex(apex.Value());
	if (hasMargin.Value())
	{
		auto top = buffer.ReadI32(); auto bottom = buffer.ReadI32();
		auto left = buffer.ReadI32(); auto right = buffer.ReadI32();
		if (!top || !bottom || !left || !right)
			return Format::TResult<void>::Failure(Format::MakeFuiError(
				Format::EFuiErrorCode::UnexpectedEnd, buffer.AbsoluteOffset(), "list margin is truncated"));
		m_margin = { static_cast<float>(left.Value()), static_cast<float>(top.Value()),
			static_cast<float>(right.Value()), static_cast<float>(bottom.Value()) };
	}
	auto overflow = buffer.ReadU8();
	auto clipSoftness = buffer.ReadBool();
	if (!overflow || !clipSoftness)
		return Format::TResult<void>::Failure(Format::MakeFuiError(
			Format::EFuiErrorCode::UnexpectedEnd, buffer.AbsoluteOffset(), "list overflow is truncated"));
	if (overflow.Value() > 2)
		return Format::TResult<void>::Failure(Format::MakeFuiError(
			Format::EFuiErrorCode::MalformedRecord, buffer.AbsoluteOffset() - 2,
			"list overflow mode is invalid"));
	if (overflow.Value() == 1)
	{
		SetClipToBounds(true);
	}
	else if (overflow.Value() == 2 && ScrollPane() == nullptr)
	{
		Format::CByteBuffer scrollBuffer(data);
		scrollBuffer.SetVersion(packageData.header.version);
		scrollBuffer.SetStringTable(&packageData.stringTable);
		auto foundScrollData = scrollBuffer.SeekBlock(0, 7);
		if (!foundScrollData)
			return Format::TResult<void>::Failure(foundScrollData.Error());
		if (!foundScrollData.Value())
			return Format::TResult<void>::Failure(Format::MakeFuiError(
				Format::EFuiErrorCode::MalformedRecord, data.Offset(),
				"scroll list is missing block 7"));
		auto scrollData = scrollBuffer.View().SubView(
			scrollBuffer.Position(), scrollBuffer.Remaining());
		if (!scrollData)
			return Format::TResult<void>::Failure(scrollData.Error());
		Format::FFuiError error;
		if (!SetupScrollPane(scrollData.Value(), packageData, error))
			return Format::TResult<void>::Failure(std::move(error));
	}
	if (clipSoftness.Value())
	{
		auto softnessX = buffer.ReadF32();
		auto softnessY = buffer.ReadF32();
		if (!softnessX || !softnessY)
			return Format::TResult<void>::Failure(Format::MakeFuiError(
				Format::EFuiErrorCode::UnexpectedEnd, buffer.AbsoluteOffset(), "list clip softness is truncated"));
		if (!std::isfinite(softnessX.Value()) || !std::isfinite(softnessY.Value())
			|| softnessX.Value() < 0.0f || softnessY.Value() < 0.0f)
			return Format::TResult<void>::Failure(Format::MakeFuiError(
				Format::EFuiErrorCode::MalformedRecord, buffer.AbsoluteOffset() - sizeof(float) * 2,
				"list clip softness must be finite and non-negative"));
		SetClipSoftness({ softnessX.Value(), softnessY.Value() });
	}
	if (packageData.header.version >= 2)
	{
		auto scrollItemToView = buffer.ReadBool();
		auto foldInvisibleItems = buffer.ReadBool();
		if (!scrollItemToView || !foldInvisibleItems)
			return Format::TResult<void>::Failure(Format::MakeFuiError(
				Format::EFuiErrorCode::UnexpectedEnd, buffer.AbsoluteOffset(), "list v2 flags are truncated"));
		m_scrollItemToViewOnClick = scrollItemToView.Value();
		m_foldInvisibleItems = foldInvisibleItems.Value();
	}
	LayoutItems();
	return Format::TResult<void>::Success();
}

Format::TResult<void> CGList::SetupComponentAfterAdd(const Format::FBufferView& data,
	const Format::FPackageData& packageData)
{
	auto base = CGComponent::SetupComponentAfterAdd(data, packageData);
	if (!base)
	{
		base.Error().context.push_back("list component controller/property setup");
		return base;
	}
	Format::CByteBuffer buffer(data);
	buffer.SetVersion(packageData.header.version);
	buffer.SetStringTable(&packageData.stringTable);
	auto found = buffer.SeekBlock(0, 6);
	if (!found) return Format::TResult<void>::Failure(found.Error());
	if (!found.Value()) return Format::TResult<void>::Success();
	auto selectionController = buffer.ReadI16();
	if (!selectionController)
		return Format::TResult<void>::Failure(Format::MakeFuiError(
			Format::EFuiErrorCode::UnexpectedEnd, buffer.AbsoluteOffset(),
			"list selection controller index is truncated"));
	if (selectionController.Value() >= 0)
	{
		if (Parent() == nullptr)
			return Format::TResult<void>::Failure(Format::MakeFuiError(
				Format::EFuiErrorCode::MissingReference, data.Offset(),
				"list selection controller requires a parent component"));
		m_pSelectionController = Parent()->ControllerAt(
			static_cast<size_t>(selectionController.Value()));
		if (m_pSelectionController == nullptr)
			return Format::TResult<void>::Failure(Format::MakeFuiError(
				Format::EFuiErrorCode::MissingReference, data.Offset(),
				"list selection controller index is outside the parent controller list"));
	}
	return Format::TResult<void>::Success();
}

bool CGList::AddChild(std::unique_ptr<CGObject> child)
{
	return AddChildAt(std::move(child), ChildCount());
}

bool CGList::AddChildAt(std::unique_ptr<CGObject> child, size_t index)
{
	const bool added = CGComponent::AddChildAt(std::move(child), index);
	if (added) LayoutItems();
	return added;
}

std::unique_ptr<CGObject> CGList::RemoveChild(CGObject* pChild)
{
	auto removed = CGComponent::RemoveChild(pChild);
	if (removed) LayoutItems();
	return removed;
}

void CGList::SetAlignment(uint8_t horizontal, uint8_t vertical)
{
	if (horizontal > 2 || vertical > 2) return;
	m_horizontalAlign = horizontal;
	m_verticalAlign = vertical;
	LayoutItems();
}

void CGList::SetFoldInvisibleItems(bool fold)
{
	if (m_foldInvisibleItems == fold) return;
	m_foldInvisibleItems = fold;
	LayoutItems();
}

void CGList::SetSize(float width, float height)
{
	CGComponent::SetSize(width, height);
	if (m_virtual) RefreshVirtualItems();
	else LayoutItems();
}

void CGList::LayoutItems()
{
	if (m_virtual)
	{
		const bool horizontal = m_layout == 1;
		const float gap = horizontal ? static_cast<float>(m_columnGap) : static_cast<float>(m_lineGap);
		const float stride = m_virtualItemExtent + gap;
		for (size_t index = 0; index < ChildCount(); ++index)
		{
			CGObject* child = ChildAt(index);
			const size_t logicalIndex = m_virtualFirst + index;
			const FVec2 previousSize = child->Size();
			if (horizontal)
			{
				if (m_autoResizeItem) child->SetSize(m_virtualItemExtent,
					std::max(0.0f, Size().y - m_margin.top - m_margin.bottom));
				ResolveResizedItemRelations(*child, previousSize);
				child->SetPosition(m_margin.left + logicalIndex * stride, m_margin.top);
			}
			else
			{
				if (m_autoResizeItem) child->SetSize(
					std::max(0.0f, Size().x - m_margin.left - m_margin.right), m_virtualItemExtent);
				ResolveResizedItemRelations(*child, previousSize);
				child->SetPosition(m_margin.left, m_margin.top + logicalIndex * stride);
			}
		}
		if (ScrollPane() != nullptr)
		{
			const float extent = CVirtualListLayout::ContentExtent(m_virtualItemExtent, gap, m_virtualItemCount);
			const float contentWidth = horizontal ? extent + m_margin.left + m_margin.right : Size().x;
			const float contentHeight = horizontal ? Size().y : extent + m_margin.top + m_margin.bottom;
			ApplyContentAlignment(contentWidth, contentHeight);
			ScrollPane()->SetContentSize(contentWidth, contentHeight);
		}
		UpdateArchOrder();
		return;
	}
	const float availableWidth = std::max(0.0f, Size().x - m_margin.left - m_margin.right);
	const float availableHeight = std::max(0.0f, Size().y - m_margin.top - m_margin.bottom);
	float x = m_margin.left;
	float y = m_margin.top;
	float rowExtent = 0.0f;
	float columnExtent = 0.0f;
	int32_t rowItems = 0;
	int32_t columnItems = 0;
	float contentWidth = 0.0f;
	float contentHeight = 0.0f;
	int32_t paginationColumns = 1;
	int32_t paginationRows = 1;
	if (m_layout == 4)
	{
		FVec2 referenceSize;
		for (size_t index = 0; index < ChildCount(); ++index)
		{
			CGObject* child = ChildAt(index);
			if (child != nullptr && (!m_foldInvisibleItems || child->IsVisible()))
			{
				referenceSize = child->Size();
				break;
			}
		}
		if (m_columnCount > 0)
		{
			paginationColumns = m_columnCount;
		}
		else
		{
			const float stride = referenceSize.x + static_cast<float>(m_columnGap);
			if (stride > 0.0f)
			{
				paginationColumns = std::max(1, static_cast<int32_t>(std::floor(
					(availableWidth + static_cast<float>(m_columnGap)) / stride)));
			}
		}
		if (m_lineCount > 0)
		{
			paginationRows = m_lineCount;
		}
		else
		{
			const float stride = referenceSize.y + static_cast<float>(m_lineGap);
			if (stride > 0.0f)
			{
				paginationRows = std::max(1, static_cast<int32_t>(std::floor(
					(availableHeight + static_cast<float>(m_lineGap)) / stride)));
			}
		}
	}
	for (size_t index = 0; index < ChildCount(); ++index)
	{
		CGObject* child = ChildAt(index);
		if (child == nullptr || (m_foldInvisibleItems && !child->IsVisible())) continue;
		FVec2 itemSize = child->Size();
		if (m_layout == 0 && m_autoResizeItem) itemSize.x = availableWidth;
		if (m_layout == 1 && m_autoResizeItem) itemSize.y = availableHeight;
		if (m_layout == 2)
		{
			const bool wrap = (m_columnCount > 0 && rowItems >= m_columnCount)
				|| (m_columnCount <= 0 && rowItems > 0 && x + itemSize.x > m_margin.left + availableWidth);
			if (wrap)
			{
				x = m_margin.left; y += rowExtent + m_lineGap; rowExtent = 0.0f; rowItems = 0;
			}
		}
		else if (m_layout == 3)
		{
			const bool wrap = (m_lineCount > 0 && columnItems >= m_lineCount)
				|| (m_lineCount <= 0 && columnItems > 0 && y + itemSize.y > m_margin.top + availableHeight);
			if (wrap)
			{
				y = m_margin.top; x += columnExtent + m_columnGap; columnExtent = 0.0f; columnItems = 0;
			}
		}
		else if (m_layout == 4)
		{
			const int32_t pageCapacity = paginationColumns * paginationRows;
			const int32_t page = static_cast<int32_t>(index) / pageCapacity;
			const int32_t inPage = static_cast<int32_t>(index) % pageCapacity;
			x = page * Size().x + m_margin.left
				+ (inPage % paginationColumns) * (itemSize.x + m_columnGap);
			y = m_margin.top
				+ (inPage / paginationColumns) * (itemSize.y + m_lineGap);
		}
		const FVec2 previousSize = child->Size();
		child->SetSize(itemSize.x, itemSize.y);
		ResolveResizedItemRelations(*child, previousSize);
		child->SetPosition(x, y);
		contentWidth = std::max(contentWidth, x + itemSize.x + m_margin.right);
		contentHeight = std::max(contentHeight, y + itemSize.y + m_margin.bottom);
		if (m_layout == 0) y += itemSize.y + m_lineGap;
		else if (m_layout == 1) x += itemSize.x + m_columnGap;
		else if (m_layout == 2)
		{
			x += itemSize.x + m_columnGap; rowExtent = std::max(rowExtent, itemSize.y); ++rowItems;
		}
		else if (m_layout == 3)
		{
			y += itemSize.y + m_lineGap; columnExtent = std::max(columnExtent, itemSize.x); ++columnItems;
		}
	}
	ApplyContentAlignment(contentWidth, contentHeight);
	if (ScrollPane() != nullptr) ScrollPane()->SetContentSize(contentWidth, contentHeight);
	UpdateArchOrder();
}

void CGList::ApplyContentAlignment(float contentWidth, float contentHeight)
{
	const float innerWidth = std::max(0.0f, contentWidth - m_margin.left - m_margin.right);
	const float innerHeight = std::max(0.0f, contentHeight - m_margin.top - m_margin.bottom);
	const float availableWidth = std::max(0.0f, Size().x - m_margin.left - m_margin.right);
	const float availableHeight = std::max(0.0f, Size().y - m_margin.top - m_margin.bottom);
	float offsetX = 0.0f;
	float offsetY = 0.0f;
	if (innerWidth < availableWidth)
	{
		if (m_horizontalAlign == 1) offsetX = std::floor((availableWidth - innerWidth) * 0.5f);
		else if (m_horizontalAlign == 2) offsetX = availableWidth - innerWidth;
	}
	if (innerHeight < availableHeight)
	{
		if (m_verticalAlign == 1) offsetY = std::floor((availableHeight - innerHeight) * 0.5f);
		else if (m_verticalAlign == 2) offsetY = availableHeight - innerHeight;
	}
	if (offsetX == 0.0f && offsetY == 0.0f) return;
	for (size_t index = 0; index < ChildCount(); ++index)
	{
		CGObject* child = ChildAt(index);
		if (child == nullptr || (m_foldInvisibleItems && !child->IsVisible())) continue;
		const FVec2 position = child->Position();
		child->SetPosition(position.x + offsetX, position.y + offsetY);
	}
}

void CGList::UpdateArchOrder()
{
	if (ChildrenRenderOrder() != EChildrenRenderOrder::Arch || ChildCount() == 0) return;
	const bool horizontal = m_layout == 1 || m_layout == 3 || m_layout == 4;
	const float scrollPosition = ScrollPane() != nullptr
		? (horizontal ? ScrollPane()->Position().x : ScrollPane()->Position().y) : 0.0f;
	const float center = scrollPosition + (horizontal ? Size().x : Size().y) * 0.5f;
	float bestDistance = std::numeric_limits<float>::max();
	int32_t apex = 0;
	for (size_t index = 0; index < ChildCount(); ++index)
	{
		CGObject* child = ChildAt(index);
		if (child == nullptr || (m_foldInvisibleItems && !child->IsVisible())) continue;
		const float itemCenter = horizontal
			? child->Position().x + child->Size().x * 0.5f
			: child->Position().y + child->Size().y * 0.5f;
		const float distance = std::fabs(center - itemCenter);
		if (distance < bestDistance)
		{
			bestDistance = distance;
			apex = static_cast<int32_t>(index);
		}
	}
	SetApexIndex(apex);
}

int32_t CGList::DirectChildIndex(SFairyGuiObjectHandle target) const
{
	CGObject* object = Context().Objects().ResolveAs<CGObject>(target);
	while (object != nullptr && object->Parent() != this) object = object->Parent();
	if (object == nullptr) return -1;
	for (size_t index = 0; index < ChildCount(); ++index)
		if (ChildAt(index) == object) return static_cast<int32_t>(index);
	return -1;
}

void CGList::OnItemClick(SFairyGuiEvent& event, void* pUserData)
{
	auto* list = static_cast<CGList*>(pUserData);
	int32_t index = list->DirectChildIndex(event.target);
	if (index < 0 || list->m_selectionMode == 3) return;
	CGObject* const pClickedItem = list->ChildAt(static_cast<size_t>(index));
	if (list->m_virtual) index += static_cast<int32_t>(list->m_virtualFirst);
	event.itemIndex = index;
	const bool additive = list->m_selectionMode == 1 || list->m_selectionMode == 2;
	list->SetSelectedIndex(index, additive);
	if (list->m_scrollItemToViewOnClick && list->ScrollPane() != nullptr && pClickedItem != nullptr)
		list->ScrollPane()->ScrollToView({ pClickedItem->Position().x, pClickedItem->Position().y,
			pClickedItem->Size().x, pClickedItem->Size().y });
}

void CGList::SetSelectedIndex(int32_t index, bool additive)
{
	SetSelectedIndexInternal(index, additive, true, true);
}

int32_t CGList::GetFirstVisibleListItem() const
{
	if (m_virtual) return static_cast<int32_t>(m_virtualFirst);
	const bool horizontal = m_layout == 1 || m_layout == 3 || m_layout == 4;
	const float offset = ScrollPane() != nullptr
		? (horizontal ? ScrollPane()->Position().x : ScrollPane()->Position().y) : 0.0f;
	for (size_t index = 0; index < ChildCount(); ++index)
	{
		const CGObject* const pChild = ChildAt(index);
		if (pChild == nullptr || !pChild->IsVisible()) continue;
		const float end = horizontal
			? pChild->Position().x + pChild->Size().x
			: pChild->Position().y + pChild->Size().y;
		if (end >= offset) return static_cast<int32_t>(index);
	}
	return -1;
}

bool CGList::ScrollListItemIntoView(int32_t index, bool alignToStart)
{
	CScrollPane* const pScrollPane = ScrollPane();
	const size_t itemCount = m_virtual ? m_virtualItemCount : ChildCount();
	if (pScrollPane == nullptr || index < 0 || static_cast<size_t>(index) >= itemCount)
		return false;

	FRect itemRectangle;
	if (m_virtual)
	{
		const bool horizontal = m_layout == 1;
		const float gap = horizontal ? static_cast<float>(m_columnGap) : static_cast<float>(m_lineGap);
		const float offset = static_cast<float>(index) * (m_virtualItemExtent + gap);
		itemRectangle = horizontal
			? FRect{ m_margin.left + offset, m_margin.top, m_virtualItemExtent,
				std::max(0.0f, Size().y - m_margin.top - m_margin.bottom) }
			: FRect{ m_margin.left, m_margin.top + offset,
				std::max(0.0f, Size().x - m_margin.left - m_margin.right), m_virtualItemExtent };
	}
	else
	{
		const CGObject* const pItem = ChildAt(static_cast<size_t>(index));
		if (pItem == nullptr) return false;
		itemRectangle = { pItem->Position().x, pItem->Position().y,
			pItem->Size().x, pItem->Size().y };
	}

	if (alignToStart)
	{
		const FVec2 position = pScrollPane->Position();
		const bool horizontal = m_layout == 1 || m_layout == 3 || m_layout == 4;
		pScrollPane->SetPosition(horizontal ? itemRectangle.x : position.x,
			horizontal ? position.y : itemRectangle.y);
	}
	else
	{
		pScrollPane->ScrollToView(itemRectangle);
	}
	return true;
}

void CGList::SetSelectedIndexInternal(int32_t index, bool additive, bool dispatchEvent,
	bool synchronizeController)
{
	const size_t itemCount = m_virtual ? m_virtualItemCount : ChildCount();
	if (index < 0 || static_cast<size_t>(index) >= itemCount)
	{
		m_selectedIndices.clear();
	}
	else if (additive)
	{
		const auto found = std::find(m_selectedIndices.begin(), m_selectedIndices.end(), index);
		if (found == m_selectedIndices.end()) m_selectedIndices.push_back(index);
		else m_selectedIndices.erase(found);
	}
	else
	{
		m_selectedIndices.assign(1, index);
	}
	ApplySelection();
	const int32_t selectedIndex = SelectedIndex();
	if (synchronizeController && !m_syncingSelectionController && m_pSelectionController != nullptr
		&& !m_pSelectionController->IsChanging() && selectedIndex >= 0
		&& static_cast<size_t>(selectedIndex) < m_pSelectionController->PageCount())
	{
		m_syncingSelectionController = true;
		m_pSelectionController->SetSelectedIndex(selectedIndex);
		m_syncingSelectionController = false;
	}
	if (dispatchEvent) DispatchEvent(EFairyGuiEventId::Changed);
}

void CGList::HandleControllerChanged(CController& controller)
{
	CGComponent::HandleControllerChanged(controller);
	if (&controller == m_pSelectionController && !m_syncingSelectionController)
		SetSelectedIndexInternal(controller.SelectedIndex(), false, false, false);
}

void CGList::ApplySelection()
{
	for (size_t index = 0; index < ChildCount(); ++index)
	{
		const int32_t logicalIndex = static_cast<int32_t>(m_virtual ? m_virtualFirst + index : index);
		ChildAt(index)->SetSelected(std::find(m_selectedIndices.begin(),
			m_selectedIndices.end(), logicalIndex) != m_selectedIndices.end());
	}
}

bool CGList::EnableVirtual(size_t itemCount, float itemExtent, FVirtualItemFactory factory,
	FVirtualItemRenderer renderer, FVirtualItemResourceProvider resourceProvider)
{
	if (!factory || itemExtent <= 0.0f || (m_layout != 0 && m_layout != 1)) return false;
	while (ChildCount() > 0)
	{
		std::unique_ptr<CGObject> child = CGComponent::RemoveChild(ChildAt(ChildCount() - 1));
		m_itemPool.Return(std::move(child), m_defaultItemUrl);
	}
	m_virtual = true;
	m_virtualItemCount = itemCount;
	m_virtualItemExtent = itemExtent;
	m_virtualFactory = std::move(factory);
	m_virtualRenderer = std::move(renderer);
	m_virtualResourceProvider = std::move(resourceProvider);
	m_virtualFirst = 0;
	RefreshVirtualItems();
	return true;
}

void CGList::DisableVirtual()
{
	if (!m_virtual) return;
	while (ChildCount() > 0)
	{
		std::unique_ptr<CGObject> child = CGComponent::RemoveChild(ChildAt(ChildCount() - 1));
		m_itemPool.Return(std::move(child), m_defaultItemUrl);
	}
	m_virtual = false;
	m_virtualItemCount = 0;
	m_virtualFirst = 0;
	m_virtualFactory = {};
	m_virtualRenderer = {};
	m_virtualResourceProvider = {};
	m_itemPool.Clear();
	m_selectedIndices.clear();
}

void CGList::SetVirtualItemCount(size_t itemCount)
{
	if (!m_virtual) return;
	m_virtualItemCount = itemCount;
	m_selectedIndices.erase(std::remove_if(m_selectedIndices.begin(), m_selectedIndices.end(),
		[itemCount](int32_t index) { return index < 0 || static_cast<size_t>(index) >= itemCount; }),
		m_selectedIndices.end());
	RefreshVirtualItems();
}

void CGList::OnScrollPositionChanged(const FVec2& position)
{
	if (m_virtual && !m_refreshingVirtual)
	{
		const bool horizontal = m_layout == 1;
		const float viewportExtent = horizontal ? Size().x : Size().y;
		const float gap = horizontal ? static_cast<float>(m_columnGap) : static_cast<float>(m_lineGap);
		const FVirtualListRange range = CVirtualListLayout::Calculate(
			horizontal ? position.x : position.y, viewportExtent,
			m_virtualItemExtent, gap, m_virtualItemCount);
		if (range.first != m_virtualFirst || range.count != ChildCount())
		{
			RefreshVirtualItems();
			return;
		}
	}
	UpdateArchOrder();
}

void CGList::RefreshVirtualItems()
{
	if (!m_virtual || m_refreshingVirtual) return;
	m_refreshingVirtual = true;
	const bool horizontal = m_layout == 1;
	const float scrollOffset = ScrollPane() != nullptr
		? (horizontal ? ScrollPane()->Position().x : ScrollPane()->Position().y) : 0.0f;
	const float viewportExtent = horizontal ? Size().x : Size().y;
	const float gap = horizontal ? static_cast<float>(m_columnGap) : static_cast<float>(m_lineGap);
	const FVirtualListRange range = CVirtualListLayout::Calculate(scrollOffset,
		viewportExtent, m_virtualItemExtent, gap, m_virtualItemCount);
	while (ChildCount() > 0)
	{
		std::unique_ptr<CGObject> child = CGComponent::RemoveChild(ChildAt(ChildCount() - 1));
		m_itemPool.Return(std::move(child), m_defaultItemUrl);
	}
	m_virtualFirst = range.first;
	for (size_t offset = 0; offset < range.count; ++offset)
	{
		const size_t logicalIndex = range.first + offset;
		const std::string resourceUrl = m_virtualResourceProvider
			? m_virtualResourceProvider(logicalIndex) : m_defaultItemUrl;
		std::unique_ptr<CGObject> item = m_itemPool.Acquire(resourceUrl,
			[this, logicalIndex]() { return m_virtualFactory(logicalIndex); });
		if (!item) continue;
		if (m_virtualRenderer) m_virtualRenderer(logicalIndex, *item);
		ResolveRenderedItemRelations(*item);
		CGComponent::AddChild(std::move(item));
	}
	LayoutItems();
	ApplySelection();
	m_refreshingVirtual = false;
}
}
