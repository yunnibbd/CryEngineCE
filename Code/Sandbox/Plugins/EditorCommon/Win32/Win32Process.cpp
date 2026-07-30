// Copyright 2016-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "Win32Process.h"

#include <CrySystem/ISystem.h>
#include <qt_windows.h>

#include <vector>

namespace
{
void CloseIfValid(HANDLE handle)
{
	if (handle)
		CloseHandle(handle);
}
}

bool Win32Process::ExecuteConsoleApp(const string& commandLine, string& outputText, bool noTimeout, bool showWindow)
{
	SECURITY_ATTRIBUTES securityAttributes = {};
	securityAttributes.nLength = sizeof(securityAttributes);
	securityAttributes.bInheritHandle = TRUE;

	HANDLE outputRead = nullptr;
	HANDLE outputWrite = nullptr;
	HANDLE inputRead = nullptr;
	HANDLE inputWrite = nullptr;
	if (!CreatePipe(&outputRead, &outputWrite, &securityAttributes, 0)
		|| !CreatePipe(&inputRead, &inputWrite, &securityAttributes, 0))
	{
		CloseIfValid(outputRead);
		CloseIfValid(outputWrite);
		CloseIfValid(inputRead);
		CloseIfValid(inputWrite);
		return false;
	}

	STARTUPINFOA startupInfo = {};
	startupInfo.cb = sizeof(startupInfo);
	startupInfo.dwFlags = STARTF_USESHOWWINDOW;
	startupInfo.wShowWindow = showWindow ? SW_SHOW : SW_HIDE;
	if (!showWindow)
	{
		startupInfo.dwFlags |= STARTF_USESTDHANDLES;
		startupInfo.hStdInput = inputRead;
		startupInfo.hStdOutput = outputWrite;
		startupInfo.hStdError = outputWrite;
	}

	std::vector<char> mutableCommand(commandLine.c_str(), commandLine.c_str() + commandLine.length() + 1);
	PROCESS_INFORMATION processInfo = {};
	CryLog("Executing console application '%s'", commandLine.c_str());
	const BOOL created = CreateProcessA(nullptr, mutableCommand.data(), nullptr, nullptr, TRUE, 0, nullptr, nullptr, &startupInfo, &processInfo);

	CloseIfValid(outputWrite);
	CloseIfValid(inputRead);
	if (!created)
	{
		CloseIfValid(outputRead);
		CloseIfValid(inputWrite);
		return false;
	}

	const DWORD startTime = GetTickCount();
	if (!showWindow)
	{
		char oemBuffer[65] = {};
		char ansiBuffer[65] = {};
		DWORD bytesRead = 0;
		while (ReadFile(outputRead, oemBuffer, 64, &bytesRead, nullptr))
		{
			if (!noTimeout && GetTickCount() - startTime > 5000)
				break;

			oemBuffer[bytesRead] = '\0';
			if (OemToCharA(oemBuffer, ansiBuffer))
				outputText += ansiBuffer;
		}
	}

	WaitForSingleObject(processInfo.hProcess, noTimeout ? INFINITE : 1000);
	CloseIfValid(processInfo.hThread);
	CloseIfValid(processInfo.hProcess);
	CloseIfValid(outputRead);
	CloseIfValid(inputWrite);
	return true;
}
