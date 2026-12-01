// Copyright 2004-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include <Metal/Metal.hpp>

namespace NCryMetal
{
class CDevice;

class CCommandList
{
public:
	CCommandList() = default;
	~CCommandList();
	CCommandList(const CCommandList&) = delete;
	CCommandList& operator=(const CCommandList&) = delete;

	bool Begin(const CDevice& device);
	MTL::RenderCommandEncoder* BeginRenderPass(const MTL::RenderPassDescriptor* pDesc);
	void EndRenderPass();
	MTL::CommandBuffer* GetMetalCommandBuffer() const;
	NS::SharedPtr<MTL::CommandBuffer> Submit(const MTL::Drawable* pDrawable = nullptr);

private:
	NS::SharedPtr<MTL::CommandBuffer>        m_pCommandBuffer;
	NS::SharedPtr<MTL::RenderCommandEncoder> m_pRenderEncoder;
};
}
