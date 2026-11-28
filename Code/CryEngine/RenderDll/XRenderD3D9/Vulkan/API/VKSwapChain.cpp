// Copyright 2016-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "VKSwapChain.hpp"

#include "VKInstance.hpp"
#include "VKDevice.hpp"

namespace NCryVulkan
{
	
bool CSwapChain::GetSupportedSurfaceFormats(const VkPhysicalDevice& physicalDevice, const VkSurfaceKHR& surface, std::vector<VkSurfaceFormatKHR>& outFormatsSupported)
{
	uint32_t formatsCount;

	VkResult result = vkGetPhysicalDeviceSurfaceFormatsKHR(physicalDevice, surface, &formatsCount, NULL);
	if (result != VK_SUCCESS)
		return false;

	outFormatsSupported.resize(formatsCount);

	result = vkGetPhysicalDeviceSurfaceFormatsKHR(physicalDevice, surface, &formatsCount, outFormatsSupported.data());
	if (result != VK_SUCCESS)
		return false;

	return true;
}

std::vector<VkPresentModeKHR> CSwapChain::GetSupportedPresentModes(const VkPhysicalDevice& physicalDevice, const VkSurfaceKHR& surface)
{
	std::vector<VkPresentModeKHR> presentModes;

	uint32_t presentModeCount;
	VkResult result = vkGetPhysicalDeviceSurfacePresentModesKHR(physicalDevice, surface, &presentModeCount, nullptr);
	if (result != VK_SUCCESS)
		return presentModes;

	presentModes.resize(presentModeCount);
	result = vkGetPhysicalDeviceSurfacePresentModesKHR(physicalDevice, surface, &presentModeCount, presentModes.data());
	if (result != VK_SUCCESS)
		presentModes.clear();

	return presentModes;
}

_smart_ptr<CSwapChain> CSwapChain::Create(CCommandListPool& commandQueue, CSwapChain* previous, uint32_t numberOfBuffers, uint32_t width, uint32_t height, VkSurfaceKHR surface, VkFormat format, VkPresentModeKHR presentMode, VkImageUsageFlags imageUsage)
{
	std::vector<VkSurfaceFormatKHR> supportedFormats;
	VkSurfaceCapabilitiesKHR surfaceCapabilites;

	VkPhysicalDevice physicalDevice = commandQueue.GetDevice()->GetPhysicalDeviceInfo()->device;
	VkBool32 bSupported = false;

	if (!GetSupportedSurfaceFormats(physicalDevice, surface, supportedFormats) || supportedFormats.empty()
	    || vkGetPhysicalDeviceSurfaceCapabilitiesKHR(physicalDevice, surface, &surfaceCapabilites) != VK_SUCCESS
	    || vkGetPhysicalDeviceSurfaceSupportKHR(physicalDevice, commandQueue.GetVkQueueFamily(), surface, &bSupported) != VK_SUCCESS
	    || !bSupported)
		return nullptr;

	const bool fixedExtent = surfaceCapabilites.currentExtent.width != ~0u;
	const uint32_t w = fixedExtent ? surfaceCapabilites.currentExtent.width
		: min(max(width, surfaceCapabilites.minImageExtent.width), surfaceCapabilites.maxImageExtent.width);
	const uint32_t h = fixedExtent ? surfaceCapabilites.currentExtent.height
		: min(max(height, surfaceCapabilites.minImageExtent.height), surfaceCapabilites.maxImageExtent.height);
	if (w == 0 || h == 0)
		return nullptr;

	if (w != width || h != height)
	{
		VK_WARNING("Requested swapchain dimensions out of bounds, min(%d, %d), max(%d,%d), requested(%d, %d). Clamping to fit the bounds.",
		           surfaceCapabilites.minImageExtent.width, surfaceCapabilites.minImageExtent.height,
		           surfaceCapabilites.maxImageExtent.width, surfaceCapabilites.maxImageExtent.height,
		           width, height);
	}

	uint32_t numberOfImagesToRequest = numberOfBuffers;
	if ((surfaceCapabilites.minImageCount > 0) && (numberOfImagesToRequest < surfaceCapabilites.minImageCount))
	{
		VK_WARNING("Cannot obtain requested amount of swapchain images (%d), taking the supported minimum (%d)", numberOfImagesToRequest, surfaceCapabilites.minImageCount);
		numberOfImagesToRequest = surfaceCapabilites.minImageCount;
	}
	if ((surfaceCapabilites.maxImageCount > 0) && (numberOfImagesToRequest > surfaceCapabilites.maxImageCount))
	{
		VK_WARNING("Cannot obtain requested amount of swapchain images (%d), taking the supported maximum (%d)", numberOfImagesToRequest, surfaceCapabilites.maxImageCount);
		numberOfImagesToRequest = surfaceCapabilites.maxImageCount;
	}

	// validate surface format
	VkFormat formatToRequest = VK_FORMAT_UNDEFINED;
	if (supportedFormats.size() == 1 && supportedFormats[0].format == VK_FORMAT_UNDEFINED)   //if only one format is supported and it's undefined, there is no preferred format
	{
		formatToRequest = format;
	}
	else
	{
		for (const VkSurfaceFormatKHR& supported : supportedFormats)
		{
			if (supported.format == format)
			{
				formatToRequest = format;
				break;
			}
			// Preserve the shader's display encoding when only the channel order differs.
			if ((format == VK_FORMAT_R8G8B8A8_UNORM && supported.format == VK_FORMAT_B8G8R8A8_UNORM)
			    || (format == VK_FORMAT_B8G8R8A8_UNORM && supported.format == VK_FORMAT_R8G8B8A8_UNORM))
				formatToRequest = supported.format;
		}
	}

	// if requested format not supported, fall back to something supported
	if (formatToRequest == VK_FORMAT_UNDEFINED)
	{
		VK_WARNING("Requested image format (%d) not supported, falling back to %d", format, supportedFormats[0].format);
		formatToRequest = supportedFormats[0].format;
	}

	// validate swap-chain transform
	VkSurfaceTransformFlagBitsKHR preTransform;
	if (surfaceCapabilites.supportedTransforms & VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR)
	{
		preTransform = VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR;
	}
	else
	{
		preTransform = surfaceCapabilites.currentTransform;
	}

	const VkCompositeAlphaFlagBitsKHR alphaModes[] = {
#if CRY_PLATFORM_ANDROID
		VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR, VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR,
#else
		VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR, VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR,
#endif
		VK_COMPOSITE_ALPHA_PRE_MULTIPLIED_BIT_KHR, VK_COMPOSITE_ALPHA_POST_MULTIPLIED_BIT_KHR
	};
	VkCompositeAlphaFlagBitsKHR compositeAlpha = {};
	for (VkCompositeAlphaFlagBitsKHR alpha : alphaModes)
	{
		if (surfaceCapabilites.supportedCompositeAlpha & alpha)
		{
			compositeAlpha = alpha;
			break;
		}
	}
	if (!compositeAlpha)
		return nullptr;

	VkSwapchainCreateInfoKHR info = {};
	info.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
	info.surface = surface;
	info.minImageCount = numberOfImagesToRequest;
	info.imageFormat = formatToRequest;
	info.imageExtent = { w, h };
	info.imageArrayLayers = 1;
	info.imageColorSpace = VK_COLORSPACE_SRGB_NONLINEAR_KHR;
	info.imageUsage = imageUsage;
	info.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
	info.preTransform = preTransform;
	info.compositeAlpha = compositeAlpha;
	info.presentMode = presentMode;
	info.oldSwapchain = previous ? previous->GetKHRSwapChain() : VK_NULL_HANDLE;
	info.clipped = VK_TRUE;

	VkSwapchainKHR KHRSwapChain = VK_NULL_HANDLE;
	const VkResult result = vkCreateSwapchainKHR(commandQueue.GetDevice()->GetVkDevice(), &info, nullptr, &KHRSwapChain);

	if (result == VK_SUCCESS && KHRSwapChain)
	{
		CSwapChain* pRaw = new CSwapChain(commandQueue, surface, KHRSwapChain, &info); // Has ref-count 1
		_smart_ptr<CSwapChain> smart;
		smart.Assign_NoAddRef(pRaw);

		if (CRendererCVars::CV_r_MaxFrameLatency > pRaw->GetBackBufferCount())
		{
			CRY_ASSERT(false, "r_MaxFrameLatency is reduced because swap chain can have %i back buffers at maximum.", pRaw->GetBackBufferCount());
			CRendererCVars::CV_r_MaxFrameLatency = pRaw->GetBackBufferCount() - 1;
		}

		return smart;
	}

	// Vulkan retires the old handle even when creating its replacement fails.
	if (info.oldSwapchain != VK_NULL_HANDLE)
		previous->DiscardRetiredSwapChain();

	return nullptr;
}

///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

//---------------------------------------------------------------------------------------------------------------------
CSwapChain::CSwapChain(CCommandListPool& commandQueue, VkSurfaceKHR KHRSurface, VkSwapchainKHR KHRSwapChain, VkSwapchainCreateInfoKHR* pInfo)
	: CRefCounted()
	, m_pDevice(commandQueue.GetDevice())
	, m_asyncQueue(commandQueue.GetAsyncCommandQueue())
	, m_pCommandQueue(commandQueue)
	, m_presentFence(commandQueue.GetDevice())
	, m_NumBackbuffers(0)
	, m_bChangedBackBufferIndex(true)
	, m_nCurrentBackBufferIndex(0)
{
	VK_ASSERT(pInfo != nullptr, "");
	{
		m_Info = *pInfo;
	}

	m_presentFence.Init();
	m_KHRSurface = KHRSurface;
	m_KHRSwapChain = KHRSwapChain;

	AcquireBuffers();
}

//---------------------------------------------------------------------------------------------------------------------
CSwapChain::~CSwapChain()
{
	ForfeitBuffers();

	if (m_KHRSwapChain)
		vkDestroySwapchainKHR(m_pDevice->GetVkDevice(), m_KHRSwapChain, nullptr);
}

void CSwapChain::DiscardRetiredSwapChain()
{
	ForfeitBuffers();
	vkDestroySwapchainKHR(m_pDevice->GetVkDevice(), m_KHRSwapChain, nullptr);
	m_KHRSwapChain = VK_NULL_HANDLE;
	m_NumBackbuffers = 0;
	m_needsResize = true;
}

bool CSwapChain::NeedsResize() const
{
	const VkResult presentResult = GetLastPresentReturnValue();
	if (m_needsResize || presentResult == VK_ERROR_OUT_OF_DATE_KHR)
		return true;
	if (!m_suboptimal && presentResult != VK_SUBOPTIMAL_KHR)
		return false;

	// Some drivers report suboptimal for other reasons. Rebuild only for an actual extent change.
	VkSurfaceCapabilitiesKHR capabilities;
	if (vkGetPhysicalDeviceSurfaceCapabilitiesKHR(m_pDevice->GetPhysicalDeviceInfo()->device, m_KHRSurface, &capabilities) != VK_SUCCESS)
		return false;

	const VkExtent2D extent = capabilities.currentExtent;
	return extent.width != ~0u && extent.width > 0 && extent.height > 0
	    && (extent.width != m_Info.imageExtent.width || extent.height != m_Info.imageExtent.height);
}

//HRESULT CSwapChain::ResizeTarget(const DXGI_MODE_DESC* pNewTargetParameters)
//{
//	return m_KHRSwapChain->ResizeTarget(
//	  pNewTargetParameters);
//}
//
//HRESULT CSwapChain::ResizeBuffers(UINT BufferCount, UINT Width, UINT Height, DXGI_FORMAT NewFormat, UINT SwapChainFlags)
//{
//	m_NumBackbuffers = BufferCount ? BufferCount : m_NumBackbuffers;
//	m_Info.BufferDesc.Width = Width ? Width : m_Info.BufferDesc.Width;
//	m_Info.BufferDesc.Height = Height ? Height : m_Info.BufferDesc.Height;
//	m_Info.BufferDesc.Format = NewFormat != DXGI_FORMAT_UNKNOWN ? NewFormat : m_Info.BufferDesc.Format;
//	m_Info.Flags = SwapChainFlags;
//
//	return m_KHRSwapChain->ResizeBuffers(
//	  m_NumBackbuffers,
//	  m_Info.BufferDesc.Width,
//	  m_Info.BufferDesc.Height,
//	  m_Info.BufferDesc.Format,
//	  m_Info.Flags);
//}

void CSwapChain::AcquireBuffers()
{
	VkDevice DeviceVk = m_pDevice->GetVkDevice();
	VkResult result = vkGetSwapchainImagesKHR(DeviceVk, m_KHRSwapChain, &m_NumBackbuffers, NULL);
	VK_ASSERT(result == VK_SUCCESS, "");

	m_BackBuffers.reserve(m_NumBackbuffers);

	std::vector<VkImage> images(m_NumBackbuffers);
	result = vkGetSwapchainImagesKHR(DeviceVk, m_KHRSwapChain, &m_NumBackbuffers, images.data());
	VK_ASSERT(result == VK_SUCCESS, "");

	for (int i = 0; i < m_NumBackbuffers; ++i)
	{
		m_BackBuffers.emplace_back(m_pDevice);
		m_BackBuffers[i].InitFromSwapchain(images[i], VK_IMAGE_LAYOUT_UNDEFINED, m_Info.imageExtent.width, m_Info.imageExtent.height, m_Info.imageFormat);
	}
}

void CSwapChain::UnblockBuffers(CCommandList* pCommandList)
{
	for (int i = 0; i < m_NumBackbuffers; ++i)
	{
#if 0
		D3D12_RESOURCE_STATES resourceState = m_BackBuffers[i].GetAnnouncedState();
		if (resourceState != (D3D12_RESOURCE_STATES)-1)
		{
			m_BackBuffers[i].EndTransitionBarrier(pCommandList, resourceState);
		}
#endif
	}
}

void CSwapChain::VerifyBufferCounters()
{
}

void CSwapChain::ForfeitBuffers()
{
	VerifyBufferCounters();

	m_BackBuffers.clear();
}

void CSwapChain::FlushAndWaitForBuffers()
{
	m_asyncQueue.FlushNextPresent();
	// Wait that that front has passed before continuing
	// TODO: could be a lot more tight (see NCryDX12.CSwapChain::FlushAndWaitForBuffers)
	if (m_NumBackbuffers)
	{
		auto* pDevice = m_BackBuffers[0].GetDevice();
		pDevice->FlushAndWaitForGPU();
	}
}

}
