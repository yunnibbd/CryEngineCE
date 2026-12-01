// Copyright 2004-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include "API/WebGPUGraphicsTypes.h"

namespace WebGPU
{
CGraphicsDevice* CreateDevice(ISystem& system);
_smart_ptr<CSwapChain> CreateSwapChain(uint32 width, uint32 height);
}
