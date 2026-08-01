#include "PopupMenu.h"

#include "GList.h"
#include "GTextField.h"

namespace Cry::FairyGUI
{
CPopupMenu::CPopupMenu(CUIContext& context, CGRoot& root)
	: m_context(context)
	, m_root(root)
	, m_ownedPane(std::make_unique<CGComponent>(context))
{
	m_pPane = m_ownedPane.get();
	m_pPane->SetName("PopupMenu");
	m_pPane->SetSize(200.0f, 0.0f);
	auto list = std::make_unique<CGList>(context);
	m_pList = list.get();
	m_pList->SetName("list");
	m_pList->SetSize(200.0f, 0.0f);
	m_pPane->AddChild(std::move(list));
	m_changedListener = m_pList->AddEventListener(EFairyGuiEventId::Changed, &OnListChanged, this);
}

void CPopupMenu::AddItem(std::string caption, FCallback callback)
{
	if (m_pList == nullptr) return;
	auto item = std::make_unique<CGTextField>(m_context);
	item->SetText(caption.c_str());
	item->SetSize(m_pPane->Size().x, 24.0f);
	m_pList->AddChild(std::move(item));
	m_callbacks.push_back(std::move(callback));
	m_pList->SetSize(m_pList->Size().x, static_cast<float>(m_callbacks.size()) * 24.0f);
	m_pPane->SetSize(m_pPane->Size().x, m_pList->Size().y);
}

void CPopupMenu::AddSeparator()
{
	AddItem({}, {});
}

void CPopupMenu::ClearItems()
{
	if (m_pList == nullptr) return;
	while (m_pList->ChildCount() > 0) m_pList->RemoveChild(m_pList->ChildAt(m_pList->ChildCount() - 1));
	m_callbacks.clear();
	m_pList->SetSize(m_pList->Size().x, 0.0f);
	m_pPane->SetSize(m_pPane->Size().x, 0.0f);
}

void CPopupMenu::Show(CGObject* pTarget, EPopupDirection direction)
{
	if (m_ownedPane) m_pPane = static_cast<CGComponent*>(m_root.ShowPopup(std::move(m_ownedPane), pTarget, direction));
	else m_root.ShowPopup(m_pPane, pTarget, direction);
}

void CPopupMenu::Hide()
{
	m_root.HidePopup(m_pPane);
}

void CPopupMenu::OnListChanged(SFairyGuiEvent&, void* pUserData)
{
	auto* pMenu = static_cast<CPopupMenu*>(pUserData);
	const int32_t index = pMenu->m_pList != nullptr ? pMenu->m_pList->SelectedIndex() : -1;
	if (index >= 0 && static_cast<size_t>(index) < pMenu->m_callbacks.size()
		&& pMenu->m_callbacks[static_cast<size_t>(index)])
		pMenu->m_callbacks[static_cast<size_t>(index)]();
	pMenu->Hide();
}
}
