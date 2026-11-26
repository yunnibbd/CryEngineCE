// Copyright 2015-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once
#include <CrySystem/IImeManager.h>
#include <CrySystem/IWindowMessageHandler.h>

// IME manager utility
// This class is responsible for handling IME specific window messages
class CImeManager : public IImeManager, public IWindowMessageHandler
{
	// No copy/assign
	CImeManager(const CImeManager&);
	void operator=(const CImeManager&);

public:
	CImeManager();
	virtual ~CImeManager();

	// Check if IME is supported
	virtual bool IsImeSupported() { return m_pMessageHandler != nullptr; }

	virtual bool SetMessageHandler(IWindowMessageHandler* pHandler);

#if CRY_PLATFORM_WINDOWS
	// IWindowMessageHandler
	virtual void PreprocessMessage(CRY_HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
	virtual bool HandleMessage(CRY_HWND hWnd, UINT UMsg, WPARAM wParam, LPARAM lParam, LRESULT* pResult);
	// ~IWindowMessageHandler
#endif

private:
	IWindowMessageHandler* m_pMessageHandler;
};
