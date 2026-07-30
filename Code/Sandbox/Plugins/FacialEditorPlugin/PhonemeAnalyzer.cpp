// Copyright 2006-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "PhonemeAnalyzer.h"

#include <CryCore/Platform/CryLibrary.h>

typedef ILipSyncPhonemeRecognizer* (* CreatePhonemeParserFunc)();

//////////////////////////////////////////////////////////////////////////
CPhonemesAnalyzer::CPhonemesAnalyzer()
{
	m_hDLL = 0;
	m_pPhonemeParser = 0;
}

//////////////////////////////////////////////////////////////////////////
CPhonemesAnalyzer::~CPhonemesAnalyzer()
{
	if (m_pPhonemeParser)
		m_pPhonemeParser->Release();
	if (m_hDLL)
		FreeLibrary(m_hDLL);
}

//////////////////////////////////////////////////////////////////////////
bool CPhonemesAnalyzer::Analyze(const char* wavfile, const char* text, ILipSyncPhonemeRecognizer::SSentance** pOutSetence)
{
	if (m_pPhonemeParser)
		m_pPhonemeParser->Release();

	string normalizedText = text ? text : "";
	normalizedText.replace('\r', ' ');
	normalizedText.replace('\n', ' ');
	normalizedText.replace('\t', ' ');

	bool bRes = false;
	WCHAR szCurDir[1024];
	GetCurrentDirectoryW(CRY_ARRAY_COUNT(szCurDir), szCurDir);
	SetCurrentDirectoryW(L"Editor\\Plugins\\LipSync\\Annosoft");

	m_hDLL = CryLoadLibrary("LipSync_Annosoft.dll");
	if (m_hDLL)
	{
		CreatePhonemeParserFunc func = (CreatePhonemeParserFunc)::GetProcAddress(m_hDLL, "CreatePhonemeParser");
		if (func)
		{
			m_pPhonemeParser = func();

			// Find the full path.
			std::wstring currentDirectory = szCurDir;
			if (!currentDirectory.empty() && currentDirectory.back() != L'\\' && currentDirectory.back() != L'/')
				currentDirectory += L'\\';

			const char* const safeWaveFile = wavfile ? wavfile : "";
			const int widePathLength = MultiByteToWideChar(CP_ACP, 0, safeWaveFile, -1, nullptr, 0);
			std::wstring wideWaveFile(widePathLength > 0 ? widePathLength : 0, L'\0');
			if (widePathLength > 0)
			{
				MultiByteToWideChar(CP_ACP, 0, safeWaveFile, -1, &wideWaveFile[0], widePathLength);
				wideWaveFile.resize(widePathLength - 1);
			}
			const std::wstring fullPath = currentDirectory + wideWaveFile;
			char fullPathASCIIBuffer[2048] = "";
			WideCharToMultiByte(CP_ACP, 0, fullPath.c_str(), static_cast<int>(fullPath.length()), fullPathASCIIBuffer, CRY_ARRAY_COUNT(fullPathASCIIBuffer) - 1, nullptr, nullptr);

			bRes = m_pPhonemeParser->RecognizePhonemes(fullPathASCIIBuffer, normalizedText.c_str(), pOutSetence);
			m_LastError = m_pPhonemeParser->GetLastError();
		}
	}
	// Restore current directory.
	SetCurrentDirectoryW(szCurDir);
	return bRes;
}

//////////////////////////////////////////////////////////////////////////
const char* CPhonemesAnalyzer::GetLastError()
{
	return m_LastError;
}
