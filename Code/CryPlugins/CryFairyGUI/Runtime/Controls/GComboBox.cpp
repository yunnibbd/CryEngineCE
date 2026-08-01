#include "GComboBox.h"

#include "GList.h"
#include "GRoot.h"
#include "GTextField.h"
#include "../../Format/ByteBuffer.h"
#include "../../Format/FuiWireEnums.h"
#include "../Controller/Controller.h"
#include "../Layout/Relations.h"

#include <algorithm>

namespace Cry::FairyGUI
{
namespace
{
FColor DecodeColor(uint32_t color)
{
	return { ((color >> 24) & 0xffu) / 255.0f, ((color >> 16) & 0xffu) / 255.0f,
		((color >> 8) & 0xffu) / 255.0f, (color & 0xffu) / 255.0f };
}
}

void CGComboBox::SetText(const char* text)
{
	m_text = text != nullptr ? text : "";
	if (m_pTitleObject != nullptr) m_pTitleObject->SetText(m_text.c_str());
}

void CGComboBox::SetIcon(const char* packageUrl)
{
	m_icon = packageUrl != nullptr ? packageUrl : "";
	if (m_pIconObject != nullptr) m_pIconObject->SetIcon(m_icon.c_str());
}

const std::string& CGComboBox::SelectedValue() const
{
	static const std::string empty;
	return m_selectedIndex >= 0 && static_cast<size_t>(m_selectedIndex) < m_values.size()
		? m_values[static_cast<size_t>(m_selectedIndex)] : empty;
}

void CGComboBox::SetSelectedIndex(int32_t index, bool dispatchEvent)
{
	if (index < -1 || static_cast<size_t>(index) >= m_items.size()) index = -1;
	if (m_selectedIndex == index) return;
	m_selectedIndex = index;
	RefreshSelection();
	if (m_pSelectionController != nullptr && !m_pSelectionController->IsChanging()
		&& m_selectedIndex < static_cast<int32_t>(m_pSelectionController->PageCount()))
		m_pSelectionController->SetSelectedIndex(m_selectedIndex);
	if (dispatchEvent) DispatchEvent(EFairyGuiEventId::Changed);
}

void CGComboBox::RefreshSelection()
{
	if (m_selectedIndex >= 0 && static_cast<size_t>(m_selectedIndex) < m_items.size())
	{
		SetText(m_items[static_cast<size_t>(m_selectedIndex)].c_str());
		SetIcon(static_cast<size_t>(m_selectedIndex) < m_icons.size()
			? m_icons[static_cast<size_t>(m_selectedIndex)].c_str() : "");
	}
	else
	{
		SetText("");
		SetIcon("");
	}
}

Format::TResult<void> CGComboBox::SetupComponentExtension(const Format::FBufferView& data,
	const Format::FPackageData& packageData)
{
	m_pButtonController = FindController("button");
	m_pTitleObject = FindChildByName("title");
	m_pIconObject = FindChildByName("icon");
	if (data.IsValid())
	{
		Format::CByteBuffer buffer(data);
		buffer.SetVersion(packageData.header.version);
		buffer.SetStringTable(&packageData.stringTable);
		auto dropdown = buffer.ReadStringRef();
		if (!dropdown) return Format::TResult<void>::Failure(dropdown.Error());
		m_dropdownUrl = dropdown.TakeValue();
	}
	if (!m_listenerInstalled)
	{
		AddEventListener(EFairyGuiEventId::Click, &OnClick, this);
		m_listenerInstalled = true;
	}
	return Format::TResult<void>::Success();
}

Format::TResult<void> CGComboBox::SetupComponentAfterAdd(const Format::FBufferView& data,
	const Format::FPackageData& packageData)
{
	auto base = CGComponent::SetupComponentAfterAdd(data, packageData);
	if (!base) return base;
	Format::CByteBuffer buffer(data);
	buffer.SetVersion(packageData.header.version);
	buffer.SetStringTable(&packageData.stringTable);
	auto found = buffer.SeekBlock(0, 6);
	if (!found) return Format::TResult<void>::Failure(found.Error());
	if (!found.Value()) return Format::TResult<void>::Success();
	auto type = buffer.ReadU8();
	if (!type) return Format::TResult<void>::Failure(type.Error());
	if (type.Value() != static_cast<uint8_t>(Format::EWireObjectType::ComboBox))
		return Format::TResult<void>::Success();
	auto itemCount = buffer.ReadI16();
	if (!itemCount || itemCount.Value() < 0 || itemCount.Value() > 10000)
		return Format::TResult<void>::Failure(Format::MakeFuiError(
			Format::EFuiErrorCode::MalformedRecord, buffer.AbsoluteOffset(), "combo box item count is invalid"));
	m_items.clear();
	m_values.clear();
	m_icons.clear();
	for (int32_t index = 0; index < itemCount.Value(); ++index)
	{
		auto recordSize = buffer.ReadU16();
		if (!recordSize || recordSize.Value() > buffer.Remaining())
			return Format::TResult<void>::Failure(Format::MakeFuiError(
				Format::EFuiErrorCode::InvalidLength, buffer.AbsoluteOffset(), "combo box item record is invalid"));
		const size_t recordEnd = buffer.Position() + recordSize.Value();
		auto text = buffer.ReadStringRef();
		auto value = buffer.ReadStringRef();
		auto icon = buffer.ReadStringRef();
		if (!text || !value || !icon)
			return Format::TResult<void>::Failure(Format::MakeFuiError(
				Format::EFuiErrorCode::UnexpectedEnd, buffer.AbsoluteOffset(), "combo box item is truncated"));
		m_items.push_back(text.TakeValue());
		m_values.push_back(value.TakeValue());
		m_icons.push_back(icon.TakeValue());
		auto seek = buffer.SetPosition(recordEnd);
		if (!seek) return seek;
	}
	auto selectedTitle = buffer.ReadStringRef();
	auto selectedIcon = buffer.ReadStringRef();
	auto hasColor = buffer.ReadBool();
	if (!selectedTitle || !selectedIcon || !hasColor)
		return Format::TResult<void>::Failure(Format::MakeFuiError(
			Format::EFuiErrorCode::UnexpectedEnd, buffer.AbsoluteOffset(), "combo box selection is truncated"));
	if (hasColor.Value())
	{
		auto color = buffer.ReadU32();
		if (!color) return Format::TResult<void>::Failure(color.Error());
		if (auto* pText = dynamic_cast<CGTextField*>(m_pTitleObject)) pText->SetColor(DecodeColor(color.Value()));
	}
	auto visibleItemCount = buffer.ReadI32();
	auto popupDirection = buffer.ReadU8();
	auto selectionController = buffer.ReadI16();
	if (!visibleItemCount || !popupDirection || !selectionController)
		return Format::TResult<void>::Failure(Format::MakeFuiError(
			Format::EFuiErrorCode::UnexpectedEnd, buffer.AbsoluteOffset(), "combo box setup is truncated"));
	m_visibleItemCount = visibleItemCount.Value();
	m_popupDirection = popupDirection.Value();
	if (m_visibleItemCount <= 0 || m_popupDirection > 2)
		return Format::TResult<void>::Failure(Format::MakeFuiError(
			Format::EFuiErrorCode::MalformedRecord, data.Offset(), "combo box popup settings are invalid"));
	if (selectionController.Value() >= 0 && Parent() != nullptr)
		m_pSelectionController = Parent()->ControllerAt(static_cast<size_t>(selectionController.Value()));
	if (!selectedTitle.Value().empty())
	{
		const auto iterator = std::find(m_items.begin(), m_items.end(), selectedTitle.Value());
		m_selectedIndex = iterator != m_items.end() ? static_cast<int32_t>(iterator - m_items.begin()) : -1;
		SetText(selectedTitle.Value().c_str());
	}
	else if (!m_items.empty())
	{
		m_selectedIndex = 0;
		SetText(m_items[0].c_str());
	}
	if (!selectedIcon.Value().empty()) SetIcon(selectedIcon.Value().c_str());
	else if (m_selectedIndex >= 0 && static_cast<size_t>(m_selectedIndex) < m_icons.size())
		SetIcon(m_icons[static_cast<size_t>(m_selectedIndex)].c_str());
	m_dropdownItemsDirty = true;
	if (!RefreshDropdownItems())
		return Format::TResult<void>::Failure(Format::MakeFuiError(
			Format::EFuiErrorCode::MissingReference, data.Offset(),
			"combo box dropdown item could not be created"));
	return Format::TResult<void>::Success();
}

void CGComboBox::HandleControllerChanged(CController& controller)
{
	CGComponent::HandleControllerChanged(controller);
	if (&controller == m_pSelectionController)
		SetSelectedIndex(controller.SelectedIndex(), false);
}

void CGComboBox::SetDropdown(std::unique_ptr<CGObject> dropdown, CGList* pList,
	FDropdownItemFactory itemFactory)
{
	if (m_pDropdownList != nullptr && m_dropdownChangedListener.IsValid())
		m_pDropdownList->RemoveEventListener(m_dropdownChangedListener);
	m_ownedDropdown = std::move(dropdown);
	m_pDropdown = m_ownedDropdown.get();
	m_pDropdownList = pList;
	m_dropdownItemFactory = std::move(itemFactory);
	m_dropdownChangedListener.Reset();
	m_dropdownItemsDirty = true;
	if (m_pDropdown != nullptr)
	{
		m_pDropdown->SetVisible(false);
		if (m_pDropdownList != nullptr)
		{
			m_dropdownWidthDelta = m_pDropdown->Size().x - m_pDropdownList->Size().x;
			// Match the relations installed by upstream GComboBox without creating
			// a reciprocal dependency cycle in the pull-based relation solver.
			m_pDropdownList->Relations().Remove(*m_pDropdown, ERelationType::Width);
			m_pDropdownList->Relations().Remove(*m_pDropdown, ERelationType::Height);
			m_pDropdown->Relations().Remove(*m_pDropdownList, ERelationType::Width);
			m_pDropdown->Relations().Add(*m_pDropdownList, ERelationType::Height);
		}
	}
	if (m_pDropdownList != nullptr)
		m_dropdownChangedListener = m_pDropdownList->AddEventListener(
			EFairyGuiEventId::Changed, &OnDropdownChanged, this);
}

bool CGComboBox::RefreshDropdownItems()
{
	if (!m_dropdownItemsDirty) return true;
	if (m_pDropdownList == nullptr) return true;
	while (m_pDropdownList->ChildCount() > 0)
		m_pDropdownList->RemoveChild(m_pDropdownList->ChildAt(m_pDropdownList->ChildCount() - 1));
	for (size_t index = 0; index < m_items.size(); ++index)
	{
		std::unique_ptr<CGObject> item = m_dropdownItemFactory ? m_dropdownItemFactory() : nullptr;
		if (!item) return false;
		item->SetText(m_items[index].c_str());
		item->SetIcon(index < m_icons.size() ? m_icons[index].c_str() : "");
		item->SetName(index < m_values.size() ? m_values[index] : std::string{});
		if (!m_pDropdownList->AddChild(std::move(item))) return false;
	}
	m_pDropdownList->LayoutItems();
	if (m_pDropdown != nullptr)
	{
		const float dropdownWidth = Size().x;
		const float listWidth = std::max(0.0f, dropdownWidth - m_dropdownWidthDelta);
		float listHeight = 0.0f;
		if (m_pDropdownList->ChildCount() > 0)
		{
			const size_t visibleCount = std::min(static_cast<size_t>(m_visibleItemCount),
				m_pDropdownList->ChildCount());
			listHeight = m_pDropdownList->ChildAt(0)->Size().y * visibleCount;
		}
		m_pDropdown->SetSize(dropdownWidth, m_pDropdown->Size().y);
		m_pDropdownList->SetSize(listWidth, listHeight);
		// The list keeps all items so a scroll pane can reach the remaining
		// entries, but the popup viewport must expose at most visibleItemCount.
		m_pDropdownList->SetClipToBounds(true);
		if (auto* pDropdownComponent = dynamic_cast<CGComponent*>(m_pDropdown))
			pDropdownComponent->ResolveRelations();
	}
	m_dropdownItemsDirty = false;
	return true;
}

void CGComboBox::OnClick(SFairyGuiEvent& event, void* pUserData)
{
	auto* comboBox = static_cast<CGComboBox*>(pUserData);
	if (comboBox->m_items.empty()) return;
	CGRoot* pRoot = CGRoot::FindFor(comboBox);
	if (pRoot != nullptr && comboBox->m_pDropdown != nullptr)
	{
		if (pRoot->IsPopupShown(comboBox->m_pDropdown)) pRoot->HidePopup(comboBox->m_pDropdown);
		else
		{
			if (!comboBox->RefreshDropdownItems()) return;
			if (comboBox->m_pDropdownList != nullptr)
				comboBox->m_pDropdownList->SetSelectedIndexSilently(-1);
			if (comboBox->m_ownedDropdown)
				comboBox->m_pDropdown = pRoot->ShowPopup(std::move(comboBox->m_ownedDropdown), comboBox,
					comboBox->m_popupDirection == 2 ? EPopupDirection::Up
					: comboBox->m_popupDirection == 1 ? EPopupDirection::Down : EPopupDirection::Auto);
			else pRoot->ShowPopup(comboBox->m_pDropdown, comboBox,
				comboBox->m_popupDirection == 2 ? EPopupDirection::Up
				: comboBox->m_popupDirection == 1 ? EPopupDirection::Down : EPopupDirection::Auto);
		}
	}
	(void)event;
}

void CGComboBox::OnDropdownChanged(SFairyGuiEvent&, void* pUserData)
{
	auto* comboBox = static_cast<CGComboBox*>(pUserData);
	if (comboBox->m_pDropdownList == nullptr) return;
	comboBox->SetSelectedIndex(comboBox->m_pDropdownList->SelectedIndex(), true);
	if (CGRoot* pRoot = CGRoot::FindFor(comboBox)) pRoot->HidePopup(comboBox->m_pDropdown);
}

void CGComboBox::OnDispose()
{
	if (m_pDropdownList != nullptr && m_dropdownChangedListener.IsValid())
		m_pDropdownList->RemoveEventListener(m_dropdownChangedListener);
	m_dropdownChangedListener.Reset();
	if (CGRoot* pRoot = CGRoot::FindFor(this))
	{
		pRoot->HidePopup(m_pDropdown);
		if (m_pDropdown != nullptr && m_pDropdown->Parent() == pRoot)
			pRoot->RemoveChild(m_pDropdown);
	}
	m_ownedDropdown.reset();
	m_pDropdown = nullptr;
	m_pDropdownList = nullptr;
	m_dropdownItemFactory = {};
	CGComponent::OnDispose();
}
}
