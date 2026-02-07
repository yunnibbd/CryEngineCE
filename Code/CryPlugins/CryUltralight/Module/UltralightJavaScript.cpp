#include "StdAfx.h"
#include "UltralightJavaScript.h"
#include "UltralightView.h"
#include <JavaScriptCore/JSRetainPtr.h>

namespace CryUltralight
{

void CUltralightJavaScript::Initial(CUltralightView* view)
{
	m_pUltralightView = view;
	view->m_view->set_load_listener(this);
}

void CUltralightJavaScript::OnDOMReady(ultralight::View* caller, uint64_t frame_id, bool is_main_frame, const ultralight::String& url)
{
	if (!is_main_frame)
		return;
	// Acquire the JS execution context for the current page.
	//auto scoped_context = caller->LockJSContext();

	// Typecast to the underlying JSContextRef.
	//JSContextRef ctx = (*scoped_context);
}

}
