// Copyright 2013-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"

#include <CryCore/Platform/platform_impl.inl>
#include <CrySystem/SystemInitParams.h>

namespace
{
bool AppendArgument(char* commandLine, size_t capacity, const char* argument, bool first)
{
	const char* opening = "";
	const char* closing = "";
	if (*argument == '\0' || strpbrk(argument, " \t'\"[]"))
	{
		// Use a delimiter understood by CCmdLine::Next.
		if (!strchr(argument, '"'))
			opening = closing = "\"";
		else if (!strchr(argument, '\''))
			opening = closing = "'";
		else if (!strchr(argument, ']'))
		{
			opening = "[";
			closing = "]";
		}
		else
			return false;
	}

	return (first || cry_strcat(commandLine, capacity, " "))
		&& cry_strcat(commandLine, capacity, opening)
		&& cry_strcat(commandLine, capacity, argument)
		&& cry_strcat(commandLine, capacity, closing);
}
}

int main(int argc, char* argv[])
{
	SSystemInitParams startupParams;
	startupParams.sLogFileName = "Game.log";
	for (int i = 0; i < argc; ++i)
	{
		if (!AppendArgument(startupParams.szSystemCmdLine, sizeof(startupParams.szSystemCmdLine), argv[i], i == 0))
		{
			fprintf(stderr, "MacLauncher: Could not encode the command line.\n");
			return EXIT_FAILURE;
		}
		if (i > 0 && stricmp(argv[i], "-noprompt") == 0)
			startupParams.bUnattendedMode = true;
	}

	char modulePath[PATH_MAX] = {};
	CryGetExecutableFolder(sizeof(modulePath), modulePath);
	if (!*modulePath)
	{
		fprintf(stderr, "MacLauncher: Could not resolve the executable directory.\n");
		return EXIT_FAILURE;
	}

	SetModulePath(modulePath);
	return CryInitializeEngine(startupParams) ? EXIT_SUCCESS : EXIT_FAILURE;
}
