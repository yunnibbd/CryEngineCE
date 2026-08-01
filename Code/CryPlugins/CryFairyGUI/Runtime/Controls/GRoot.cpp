#include "GRoot.h"

#include "GGraph.h"
#include "GTextField.h"
#include "Window.h"

#include <algorithm>

namespace Cry::FairyGUI
{
CGRoot::CGRoot(CUIContext& context, std::shared_ptr<CContainer> displayContainer)
	: CGComponent(context, EObjectType::Component,
		displayContainer ? std::move(displayContainer) : std::make_shared<CContainer>())
{
	SetName("GRoot");
	m_pointerListener = AddEventListenerEx(EFairyGuiEventId::PointerDown,
		&OnRootPointerDown, this, true, 1000, false);
}

CGRoot* CGRoot::FindFor(const CGObject* pObject)
{
	for (const CGObject* pCurrent = pObject; pCurrent != nullptr; pCurrent = pCurrent->Parent())
		if (auto* pRoot = const_cast<CGRoot*>(dynamic_cast<const CGRoot*>(pCurrent))) return pRoot;
	return nullptr;
}

bool CGRoot::IsDescendantOf(const CGObject* pObject, const CGObject* pAncestor) const
{
	for (const CGObject* pCurrent = pObject; pCurrent != nullptr; pCurrent = pCurrent->Parent())
		if (pCurrent == pAncestor) return true;
	return false;
}

void CGRoot::CompactPopups()
{
	m_popupStack.erase(std::remove_if(m_popupStack.begin(), m_popupStack.end(), [this](SFairyGuiObjectHandle handle)
	{
		CGObject* pObject = Context().Objects().ResolveAs<CGObject>(handle);
		return pObject == nullptr || pObject->Parent() != this;
	}), m_popupStack.end());
}

void CGRoot::PositionPopup(CGObject& popup, const CGObject* pTarget, EPopupDirection direction)
{
	FVec2 position;
	if (pTarget != nullptr)
	{
		const FRect targetBounds = pTarget->DisplayObject()->WorldBounds();
		const FVec2 below = DisplayObject()->GlobalToLocal({ targetBounds.x, targetBounds.y + targetBounds.height });
		const FVec2 above = DisplayObject()->GlobalToLocal({ targetBounds.x, targetBounds.y });
		const bool useUp = direction == EPopupDirection::Up
			|| (direction == EPopupDirection::Auto && below.y + popup.Size().y > Size().y
				&& above.y >= popup.Size().y);
		position = useUp ? FVec2{ above.x, above.y - popup.Size().y } : below;
	}
	position.x = std::max(0.0f, std::min(position.x, std::max(0.0f, Size().x - popup.Size().x)));
	position.y = std::max(0.0f, std::min(position.y, std::max(0.0f, Size().y - popup.Size().y)));
	popup.SetPosition(position.x, position.y);
}

CGObject* CGRoot::ShowPopup(std::unique_ptr<CGObject> popup, CGObject* pTarget,
	EPopupDirection direction)
{
	if (!popup) return nullptr;
	CGObject* pPopup = popup.get();
	if (!AddChild(std::move(popup))) return nullptr;
	ShowPopup(pPopup, pTarget, direction);
	return pPopup;
}

bool CGRoot::ShowPopup(CGObject* pPopup, CGObject* pTarget, EPopupDirection direction)
{
	if (pPopup == nullptr || pPopup->IsDisposed() || pPopup->Parent() != this) return false;
	CompactPopups();
	m_popupStack.erase(std::remove(m_popupStack.begin(), m_popupStack.end(), pPopup->GetHandle()),
		m_popupStack.end());
	m_popupStack.push_back(pPopup->GetHandle());
	pPopup->SetVisible(true);
	PositionPopup(*pPopup, pTarget, direction);
	BringToFront(*pPopup);
	return true;
}

void CGRoot::HidePopup(CGObject* pPopup)
{
	CompactPopups();
	if (m_popupStack.empty()) return;
	if (pPopup == nullptr)
	{
		if (CGObject* pTop = Context().Objects().ResolveAs<CGObject>(m_popupStack.back())) pTop->SetVisible(false);
		m_popupStack.pop_back();
		return;
	}
	const auto iterator = std::find(m_popupStack.begin(), m_popupStack.end(), pPopup->GetHandle());
	if (iterator == m_popupStack.end()) return;
	for (auto current = iterator; current != m_popupStack.end(); ++current)
		if (CGObject* pObject = Context().Objects().ResolveAs<CGObject>(*current)) pObject->SetVisible(false);
	m_popupStack.erase(iterator, m_popupStack.end());
}

void CGRoot::HideAllPopups()
{
	for (SFairyGuiObjectHandle handle : m_popupStack)
		if (CGObject* pObject = Context().Objects().ResolveAs<CGObject>(handle)) pObject->SetVisible(false);
	m_popupStack.clear();
}

bool CGRoot::IsPopupShown(const CGObject* pPopup) const
{
	return pPopup != nullptr && pPopup->IsVisible()
		&& std::find(m_popupStack.begin(), m_popupStack.end(), pPopup->GetHandle()) != m_popupStack.end();
}

CGObject* CGRoot::TooltipsPane() const
{
	return Context().Objects().ResolveAs<CGObject>(m_tooltipsPane);
}

CGObject* CGRoot::ShowTooltips(const std::string& text, CGObject* pTarget)
{
	HideTooltips();
	if (text.empty()) return nullptr;
	auto pane = std::make_unique<CGComponent>(Context());
	pane->SetName("Tooltips");
	pane->SetTouchable(false);
	auto label = std::make_unique<CGTextField>(Context());
	CGTextField* pLabel = label.get();
	label->SetTouchable(false);
	label->SetTextFormat({}, 14.0f, { 1.0f, 1.0f, 1.0f, 1.0f },
		0, 0, 0.0f, 0.0f, false, false, false, true);
	label->SetAutoSize(1);
	label->SetText(text.c_str());
	label->SetPosition(6.0f, 4.0f);
	const float width = std::max(24.0f, pLabel->Size().x + 12.0f);
	const float height = std::max(22.0f, pLabel->Size().y + 8.0f);
	pane->SetSize(width, height);
	auto background = std::make_unique<CGGraph>(Context());
	background->SetTouchable(false);
	background->SetSize(width, height);
	background->ShapeNode()->SetShape(1, 1.0f,
		{ 0.1f, 0.1f, 0.1f, 1.0f }, { 0.04f, 0.04f, 0.04f, 0.94f });
	pane->AddChild(std::move(background));
	pane->AddChild(std::move(label));
	CGObject* pPane = pane.get();
	if (!AddChild(std::move(pane))) return nullptr;
	m_tooltipsPane = pPane->GetHandle();
	PositionPopup(*pPane, pTarget, EPopupDirection::Auto);
	BringToFront(*pPane);
	return pPane;
}

void CGRoot::HideTooltips()
{
	CGObject* pPane = TooltipsPane();
	m_tooltipsPane = {};
	if (pPane == nullptr || pPane->Parent() != this) return;
	std::unique_ptr<CGObject> removed = RemoveChild(pPane);
	if (removed) removed->Dispose();
}

CGWindow* CGRoot::ShowWindow(std::unique_ptr<CGWindow> window, bool modal)
{
	if (!window) return nullptr;
	CGWindow* pWindow = window.get();
	if (!AddChild(std::move(window))) return nullptr;
	ShowWindow(*pWindow, modal);
	return pWindow;
}

void CGRoot::ShowWindow(CGWindow& window, bool modal)
{
	if (window.Parent() != this || window.IsDisposed()) return;
	window.SetModal(modal);
	window.SetVisible(true);
	window.SetShown(true);
	if (window.Position().x == 0.0f && window.Position().y == 0.0f)
		window.CenterOn(*this);
	m_windows.erase(std::remove(m_windows.begin(), m_windows.end(), window.GetHandle()), m_windows.end());
	m_windows.push_back(window.GetHandle());
	BringToFront(window);
}

void CGRoot::HideWindow(CGWindow& window)
{
	window.SetShown(false);
	window.SetVisible(false);
	m_windows.erase(std::remove(m_windows.begin(), m_windows.end(), window.GetHandle()), m_windows.end());
}

void CGRoot::BringToFront(CGObject& object)
{
	if (object.Parent() == this) SetChildIndex(&object, ChildCount() - 1);
}

void CGRoot::OnRootPointerDown(SFairyGuiEvent& event, void* pUserData)
{
	auto* pRoot = static_cast<CGRoot*>(pUserData);
	pRoot->CompactPopups();
	if (pRoot->m_popupStack.empty()) return;
	CGObject* pTarget = pRoot->Context().Objects().ResolveAs<CGObject>(event.target);
	CGObject* pTop = pRoot->Context().Objects().ResolveAs<CGObject>(pRoot->m_popupStack.back());
	if (pTop != nullptr && !pRoot->IsDescendantOf(pTarget, pTop)) pRoot->HideAllPopups();
}
}
