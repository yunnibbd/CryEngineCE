// Copyright 2004-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include <commctrl.h>

namespace Win32View
{
// Parent windows use this private message range to pass control notifications
// back to a subclassed child control.
static const UINT ReflectMessageBase = WM_APP;

inline UINT ReflectMessage(UINT message)
{
	return ReflectMessageBase + message;
}

class CControlSubclass
{
public:
	CControlSubclass()
		: m_hWnd(nullptr)
	{
	}

	virtual ~CControlSubclass()
	{
		Detach();
	}

	CControlSubclass(const CControlSubclass&) = delete;
	CControlSubclass& operator=(const CControlSubclass&) = delete;

protected:
	BOOL Attach(HWND hWnd)
	{
		Detach();
		if (!IsWindow(hWnd))
			return FALSE;

		m_hWnd = hWnd;
		if (!SetWindowSubclass(m_hWnd, SubclassProc, reinterpret_cast<UINT_PTR>(this), reinterpret_cast<DWORD_PTR>(this)))
		{
			m_hWnd = nullptr;
			return FALSE;
		}

		return TRUE;
	}

	void Detach()
	{
		if (m_hWnd != nullptr && IsWindow(m_hWnd))
			RemoveWindowSubclass(m_hWnd, SubclassProc, reinterpret_cast<UINT_PTR>(this));
		m_hWnd = nullptr;
	}

	virtual LRESULT HandleMessage(UINT message, WPARAM wParam, LPARAM lParam, bool& handled) = 0;

	HWND m_hWnd;

private:
	static LRESULT CALLBACK SubclassProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam, UINT_PTR subclassId, DWORD_PTR referenceData)
	{
		CControlSubclass* const pThis = reinterpret_cast<CControlSubclass*>(referenceData);
		bool handled = false;
		const LRESULT result = pThis->HandleMessage(message, wParam, lParam, handled);

		if (message == WM_NCDESTROY)
		{
			const LRESULT finalResult = handled ? result : DefSubclassProc(hWnd, message, wParam, lParam);
			RemoveWindowSubclass(hWnd, SubclassProc, subclassId);
			pThis->m_hWnd = nullptr;
			return finalResult;
		}

		return handled ? result : DefSubclassProc(hWnd, message, wParam, lParam);
	}
};
}
