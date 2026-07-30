// Copyright 2015-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

// platform.h sets _WIN32_WINNT, NTDDI_VERSION and WINVER before ATL is loaded.
#if !defined(CRY_PLATFORM)
	#error Must include platform.h first
#endif
#if !CRY_PLATFORM_WINDOWS
	#error This header can only be used on Windows
#endif

#define CRY_INCLUDE_WINDOWS_VIA_ATL_INCLUDES

#ifndef WIN32_LEAN_AND_MEAN
	#define WIN32_LEAN_AND_MEAN
#endif

// ATL requires the Windows min/max macros while its headers are parsed.
#undef NOMINMAX
#define _ATL_CSTRING_EXPLICIT_CONSTRUCTORS

#pragma warning(push)
#pragma warning(disable: 4103 4263 4264 4266)

#if defined(CRY_USE_ATL)
	#include <atlbase.h>
	#include <atlctl.h>
	#include <atltypes.h>
	#include <atlimage.h>
	#include <atlwin.h>
	#include <atlhost.h>
	#undef CRY_USE_ATL
#endif

// Keep the same Windows API symbol cleanup as CryWindows.h after ATL has had
// the opportunity to include windows.h.
#if !defined(CRY_SUPPRESS_CRYENGINE_WINDOWS_FUNCTION_RENAMING)
	#undef GetCommandLine
	#undef GetObject
	#undef PlaySound
	#undef GetClassName
	#undef DrawText
	#undef GetCharWidth
	#undef GetUserName
	#undef LoadLibrary
#endif

#include <CryCore/Platform/CryWindows.h>

#undef _ATL_CSTRING_EXPLICIT_CONSTRUCTORS
#undef CRY_SUPPRESS_CRYENGINE_WINDOWS_FUNCTION_RENAMING
#undef min
#undef max

#include <CryCore/Assert/CryAssert.h>

#pragma warning(pop)
