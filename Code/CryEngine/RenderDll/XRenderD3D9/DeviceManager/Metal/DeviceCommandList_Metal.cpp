// Copyright 2004-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "DeviceCommandList_Metal.h"
#include "MetalDevice.hpp"
#include <utility>

namespace NCryMetal
{
CCommandList::~CCommandList()
{
	EndRenderPass();
}

bool CCommandList::Begin(const CDevice& device)
{
	auto* pQueue = device.GetCommandQueue();
	if (m_pCommandBuffer || !pQueue)
		return false;

	auto pool = NS::TransferPtr(NS::AutoreleasePool::alloc()->init());
	m_pCommandBuffer = NS::RetainPtr(pQueue->commandBuffer());
	return m_pCommandBuffer.get() != nullptr;
}

MTL::RenderCommandEncoder* CCommandList::BeginRenderPass(const MTL::RenderPassDescriptor* pDesc)
{
	if (!m_pCommandBuffer || m_pRenderEncoder)
		return nullptr;

	m_pRenderEncoder = NS::RetainPtr(m_pCommandBuffer->renderCommandEncoder(pDesc));
	return m_pRenderEncoder.get();
}

void CCommandList::EndRenderPass()
{
	if (m_pRenderEncoder)
	{
		m_pRenderEncoder->endEncoding();
		m_pRenderEncoder.reset();
	}
}

MTL::CommandBuffer* CCommandList::GetMetalCommandBuffer() const
{
	return m_pRenderEncoder ? nullptr : m_pCommandBuffer.get();
}

NS::SharedPtr<MTL::CommandBuffer> CCommandList::Submit(const MTL::Drawable* pDrawable)
{
	if (!m_pCommandBuffer)
		return {};

	EndRenderPass();
	if (pDrawable)
		m_pCommandBuffer->presentDrawable(pDrawable);
	m_pCommandBuffer->commit();
	return std::move(m_pCommandBuffer);
}
}
