// Copyright 2005-2021 Crytek GmbH / Crytek Group. All rights reserved.

#ifndef __FLOATEDITVIEW_H__
#define __FLOATEDITVIEW_H__

#include "TinyDocument.h"
#include "Win32View.h"

class FloatEditView : public Win32View::CControlSubclass, public TinyDocument<float>::Listener
{
public:
	FloatEditView();
	~FloatEditView();
	void SetDocument(TinyDocument<float>* pDocument);
	void ClearDocument();
	BOOL SubclassWindow(HWND hWnd);
	void UpdateText();

private:
	virtual void OnTinyDocumentChanged(TinyDocument<float>* pDocument) override;
	virtual LRESULT HandleMessage(UINT message, WPARAM wParam, LPARAM lParam, bool& handled) override;
	LRESULT OnKillFocus();
	LRESULT OnKeyDown(WPARAM wParam, bool& handled);

	TinyDocument<float>* pDocument;
};

#endif //__FLOATEDITVIEW_H__
