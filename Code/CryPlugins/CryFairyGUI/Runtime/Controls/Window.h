#pragma once

#include "GComponent.h"

namespace Cry::FairyGUI
{
class CGRoot;

class CGWindow : public CGComponent
{
public:
	explicit CGWindow(CUIContext& context);

	void CenterOn(const CGRoot& root);
	void Show(CGRoot& root, bool modal = false);
	void Hide();
	bool IsShown() const { return m_shown; }
	bool IsModal() const { return m_modal; }
	void SetModal(bool modal) { m_modal = modal; }
	void SetCloseOnEscape(bool close) { m_closeOnEscape = close; }
	bool CloseOnEscape() const { return m_closeOnEscape; }

private:
	friend class CGRoot;
	void SetShown(bool shown) { m_shown = shown; }

	bool m_shown = false;
	bool m_modal = false;
	bool m_closeOnEscape = true;
};
}
