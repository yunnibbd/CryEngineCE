// Copyright 2006-2021 Crytek GmbH / Crytek Group. All rights reserved.

#ifndef __SCROLLABLEDIALOG_H__
#define __SCROLLABLEDIALOG_H__

#include "Util.h"
#include "Win32View.h"

template <class T> class CScrollableDialog
{
public:
	CScrollableDialog()
		: m_hWnd(nullptr)
		, m_nCurHeight(-1)
		, m_nScrollPos(-1)
	{
		SetRectEmpty(&m_rect);
	}

	HWND Create(HWND hWndParent)
	{
		return CreateDialogParam(g_hInst, MAKEINTRESOURCE(T::IDD), hWndParent, DialogProc, reinterpret_cast<LPARAM>(static_cast<T*>(this)));
	}

	HWND GetDlgItem(int controlId) const
	{
		return ::GetDlgItem(m_hWnd, controlId);
	}

	BOOL MoveWindow(const RECT* pRect, BOOL repaint = TRUE)
	{
		return ::MoveWindow(m_hWnd, pRect->left, pRect->top, pRect->right - pRect->left, pRect->bottom - pRect->top, repaint);
	}

private:
	static INT_PTR CALLBACK DialogProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam);
	INT_PTR HandleDialogMessage(UINT message, WPARAM wParam, LPARAM lParam);
	void OnInitDialog();
	void OnVScroll(WPARAM wParam);
	void OnSize(LPARAM lParam);
	void ReflectNotification(UINT message, WPARAM wParam, LPARAM lParam);

	HWND m_hWnd;
	int m_nCurHeight;
	int m_nScrollPos;
	RECT m_rect;
};

template <class T> INT_PTR CALLBACK CScrollableDialog<T>::DialogProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
	T* pThis = nullptr;
	if (message == WM_INITDIALOG)
	{
		pThis = reinterpret_cast<T*>(lParam);
		pThis->m_hWnd = hWnd;
		SetWindowLongPtr(hWnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(pThis));
	}
	else
	{
		pThis = reinterpret_cast<T*>(GetWindowLongPtr(hWnd, GWLP_USERDATA));
	}

	if (pThis == nullptr)
		return FALSE;

	const INT_PTR result = pThis->HandleDialogMessage(message, wParam, lParam);
	if (message == WM_NCDESTROY)
	{
		SetWindowLongPtr(hWnd, GWLP_USERDATA, 0);
		pThis->m_hWnd = nullptr;
	}
	return result;
}

template <class T> INT_PTR CScrollableDialog<T>::HandleDialogMessage(UINT message, WPARAM wParam, LPARAM lParam)
{
	switch (message)
	{
	case WM_INITDIALOG:
		OnInitDialog();
		return FALSE;
	case WM_HSCROLL:
	case WM_COMMAND:
	case WM_NOTIFY:
		ReflectNotification(message, wParam, lParam);
		return TRUE;
	case WM_VSCROLL:
		if (lParam != 0)
			ReflectNotification(message, wParam, lParam);
		else
			OnVScroll(wParam);
		return TRUE;
	case WM_SIZE:
		OnSize(lParam);
		return TRUE;
	default:
		return FALSE;
	}
}

template <class T> void CScrollableDialog<T>::ReflectNotification(UINT message, WPARAM wParam, LPARAM lParam)
{
	HWND hWndChild = nullptr;
	switch (message)
	{
	case WM_COMMAND:
	case WM_HSCROLL:
	case WM_VSCROLL:
		hWndChild = reinterpret_cast<HWND>(lParam);
		break;
	case WM_NOTIFY:
		if (lParam != 0)
			hWndChild = reinterpret_cast<LPNMHDR>(lParam)->hwndFrom;
		break;
	default:
		break;
	}

	if (hWndChild != nullptr && IsWindow(hWndChild))
		SendMessage(hWndChild, Win32View::ReflectMessage(message), wParam, lParam);
}

template <class T> void CScrollableDialog<T>::OnInitDialog()
{
	::GetWindowRect(m_hWnd, &m_rect);
	m_nScrollPos = 0;
}

template <class T> void CScrollableDialog<T>::OnVScroll(WPARAM wParam)
{
	const UINT nSBCode = LOWORD(wParam);
	const UINT nPos = HIWORD(wParam); // Only valid for SB_THUMBPOSITION or SB_THUMBTRACK.

	int nDelta;
	const int nMaxPos = m_rect.bottom - m_rect.top - m_nCurHeight;

	switch (nSBCode)
	{
	case SB_LINEDOWN:
		if (m_nScrollPos >= nMaxPos)
			return;
		nDelta = Util::getMin(nMaxPos / 10, nMaxPos - m_nScrollPos);
		break;

	case SB_LINEUP:
		if (m_nScrollPos <= 0)
			return;
		nDelta = -Util::getMin(nMaxPos / 10, m_nScrollPos);
		break;

	case SB_PAGEDOWN:
		if (m_nScrollPos >= nMaxPos)
			return;
		nDelta = Util::getMin(nMaxPos / 4, nMaxPos - m_nScrollPos);
		break;

	case SB_THUMBPOSITION:
	case SB_THUMBTRACK:
		nDelta = static_cast<int>(nPos) - m_nScrollPos;
		break;

	case SB_PAGEUP:
		if (m_nScrollPos <= 0)
			return;
		nDelta = -Util::getMin(nMaxPos / 4, m_nScrollPos);
		break;

	default:
		return;
	}

	m_nScrollPos += nDelta;
	::SetScrollPos(m_hWnd, SB_VERT, m_nScrollPos, TRUE);
	::ScrollWindow(m_hWnd, 0, -nDelta, nullptr, nullptr);
}

template <class T> void CScrollableDialog<T>::OnSize(LPARAM lParam)
{
	const int cy = HIWORD(lParam);
	m_nCurHeight = cy;

	const int contentHeight = m_rect.bottom - m_rect.top;
	const int nScrollMax = cy < contentHeight ? contentHeight - cy : 0;

	SCROLLINFO si = {};
	si.cbSize = sizeof(SCROLLINFO);
	si.fMask = SIF_ALL;
	si.nMin = 0;
	si.nMax = nScrollMax;
	si.nPage = si.nMax / 4;
	si.nPos = 0;
	::SetScrollInfo(m_hWnd, SB_VERT, &si, TRUE);
}

#endif //__SCROLLABLEDIALOG_H__
