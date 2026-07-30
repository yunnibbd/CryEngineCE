// Copyright 2004-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once
#include "EditorCommonAPI.h"

class CImageEx;

class EDITOR_COMMON_API CImageTIF
{
public:
	bool               Load(const string& fileName, CImageEx& outImage);
	bool               SaveRAW(const string& fileName, const void* pData, int width, int height, int bytesPerChannel, int numChannels, bool bFloat, const char* preset);
	static const char* GetPreset(const string& fileName);
};
