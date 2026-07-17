// Copyright 2011-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include <string>
#include <vector>

namespace CustomActionDialogBridge
{
bool CreateAction(std::string& actionName);
bool OpenAction(const std::string& actionName);
void GetActions(std::vector<std::string>& actionNames);
}
