// Copyright 2004-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "MetalDevice.hpp"
#include "MetalSwapChain.hpp"
#include <SDL_metal.h>

namespace NCryMetal
{
CSwapChain::~CSwapChain()
{
	if (m_pView)
		SDL_Metal_DestroyView(m_pView);
}

bool CSwapChain::Init(SDL_Window* pWindow, const CDevice& device, bool bVSync, bool bFramebufferOnly)
{
	if (!pWindow || !device.GetMetalDevice() || m_pView)
		return false;

	SDL_MetalView pView = SDL_Metal_CreateView(pWindow);
	if (!pView)
		return false;

	auto* pLayer = static_cast<CA::MetalLayer*>(SDL_Metal_GetLayer(pView));
	if (!pLayer)
	{
		SDL_Metal_DestroyView(pView);
		return false;
	}

	pLayer->setDevice(device.GetMetalDevice());
	pLayer->setPixelFormat(GetFormat());
	pLayer->setFramebufferOnly(bFramebufferOnly);
	pLayer->setDisplaySyncEnabled(bVSync);
	m_pWindow = pWindow;
	m_pView = pView;
	m_pLayer = pLayer;
	Resize();
	return true;
}

bool CSwapChain::Resize()
{
	if (!m_pLayer)
		return false;

	int width = 0;
	int height = 0;
	SDL_Metal_GetDrawableSize(m_pWindow, &width, &height);
	if (width <= 0 || height <= 0)
		return false;

	SetDrawableSize(width, height);
	return true;
}

void CSwapChain::SetDrawableSize(unsigned width, unsigned height)
{
	if (m_pLayer && width && height)
		m_pLayer->setDrawableSize(CGSizeMake(width, height));
}

NS::SharedPtr<CA::MetalDrawable> CSwapChain::AcquireDrawable() const
{
	return NS::RetainPtr(m_pLayer ? m_pLayer->nextDrawable() : nullptr);
}
}
