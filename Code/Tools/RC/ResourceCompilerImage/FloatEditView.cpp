// Copyright 2005-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "stdafx.h"
#include "FloatEditView.h"

void FloatEditView::OnTinyDocumentChanged(TinyDocument<float>* pDocument)
{
	this->UpdateText();
}

FloatEditView::FloatEditView()
:	pDocument(0)
{
}

FloatEditView::~FloatEditView()
{
	this->ClearDocument();
}

void FloatEditView::SetDocument(TinyDocument<float>* pDocument)
{
	this->ClearDocument();

	if (pDocument != 0)
	{
		this->pDocument = pDocument;
		this->pDocument->AddListener(this);
		this->UpdateText();
	}
}

void FloatEditView::ClearDocument()
{
	if (this->pDocument != 0)
	{
		this->pDocument->RemoveListener(this);
		this->pDocument = 0;
	}
}

LRESULT FloatEditView::OnKillFocus()
{
	if (this->pDocument != 0)
	{
		char szText[1024];
		::GetWindowText(m_hWnd, szText, sizeof(szText));

		float fValue = 0;
		if (sscanf(szText,"%f",&fValue) == 1)
		{
			if (fValue < this->pDocument->GetMin())
				fValue = this->pDocument->GetMin();
			if (fValue > this->pDocument->GetMax())
				fValue = this->pDocument->GetMax();
			this->pDocument->SetValue(fValue);
		}
	}

	return 0;
}

LRESULT FloatEditView::OnKeyDown(WPARAM wParam, bool& handled)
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

BOOL FloatEditView::SubclassWindow(HWND hWnd)
{
	const BOOL bSubclassSuccessful = Attach(hWnd);

	if (bSubclassSuccessful)
	{
		// Set the text.
		this->UpdateText();
	}

	return bSubclassSuccessful;
}

LRESULT FloatEditView::HandleMessage(UINT message, WPARAM wParam, LPARAM lParam, bool& handled)
{
	if (message == Win32View::ReflectMessage(WM_COMMAND) && HIWORD(wParam) == EN_KILLFOCUS)
	{
		handled = true;
		return OnKillFocus();
	}
	if (message == WM_KEYDOWN)
		return OnKeyDown(wParam, handled);

	handled = false;
	return 0;
}

void FloatEditView::UpdateText()
{
	if (this->m_hWnd != 0 && this->pDocument != 0)
	{
		// Update the text of the window.
		char str[128];
		cry_sprintf( str,"%g",this->pDocument->GetValue() );
		::SetWindowText(m_hWnd, str);
	}
}
