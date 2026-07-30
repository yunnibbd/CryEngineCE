// Copyright 2005-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "stdafx.h"
#include "SliderView.h"

void SliderView::OnTinyDocumentChanged(TinyDocument<float>* pDocument)
{
	this->UpdatePosition();
}

void SliderView::UpdatePosition()
{
	float fValue = pDocument->GetValue();
	fValue -= pDocument->GetMin();
	fValue /= pDocument->GetMax() - pDocument->GetMin();
	::SendMessage(m_hWnd, TBM_SETPOS, TRUE, int(fValue * 1000.0f));
}

LRESULT SliderView::OnScroll()
{
	if (this->pDocument != 0)
	{
		float fValue = float(::SendMessage(m_hWnd, TBM_GETPOS, 0, 0)) / 1000.0f;
		fValue *= this->pDocument->GetMax() - this->pDocument->GetMin();
		fValue += this->pDocument->GetMin();
		this->pDocument->SetValue(fValue);
	}

	// Is this the correct return value?
	return 0;
}

SliderView::SliderView()
:	pDocument(0)
{
}

SliderView::~SliderView()
{
	this->ClearDocument();
}

void SliderView::SetDocument(TinyDocument<float>* pDocument)
{
	this->ClearDocument();

	if (pDocument != 0)
	{
		this->pDocument = pDocument;
		this->pDocument->AddListener(this);
	}
}

void SliderView::ClearDocument()
{
	if (this->pDocument != 0)
	{
		this->pDocument->RemoveListener(this);
		this->pDocument = 0;
	}
}

BOOL SliderView::SubclassWindow(HWND hWnd)
{
	const BOOL bSubclassSuccessful = Attach(hWnd);

	if (bSubclassSuccessful)
	{
		// Set the maximum value.
		::SendMessage(m_hWnd,
			TBM_SETRANGE,    // message ID
			(WPARAM) TRUE,          // = (WPARAM) (BOOL) fRedraw
			(LPARAM) MAKELONG(0, 1000)              // = (LPARAM) MAKELONG (lMinimum, lMaximum)
			);
	}

	return bSubclassSuccessful;
}

LRESULT SliderView::HandleMessage(UINT message, WPARAM wParam, LPARAM lParam, bool& handled)
{
	if (message == Win32View::ReflectMessage(WM_HSCROLL))
	{
		handled = true;
		return OnScroll();
	}

	handled = false;
	return 0;
}
