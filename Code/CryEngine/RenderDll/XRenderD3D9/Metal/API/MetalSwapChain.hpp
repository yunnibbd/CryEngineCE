// Copyright 2004-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include <QuartzCore/QuartzCore.hpp>

struct SDL_Window;

namespace NCryMetal
{
class CDevice;

// Destroy the swap chain on the window thread before destroying the SDL window.
class CSwapChain
{
public:
	CSwapChain() = default;
	~CSwapChain();
	CSwapChain(const CSwapChain&) = delete;
	CSwapChain& operator=(const CSwapChain&) = delete;

	bool Init(SDL_Window* pWindow, const CDevice& device, bool bVSync, bool bFramebufferOnly = true);
	bool Resize();
	void SetDrawableSize(unsigned width, unsigned height);

	MTL::PixelFormat GetFormat() const { return MTL::PixelFormatBGRA8Unorm; }
	NS::SharedPtr<CA::MetalDrawable> AcquireDrawable() const;

private:
	SDL_Window*    m_pWindow = nullptr;
	void*          m_pView = nullptr;
	CA::MetalLayer* m_pLayer = nullptr;
};
}
