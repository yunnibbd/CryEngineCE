// Copyright 2009-2021 Crytek GmbH / Crytek Group. All rights reserved.

#ifndef __CHECKBOXVIEW_H__
#define __CHECKBOXVIEW_H__

#include "TinyDocument.h"
#include "Win32View.h"

class CheckBoxView : public Win32View::CControlSubclass, public TinyDocument<bool>::Listener
{
public:
	CheckBoxView();
	~CheckBoxView();
	void SetDocument(TinyDocument<bool>* pDocument);
	void ClearDocument();
	BOOL SubclassWindow(HWND hWnd);
	void UpdateView();

private:
	virtual void OnTinyDocumentChanged(TinyDocument<bool>* pDocument) override;
	virtual LRESULT HandleMessage(UINT message, WPARAM wParam, LPARAM lParam, bool& handled) override;
	LRESULT OnChange();
	LRESULT OnKeyDown(WPARAM wParam, bool& handled);

	TinyDocument<bool>* pDocument;
};

#endif //__CHECKBOXVIEW_H__
