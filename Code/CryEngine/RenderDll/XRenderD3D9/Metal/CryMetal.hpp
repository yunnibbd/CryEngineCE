// Copyright 2004-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include "API/MetalGraphicsTypes.h"

namespace NCryMetal
{
CGraphicsDevice* CreateDevice(ISystem& system);
_smart_ptr<CDisplaySwapChain> CreateSwapChain(SDL_Window* pWindow, uint32 width, uint32 height, bool vsync);
}
