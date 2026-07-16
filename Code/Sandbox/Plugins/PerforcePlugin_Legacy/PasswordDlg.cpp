// Copyright 2008-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "stdafx.h"
#include "PerforcePlugin.h"
#include "PasswordDlg.h"

namespace PerforceConnection
{
constexpr int MaxConnectionStringLength = 1024;
string strPassword;
string strClient;
string strUser;
string strPort;
bool isOnline;

void ReadWindowText(HWND hWnd, string& value)
{
	char buffer[MaxConnectionStringLength] = {};
	GetWindowTextA(hWnd, buffer, MaxConnectionStringLength);
	value = buffer;
}

// PasswordDlg message handlers

INT_PTR CALLBACK PasswordDlgProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
	HWND pwwnd = GetDlgItem(hWnd, IDC_PASSWORD);
	HWND clientwnd = GetDlgItem(hWnd, IDC_WORKSPACE);
	HWND userwnd = GetDlgItem(hWnd, IDC_USERNAME);
	HWND portwnd = GetDlgItem(hWnd, IDC_PORT);
	switch (message)
	{
	case WM_INITDIALOG:
		if (pwwnd)
		{
			SetWindowTextA(pwwnd, strPassword.c_str());
		}
		if (clientwnd)
		{
			SetWindowTextA(clientwnd, strClient.c_str());
		}
		if (userwnd)
		{
			SetWindowTextA(userwnd, strUser.c_str());
		}
		if (portwnd)
		{
			SetWindowTextA(portwnd, strPort.c_str());
		}

		if (isOnline)
			CheckDlgButton(hWnd, IDC_WORKONLINE, BST_CHECKED);

		ShowWindow(hWnd, SW_SHOW);
		return TRUE;

	case WM_COMMAND:
		switch (LOWORD(wParam))
		{
		case IDOK:
			{
				if (pwwnd)
					ReadWindowText(pwwnd, strPassword);
				if (clientwnd)
					ReadWindowText(clientwnd, strClient);
				if (userwnd)
					ReadWindowText(userwnd, strUser);
				if (portwnd)
					ReadWindowText(portwnd, strPort);
				isOnline = IsDlgButtonChecked(hWnd, IDC_WORKONLINE) != 0;
				EndDialog(hWnd, IDOK);
			}
			break;

		case IDCANCEL:
			{
				EndDialog(hWnd, IDCANCEL);
			}
			break;
		}
		break;
	}
	return FALSE;
}

bool OpenPasswordDlg(string& port, string& user, string& client, string& passwd, bool& bIsWorkOffline)
{
	strPort = port;
	strUser = user;
	strClient = client;
	strPassword = passwd;
	isOnline = !bIsWorkOffline;

	INT_PTR res = DialogBoxParam(nullptr, MAKEINTRESOURCE(IDD_PASSWD), GetActiveWindow(), PasswordDlgProc, 0);
	if (res == IDOK)
	{
		bIsWorkOffline = !isOnline;
		if (isOnline)
		{
			port = strPort;
			user = strUser;
			client = strClient;
			passwd = strPassword;
		}
		return true;
	}
	return false;
}
}
