// Copyright 2005-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include <vector>

#include <CryString/CryString.h>

struct SSmartObjectTemplateInfo
{
	int    id;
	string name;
	string description;
};

bool CreateAndOpenSmartObjectAction(string& actionName);
bool OpenSmartObjectAction(const char* actionName);
std::vector<SSmartObjectTemplateInfo> GetSmartObjectTemplates();
