// Copyright 2005-2021 Crytek GmbH / Crytek Group. All rights reserved.

#ifndef __SLIDERVIEW_H__
#define __SLIDERVIEW_H__

#include "TinyDocument.h"
#include "Win32View.h"

class SliderView : public Win32View::CControlSubclass, public TinyDocument<float>::Listener
{
public:
	SliderView();
	~SliderView();
	void SetDocument(TinyDocument<float>* pDocument);
	void ClearDocument();
	BOOL SubclassWindow(HWND hWnd);
	void UpdatePosition();

private:
	virtual void OnTinyDocumentChanged(TinyDocument<float>* pDocument) override;
	virtual LRESULT HandleMessage(UINT message, WPARAM wParam, LPARAM lParam, bool& handled) override;

	LRESULT OnScroll();
	TinyDocument<float>* pDocument;
};

#endif //__SLIDERVIEW_H__
