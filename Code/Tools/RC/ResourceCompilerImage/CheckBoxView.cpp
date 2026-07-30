// Copyright 2009-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "stdafx.h"
#include "CheckBoxView.h"

void CheckBoxView::OnTinyDocumentChanged(TinyDocument<bool>* pDocument)
{
	this->UpdateView();
}

CheckBoxView::CheckBoxView()
:	pDocument(0)
{
}

CheckBoxView::~CheckBoxView()
{
	this->ClearDocument();
}

void CheckBoxView::SetDocument(TinyDocument<bool>* pDocument)
{
	this->ClearDocument();

	if (pDocument != 0)
	{
		this->pDocument = pDocument;
		this->pDocument->AddListener(this);
		this->UpdateView();
	}
}

void CheckBoxView::ClearDocument()
{
	if (this->pDocument != 0)
	{
		this->pDocument->RemoveListener(this);
		this->pDocument = 0;
	}
}


LRESULT CheckBoxView::OnChange()
{
	if (this->pDocument != 0)
	{
		const bool value = (::SendMessage(m_hWnd, BM_GETCHECK, 0, 0) != 0);

		this->pDocument->SetValue(value);

	}

	return 0;
}

LRESULT CheckBoxView::OnKeyDown(WPARAM wParam, bool& handled)
{
	// Check whether we are interested in this key.
	switch (wParam)
	{
	case VK_TAB:
	case VK_RETURN:
		::SetFocus(GetAncestor(m_hWnd, GA_ROOT));
		handled = true;
		break;
	default:
		handled = false;
		break;
	}
	return 0;
}


BOOL CheckBoxView::SubclassWindow(HWND hWnd)
{
	const BOOL bSubclassSuccessful = Attach(hWnd);

	if (bSubclassSuccessful)
	{
		this->UpdateView();
	}

	return bSubclassSuccessful;
}

LRESULT CheckBoxView::HandleMessage(UINT message, WPARAM wParam, LPARAM lParam, bool& handled)
{
	if (message == Win32View::ReflectMessage(WM_COMMAND) && HIWORD(wParam) == BN_CLICKED)
	{
		handled = true;
		return OnChange();
	}
	if (message == WM_KEYDOWN)
		return OnKeyDown(wParam, handled);

	handled = false;
	return 0;
}

void CheckBoxView::UpdateView()
{
	if (this->m_hWnd != 0 && this->pDocument != 0)
	{
    	const bool value = this->pDocument->GetValue();
		::SendMessage(m_hWnd, BM_SETCHECK, (value ? 1 : 0), 0);
	}
}
