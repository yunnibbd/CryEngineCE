#include "FocusManager.h"

#include "../Controls/GObject.h"
#include "../Foundation/UIContext.h"

namespace Cry::FairyGUI
{
CGObject* CFocusManager::FocusedObject() const
{
	return m_context.Objects().ResolveAs<CGObject>(m_focused);
}

bool CFocusManager::SetFocus(CGObject* pObject)
{
	if (pObject != nullptr && (pObject->IsDisposed() || !pObject->IsFocusable())) return false;
	const SFairyGuiObjectHandle next = pObject != nullptr ? pObject->GetHandle() : SFairyGuiObjectHandle{};
	if (next == m_focused) return true;
	if (CGObject* pPrevious = FocusedObject()) pPrevious->DispatchEvent(EFairyGuiEventId::FocusOut);
	m_focused = next;
	if (pObject != nullptr) pObject->DispatchEvent(EFairyGuiEventId::FocusIn);
	return true;
}

void CFocusManager::OnObjectDisposing(CGObject& object)
{
	if (m_focused == object.GetHandle()) ClearFocus();
}

void CFocusManager::Reset()
{
	ClearFocus();
	m_focused.Reset();
}
}
