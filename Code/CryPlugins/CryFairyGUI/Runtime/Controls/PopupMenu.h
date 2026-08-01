#pragma once

#include "GRoot.h"

#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace Cry::FairyGUI
{
class CGList;

class CPopupMenu
{
public:
	using FCallback = std::function<void()>;

	CPopupMenu(CUIContext& context, CGRoot& root);
	void AddItem(std::string caption, FCallback callback = {});
	void AddSeparator();
	void ClearItems();
	void Show(CGObject* pTarget = nullptr, EPopupDirection direction = EPopupDirection::Auto);
	void Hide();
	CGComponent* ContentPane() const { return m_pPane; }

private:
	static void OnListChanged(SFairyGuiEvent& event, void* pUserData);

	CUIContext& m_context;
	CGRoot& m_root;
	std::unique_ptr<CGComponent> m_ownedPane;
	CGComponent* m_pPane = nullptr;
	CGList* m_pList = nullptr;
	std::vector<FCallback> m_callbacks;
	SFairyGuiListenerHandle m_changedListener;
};
}
