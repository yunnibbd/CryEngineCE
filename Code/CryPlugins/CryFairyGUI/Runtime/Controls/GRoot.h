#pragma once

#include "GComponent.h"

#include <memory>
#include <vector>

namespace Cry::FairyGUI
{
class CGWindow;

enum class EPopupDirection : uint8_t
{
	Auto,
	Down,
	Up
};

class CGRoot final : public CGComponent
{
public:
	explicit CGRoot(CUIContext& context, std::shared_ptr<CContainer> displayContainer = {});
	using CGObject::BringToFront;

	CGObject* ShowPopup(std::unique_ptr<CGObject> popup, CGObject* pTarget = nullptr,
		EPopupDirection direction = EPopupDirection::Auto);
	bool ShowPopup(CGObject* pPopup, CGObject* pTarget = nullptr,
		EPopupDirection direction = EPopupDirection::Auto);
	void HidePopup(CGObject* pPopup = nullptr);
	void HideAllPopups();
	size_t PopupCount() const { return m_popupStack.size(); }
	bool IsPopupShown(const CGObject* pPopup) const;
	CGObject* ShowTooltips(const std::string& text, CGObject* pTarget = nullptr);
	void HideTooltips();
	CGObject* TooltipsPane() const;

	CGWindow* ShowWindow(std::unique_ptr<CGWindow> window, bool modal = false);
	void ShowWindow(CGWindow& window, bool modal = false);
	void HideWindow(CGWindow& window);
	void BringToFront(CGObject& object);

	static CGRoot* FindFor(const CGObject* pObject);

private:
	static void OnRootPointerDown(SFairyGuiEvent& event, void* pUserData);
	void PositionPopup(CGObject& popup, const CGObject* pTarget, EPopupDirection direction);
	void CompactPopups();
	bool IsDescendantOf(const CGObject* pObject, const CGObject* pAncestor) const;

	std::vector<SFairyGuiObjectHandle> m_popupStack;
	std::vector<SFairyGuiObjectHandle> m_windows;
	SFairyGuiObjectHandle m_tooltipsPane;
	SFairyGuiListenerHandle m_pointerListener;
};
}
