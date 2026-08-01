#pragma once

#include "../../Interface/FairyGuiHandles.h"

namespace Cry::FairyGUI
{
class CGObject;
class CUIContext;

class CFocusManager
{
public:
	explicit CFocusManager(CUIContext& context) : m_context(context) {}
	bool SetFocus(CGObject* pObject);
	void ClearFocus() { SetFocus(nullptr); }
	CGObject* FocusedObject() const;
	SFairyGuiObjectHandle FocusedHandle() const { return m_focused; }
	void OnObjectDisposing(CGObject& object);
	void Reset();

private:
	CUIContext& m_context;
	SFairyGuiObjectHandle m_focused;
};
}
