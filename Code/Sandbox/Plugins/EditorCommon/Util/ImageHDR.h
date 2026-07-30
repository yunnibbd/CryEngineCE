// Copyright 2014-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

class CImageEx;

class CImageHDR
{
public:
	bool Load(const string& fileName, CImageEx& outImage);
};
