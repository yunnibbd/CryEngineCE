// Copyright 2004-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "CryMetal.hpp"

namespace NCryMetal
{
CGraphicsDevice* CreateDevice(ISystem& system)
{
	if (!CDevice::GetInstance().Init() || !CShaderLibrary::GetInstance().Load(system))
		return nullptr;

	return new CGraphicsDevice();
}

_smart_ptr<CDisplaySwapChain> CreateSwapChain(SDL_Window* pWindow, uint32 width, uint32 height, bool vsync)
{
	_smart_ptr<CDisplaySwapChain> pSwapChain;
	pSwapChain.Assign_NoAddRef(new CDisplaySwapChain());
	if (!pSwapChain->Init(pWindow, width, height, vsync))
		pSwapChain.reset();
	return pSwapChain;
}
}
