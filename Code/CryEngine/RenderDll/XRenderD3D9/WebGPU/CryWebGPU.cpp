// Copyright 2004-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "CryWebGPU.hpp"

namespace WebGPU
{
CGraphicsDevice* CreateDevice(ISystem& system)
{
	if (CDevice::GetInstance().GetState() != CDevice::EState::Ready || !CShaderLibrary::GetInstance().Load(system))
		return nullptr;

	return new CGraphicsDevice();
}

_smart_ptr<CSwapChain> CreateSwapChain(uint32 width, uint32 height)
{
	_smart_ptr<CSwapChain> pSwapChain;
	pSwapChain.Assign_NoAddRef(new CSwapChain());
	if (!pSwapChain->Resize(width, height))
		pSwapChain.reset();
	return pSwapChain;
}
}
