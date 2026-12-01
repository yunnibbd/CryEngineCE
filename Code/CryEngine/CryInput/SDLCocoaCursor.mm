// Copyright 2013-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "SDLMouse.h"

#include <SDL_keyboard.h>
#include <SDL_syswm.h>

// AppKit includes a legacy Carbon declaration with the same name as the engine helper.
#define IsHeapValid AppleIsHeapValid
#import <AppKit/NSCursor.h>
#import <AppKit/NSWindow.h>
#include <CoreGraphics/CGDirectDisplay.h>
#undef IsHeapValid

namespace
{
NSWindow* GetCocoaWindow(SDL_Window* pWindow)
{
	SDL_SysWMinfo info;
	SDL_VERSION(&info.version);
	return pWindow && SDL_GetWindowWMInfo(pWindow, &info) && info.subsystem == SDL_SYSWM_COCOA
		? info.info.cocoa.window : nil;
}
}

void CSDLMouse::UpdateNativeCursor(bool bHide)
{
	SDL_Window* pFocusWindow = bHide ? SDL_GetKeyboardFocus() : nullptr;
	const uint32 windowId = pFocusWindow && pFocusWindow == GetWindow() ? SDL_GetWindowID(pFocusWindow) : 0;
	if (windowId == m_nativeCursorWindowId)
		return;

	@autoreleasepool
	{
		if (m_nativeCursorWindowId != 0)
		{
			if (m_restoreCursorRects)
			{
				if (NSWindow* pWindow = GetCocoaWindow(SDL_GetWindowFromID(m_nativeCursorWindowId)))
				{
					[pWindow enableCursorRects];
					[pWindow invalidateCursorRectsForView:[pWindow contentView]];
				}
			}
			CGDisplayShowCursor(kCGDirectMainDisplay);
			m_nativeCursorWindowId = 0;
			m_restoreCursorRects = false;
		}

		NSWindow* pWindow = windowId != 0 ? GetCocoaWindow(pFocusWindow) : nil;
		if (pWindow && CGDisplayHideCursor(kCGDirectMainDisplay) == kCGErrorSuccess)
		{
			// SDL's transparent Cocoa cursor can appear as a black square in remote desktop sessions.
			// Hide the native cursor and keep SDL's relative motion handling active.
			m_restoreCursorRects = [pWindow areCursorRectsEnabled];
			if (m_restoreCursorRects)
			{
				[pWindow discardCursorRects];
				[pWindow disableCursorRects];
			}
			[[NSCursor arrowCursor] set];
			m_nativeCursorWindowId = windowId;
		}
	}
}
