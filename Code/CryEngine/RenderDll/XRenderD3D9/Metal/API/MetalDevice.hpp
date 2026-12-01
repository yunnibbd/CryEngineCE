// Copyright 2004-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include <Metal/Metal.hpp>

namespace NCryMetal
{
class CDevice
{
public:
	static CDevice& GetInstance();
	bool Init();

	MTL::Device*       GetMetalDevice() const  { return m_pDevice.get(); }
	MTL::CommandQueue* GetCommandQueue() const { return m_pCommandQueue.get(); }

private:
	NS::SharedPtr<MTL::Device>       m_pDevice;
	NS::SharedPtr<MTL::CommandQueue> m_pCommandQueue;
};
}
