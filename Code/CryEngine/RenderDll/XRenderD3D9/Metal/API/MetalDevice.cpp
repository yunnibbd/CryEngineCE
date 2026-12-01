// Copyright 2004-2021 Crytek GmbH / Crytek Group. All rights reserved.

#define NS_PRIVATE_IMPLEMENTATION
#define MTL_PRIVATE_IMPLEMENTATION
#define CA_PRIVATE_IMPLEMENTATION
#include "MetalDevice.hpp"
#include <QuartzCore/QuartzCore.hpp>
#include <utility>

namespace NCryMetal
{
CDevice& CDevice::GetInstance()
{
	static CDevice device;
	return device;
}

bool CDevice::Init()
{
	if (m_pDevice)
		return true;

	auto pDevice = NS::TransferPtr(MTL::CreateSystemDefaultDevice());
	if (!pDevice)
		return false;

	auto pCommandQueue = NS::TransferPtr(pDevice->newCommandQueue());
	if (!pCommandQueue)
		return false;

	m_pDevice = std::move(pDevice);
	m_pCommandQueue = std::move(pCommandQueue);
	return true;
}
}
