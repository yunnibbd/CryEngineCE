// Copyright 2013-2021 Crytek GmbH / Crytek Group. All rights reserved.

/*************************************************************************
   -------------------------------------------------------------------------
   $Id$
   $DateTime$
   Description:	Mouse Input implementation for Linux using SDL
   -------------------------------------------------------------------------
   History:
   - Aug 02,2013:	Created by Leander Beernaert

*************************************************************************/

#ifndef __SDLMOUSE_H__
#define __SDLMOUSE_H__

#include "LinuxInput.h"

struct IRenderer;
struct SDL_Window;
class CSDLMouse : public CLinuxInputDevice
{
public:
	CSDLMouse(CLinuxInput& input);

	virtual ~CSDLMouse();

	virtual int  GetDeviceIndex() const { return 0; }   //Assume only one mouse

	virtual bool Init();

	virtual void Update(bool focus);

	void         GrabInput();

	void         UngrabInput();

#if CRY_PLATFORM_MAC
	int          SetCursorVisible(bool bVisible);
	void         OnWindowFocus(bool bFocused);
#endif

protected:

	void CapDeltas(float cap);

	void SmoothDeltas(float accel, float decel = 0.0f);

private:
	SDL_Window* GetWindow() const;

#if CRY_PLATFORM_MAC
	void        UpdateNativeCursor(bool bHide);
	uint32      m_nativeCursorWindowId = 0;
	bool        m_restoreCursorRects = false;
#endif

	IRenderer* m_pRenderer;
	Vec2       m_deltas;
	Vec2       m_oldDeltas;
	Vec2       m_deltasInertia;
	bool       m_bGrabInput;
};

#endif // __SDLMOUSE_H__
