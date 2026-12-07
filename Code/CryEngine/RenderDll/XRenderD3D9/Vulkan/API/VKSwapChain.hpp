// Copyright 2016-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include "VKBase.hpp"
#include "VKCommandList.hpp"
#include "VKAsyncCommandQueue.hpp"
#include "VKDevice.hpp"
#include "VKImageResource.hpp"

namespace NCryVulkan
{

class CSwapChain : public CRefCounted
{
public:
	static constexpr UINT InvalidBackBufferIndex = ~0u;

	static bool GetSupportedSurfaceFormats(const VkPhysicalDevice& physicalDevice, const VkSurfaceKHR& surface, std::vector<VkSurfaceFormatKHR>& outFormatsSupported);
	static std::vector<VkPresentModeKHR> GetSupportedPresentModes(const VkPhysicalDevice& physicalDevice, const VkSurfaceKHR& surface);

public:
	static _smart_ptr<CSwapChain> Create(CCommandListPool& commandQueue, CSwapChain* previous, uint32_t numberOfBuffers, uint32_t width, uint32_t height, VkSurfaceKHR surface, VkFormat format, VkPresentModeKHR presentMode, VkImageUsageFlags imageUsage);

protected:
	CSwapChain(CCommandListPool& commandQueue, VkSurfaceKHR KHRSurface, VkSwapchainKHR KHRSwapChain, VkSwapchainCreateInfoKHR* pInfo);

	virtual ~CSwapChain();

public:
	ILINE VkSwapchainKHR GetKHRSwapChain() const
	{
		return m_KHRSwapChain;
	}

	ILINE VkSurfaceKHR GetKHRSurface() const
	{
		return m_KHRSurface;
	}

	ILINE const VkSwapchainCreateInfoKHR& GetKHRSwapChainInfo() const
	{
		return m_Info;
	}

	ILINE UINT GetBackBufferCount() const
	{
		return m_NumBackbuffers;
	}

	// Get the index of the back-buffer which is to be used for the next Present().
	// Cache the value for multiple calls between Present()s, as vkAcquireNextImageKHR() will always increment the counter regardless if flips occured.
	ILINE UINT GetCurrentBackbufferIndex() const
	{
		if (!m_KHRSwapChain)
			return InvalidBackBufferIndex;

		if (!m_bChangedBackBufferIndex)
			return m_nCurrentBackBufferIndex;

		m_bChangedBackBufferIndex = false;
		m_asyncQueue.FlushNextPresent();
		VK_ASSERT(!IsPresentScheduled(), "Flush didn't dry out all outstanding Present() calls!");

#if CRY_PLATFORM_ANDROID
		if (NeedsNewSurface())
			return m_nCurrentBackBufferIndex = InvalidBackBufferIndex;
#endif

		auto* const pFence = m_presentFence.GetFence();
		VkSemaphore Semaphore = pFence->second[m_semaphoreIndex++ % pFence->second.size()];
		const VkResult result = vkAcquireNextImageKHR(m_pDevice->GetVkDevice(), m_KHRSwapChain, ~0ULL, Semaphore, VK_NULL_HANDLE, &m_nCurrentBackBufferIndex);
		m_suboptimal = result == VK_SUBOPTIMAL_KHR;
		if (result != VK_SUCCESS && result != VK_SUBOPTIMAL_KHR)
		{
			m_nCurrentBackBufferIndex = InvalidBackBufferIndex;
#if CRY_PLATFORM_ANDROID
			if (result == VK_ERROR_SURFACE_LOST_KHR)
			{
				m_surfaceLost = true;
				return m_nCurrentBackBufferIndex;
			}
#endif
			m_needsResize = result == VK_ERROR_OUT_OF_DATE_KHR;
			VK_ASSERT(m_needsResize, "vkAcquireNextImageKHR failed: %d", result);
			return m_nCurrentBackBufferIndex;
		}
		// Only a successful acquire signals this semaphore.
		m_pDevice->GetScheduler().GetCommandList(CMDQUEUE_GRAPHICS)->WaitForFinishOnGPU(Semaphore);

		return m_nCurrentBackBufferIndex;
	}
	ILINE CImageResource& GetBackBuffer(UINT index)
	{
		return m_BackBuffers[index];
	}
	ILINE CImageResource* GetCurrentBackBuffer()
	{
		const UINT index = GetCurrentBackbufferIndex();
		return index == InvalidBackBufferIndex ? nullptr : &m_BackBuffers[index];
	}
	bool NeedsResize() const;
#if CRY_PLATFORM_ANDROID
	bool NeedsNewSurface() const { return m_surfaceLost || GetLastPresentReturnValue() == VK_ERROR_SURFACE_LOST_KHR; }
#endif

	ILINE bool IsPresentScheduled() const
	{
		return m_asyncQueue.GetQueuedFramesCount() > 0;
	}

	// Run Present() asynchronuously, which means the next back-buffer index is not queryable within this function.
	// Instead defer acquiring the next index to the next call of GetCurrentBackbufferIndex().
	void Present(UINT SyncInterval, UINT Flags, VkSemaphore sem)
	{
		if (sem != VK_NULL_HANDLE)
			m_asyncQueue.Present(m_KHRSwapChain, GetCurrentBackbufferIndex(), 1, &sem, &m_presentResult);
		m_bChangedBackBufferIndex = true;
	}

	VkResult GetLastPresentReturnValue() const { return m_presentResult.load(std::memory_order_relaxed); }

//	VkResult ResizeTarget(const DXGI_MODE_DESC* pNewTargetParameters);
//	VkResult ResizeBuffers(UINT BufferCount, UINT Width, UINT Height, DXGI_FORMAT NewFormat, UINT SwapChainFlags);

	void    AcquireBuffers();
	void    UnblockBuffers(CCommandList* pCommandList);
	void    VerifyBufferCounters();
	void    ForfeitBuffers();
	void    FlushAndWaitForBuffers();
#if CRY_PLATFORM_ANDROID
	void    DiscardSwapChain()
	{
		if (m_KHRSwapChain != VK_NULL_HANDLE)
			DiscardRetiredSwapChain();
	}
#endif

private:
	void DiscardRetiredSwapChain();

	CDevice*                 m_pDevice;
	CAsyncCommandQueue&      m_asyncQueue;
	CCommandListPool&        m_pCommandQueue;
	CCommandListFence        m_presentFence;

	VkSwapchainCreateInfoKHR m_Info;
	uint32_t                 m_NumBackbuffers;
	mutable bool             m_bChangedBackBufferIndex;
	mutable bool             m_needsResize = false;
	mutable bool             m_suboptimal = false;
#if CRY_PLATFORM_ANDROID
	mutable bool             m_surfaceLost = false;
#endif
	mutable uint32_t         m_nCurrentBackBufferIndex;
	mutable uint32_t         m_semaphoreIndex = 0;

	std::atomic<VkResult>    m_presentResult{ VK_SUCCESS };
	VkSurfaceKHR             m_KHRSurface;
	VkSwapchainKHR           m_KHRSwapChain;

	std::vector<CImageResource> m_BackBuffers;
};

}
