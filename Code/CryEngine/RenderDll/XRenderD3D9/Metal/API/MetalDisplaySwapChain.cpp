// Copyright 2004-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"

namespace NCryMetal
{
bool CDisplaySwapChain::Init(SDL_Window* pWindow, uint32 width, uint32 height, bool vsync)
{
	return m_swapChain.Init(pWindow, CDevice::GetInstance(), vsync, false) && Resize(width, height);
}

bool CDisplaySwapChain::Resize(uint32 width, uint32 height)
{
	if (!width || !height)
		return false;
	if (m_pBuffer && m_pBuffer->texture->width() == width && m_pBuffer->texture->height() == height)
		return true;

	auto pool = NS::TransferPtr(NS::AutoreleasePool::alloc()->init());
	auto* pDesc = MTL::TextureDescriptor::texture2DDescriptor(m_swapChain.GetFormat(), width, height, false);
	pDesc->setUsage(MTL::TextureUsageRenderTarget | MTL::TextureUsageShaderRead | MTL::TextureUsagePixelFormatView);
	pDesc->setStorageMode(MTL::StorageModePrivate);
	auto texture = NS::TransferPtr(CDevice::GetInstance().GetMetalDevice()->newTexture(pDesc));
	if (!texture)
		return false;
	auto* pTexture = new CTexture();
	pTexture->texture = std::move(texture);
	pTexture->format = DXGI_FORMAT_B8G8R8A8_UNORM;
	pTexture->flags = CDeviceObjectFactory::BIND_RENDER_TARGET | CDeviceObjectFactory::BIND_SHADER_RESOURCE;
	m_pBuffer.reset();
	m_pBuffer.Assign_NoAddRef(pTexture);
	m_swapChain.SetDrawableSize(width, height);
	return true;
}

void CDisplaySwapChain::GetDesc(DXGI_SWAP_CHAIN_DESC* pDesc) const
{
	*pDesc = {};
	if (m_pBuffer)
	{
		pDesc->BufferDesc.Width = m_pBuffer->texture->width();
		pDesc->BufferDesc.Height = m_pBuffer->texture->height();
		pDesc->BufferDesc.Format = m_pBuffer->format;
	}
	pDesc->SampleDesc.Count = 1;
	pDesc->BufferCount = 1;
	pDesc->Windowed = true;
}

HRESULT CDisplaySwapChain::Present(unsigned int, unsigned int)
{
	auto pool = NS::TransferPtr(NS::AutoreleasePool::alloc()->init());
	auto& command = GetDeviceObjectFactory().GetCoreCommandList();
	auto drawable = m_swapChain.AcquireDrawable();
	if (!m_pBuffer || !drawable)
	{
		command.Submit();
		return S_FALSE;
	}
	auto* pTarget = drawable->texture();
	auto* pSource = m_pBuffer->texture.get();
	if (pSource->width() != pTarget->width() || pSource->height() != pTarget->height())
	{
		command.Submit();
		return S_FALSE;
	}
	if (auto* pBlit = command.BeginBlit())
	{
		pBlit->copyFromTexture(pSource, 0, 0, MTL::Origin(), MTL::Size(pSource->width(), pSource->height(), 1),
			pTarget, 0, 0, MTL::Origin());
		return command.Submit(drawable.get()) ? S_OK : E_FAIL;
	}
	return E_FAIL;
}
}
