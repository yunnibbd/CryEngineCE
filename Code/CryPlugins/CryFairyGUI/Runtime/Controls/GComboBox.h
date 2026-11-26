#pragma once

#include "GComponent.h"

#include <functional>
#include <vector>

namespace Cry::FairyGUI
{
class CGList;
class CGTextField;

class CGComboBox final : public CGComponent
{
public:
	using FDropdownItemFactory = std::function<std::unique_ptr<CGObject>()>;

	explicit CGComboBox(CUIContext& context) : CGComponent(context, EObjectType::ComboBox)
	{
		SetFocusable(true);
	}

	void SetText(const char* text) override;
	void SetIcon(const char* packageUrl) override;
	const std::string& GetText() const override { return m_text; }
	const std::string& GetIcon() const override { return m_icon; }
	void SetSelectedIndex(int32_t index, bool dispatchEvent = false);
	int32_t SelectedIndex() const { return m_selectedIndex; }
	const std::string& SelectedValue() const;
	const std::string& DropdownUrl() const { return m_dropdownUrl; }
	const std::vector<std::string>& Items() const { return m_items; }
	const std::vector<std::string>& Values() const { return m_values; }
	const std::vector<std::string>& Icons() const { return m_icons; }
	int32_t VisibleItemCount() const { return m_visibleItemCount; }
	void SetDropdown(std::unique_ptr<CGObject> dropdown, CGList* pList,
		FDropdownItemFactory itemFactory = {});
	Format::TResult<void> SetupComponentExtension(const Format::FBufferView& data,
		const Format::FPackageData& packageData) override;
	Format::TResult<void> SetupComponentAfterAdd(const Format::FBufferView& data,
		const Format::FPackageData& packageData) override;
	void HandleControllerChanged(CController& controller) override;

private:
	static void OnClick(SFairyGuiEvent& event, void* pUserData);
	static void OnDropdownChanged(SFairyGuiEvent& event, void* pUserData);
	void RefreshSelection();
	bool RefreshDropdownItems();
	CGObject* ResolveDropdown() const;
	CGList* ResolveDropdownList() const;
	void OnDispose() override;

	CGObject* m_pTitleObject = nullptr;
	CGObject* m_pIconObject = nullptr;
	CController* m_pButtonController = nullptr;
	CController* m_pSelectionController = nullptr;
	std::unique_ptr<CGObject> m_ownedDropdown;
	CGObject* m_pDropdown = nullptr;
	CGList* m_pDropdownList = nullptr;
	SFairyGuiObjectHandle m_dropdownHandle;
	SFairyGuiObjectHandle m_dropdownListHandle;
	FDropdownItemFactory m_dropdownItemFactory;
	std::vector<std::string> m_items;
	std::vector<std::string> m_values;
	std::vector<std::string> m_icons;
	std::string m_text;
	std::string m_icon;
	std::string m_dropdownUrl;
	int32_t m_selectedIndex = -1;
	int32_t m_visibleItemCount = 0;
	uint8_t m_popupDirection = 0;
	float m_dropdownWidthDelta = 0.0f;
	bool m_listenerInstalled = false;
	bool m_dropdownItemsDirty = true;
	SFairyGuiListenerHandle m_dropdownChangedListener;
};
}
