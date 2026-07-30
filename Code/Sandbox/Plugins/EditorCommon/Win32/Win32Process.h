// Copyright 2016-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include "EditorCommonAPI.h"

#include <CryString/CryString.h>

namespace Win32Process
{
EDITOR_COMMON_API bool ExecuteConsoleApp(
	const string& commandLine, string& outputText, bool noTimeout = false, bool showWindow = false);
}
