// Copyright 2016-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "DevicePipeline_Metal.h"
#include "DeviceTexture_Metal.h"

namespace
{
struct SFence : NCryMetal::CObject
{
	NS::SharedPtr<MTL::CommandBuffer> command;
};

MTL::SamplerAddressMode AddressMode(int mode)
{
	switch (mode)
	{
	case eSamplerAddressMode_Wrap: return MTL::SamplerAddressModeRepeat;
	case eSamplerAddressMode_Mirror: return MTL::SamplerAddressModeMirrorRepeat;
	default: return MTL::SamplerAddressModeClampToEdge;
	}
}
}

CDeviceObjectFactory::CDeviceObjectFactory()
{
	memset(m_NullResources, 0, sizeof(m_NullResources));
	m_pCoreCommandList.reset(new CDeviceCommandList());
	m_objectValidator = CDeviceObjectValidator::CreateForMobile();
}

void CDeviceObjectFactory::AssignDevice(D3DDevice* pDevice)
{
	CRY_ASSERT(pDevice && pDevice->GetNative());
}

void CDeviceObjectFactory::ReleaseResourcesImpl()
{
	if (m_pCoreCommandList)
	{
		FlushToGPU(true);
		m_pCoreCommandList->Reset();
	}
	NCryMetal::ReleaseGraphicsPipelines();
}

CDeviceCommandListUPtr CDeviceObjectFactory::AcquireCommandList(EQueueType)
{
	m_pCoreCommandList->Submit();
	return stl::make_unique<CDeviceCommandList>();
}

std::vector<CDeviceCommandListUPtr> CDeviceObjectFactory::AcquireCommandLists(uint32 count, EQueueType)
{
	m_pCoreCommandList->Submit();
	std::vector<CDeviceCommandListUPtr> result;
	result.reserve(count);
	while (result.size() < count)
		result.emplace_back(stl::make_unique<CDeviceCommandList>());
	return result;
}

void CDeviceObjectFactory::ForfeitCommandList(CDeviceCommandListUPtr list, EQueueType)
{
	if (list)
		list->Submit();
}

void CDeviceObjectFactory::ForfeitCommandLists(std::vector<CDeviceCommandListUPtr> lists, EQueueType queue)
{
	for (auto& list : lists)
		ForfeitCommandList(std::move(list), queue);
}

HRESULT CDeviceObjectFactory::CreateFence(DeviceFenceHandle& handle)
{
	handle = reinterpret_cast<DeviceFenceHandle>(new SFence());
	return S_OK;
}

HRESULT CDeviceObjectFactory::ReleaseFence(DeviceFenceHandle handle)
{
	auto* pFence = reinterpret_cast<SFence*>(handle);
	SAFE_RELEASE(pFence);
	return S_OK;
}

HRESULT CDeviceObjectFactory::IssueFence(DeviceFenceHandle handle)
{
	auto* pFence = reinterpret_cast<SFence*>(handle);
	if (!pFence)
		return E_INVALIDARG;
	pFence->command = m_pCoreCommandList->Submit();
	if (!pFence->command)
	{
		auto pool = NS::TransferPtr(NS::AutoreleasePool::alloc()->init());
		auto* pQueue = NCryMetal::CDevice::GetInstance().GetCommandQueue();
		pFence->command = NS::RetainPtr(pQueue->commandBuffer());
		if (!pFence->command)
			return E_FAIL;
		pFence->command->commit();
	}
	return S_OK;
}

HRESULT CDeviceObjectFactory::SyncFence(DeviceFenceHandle handle, bool block, bool)
{
	auto* pFence = reinterpret_cast<SFence*>(handle);
	if (!pFence)
		return E_INVALIDARG;
	if (!pFence->command)
		return S_OK;
	if (block)
		pFence->command->waitUntilCompleted();
	const auto status = pFence->command->status();
	if (status == MTL::CommandBufferStatusError)
		return E_FAIL;
	return status == MTL::CommandBufferStatusCompleted ? S_OK : S_FALSE;
}

CDeviceSamplerState* CDeviceObjectFactory::CreateSamplerState(const SSamplerState& state)
{
	auto desc = NS::TransferPtr(MTL::SamplerDescriptor::alloc()->init());
	desc->setSAddressMode(AddressMode(state.m_nAddressU));
	desc->setTAddressMode(AddressMode(state.m_nAddressV));
	desc->setRAddressMode(AddressMode(state.m_nAddressW));
	desc->setMinFilter(state.m_nMinFilter >= FILTER_LINEAR ? MTL::SamplerMinMagFilterLinear : MTL::SamplerMinMagFilterNearest);
	desc->setMagFilter(state.m_nMagFilter >= FILTER_LINEAR ? MTL::SamplerMinMagFilterLinear : MTL::SamplerMinMagFilterNearest);
	desc->setMipFilter(state.m_nMipFilter == FILTER_NONE ? MTL::SamplerMipFilterNotMipmapped :
		(state.m_nMipFilter >= FILTER_LINEAR ? MTL::SamplerMipFilterLinear : MTL::SamplerMipFilterNearest));
	if (state.m_bComparison)
		desc->setCompareFunction(MTL::CompareFunctionLess);
	desc->setMaxAnisotropy(std::clamp<int>(state.m_nAnisotropy, 1, 16));
	auto sampler = NS::TransferPtr(NCryMetal::CDevice::GetInstance().GetMetalDevice()->newSamplerState(desc.get()));
	if (!sampler)
		return nullptr;
	auto* pResult = new CDeviceSamplerState();
	pResult->sampler = std::move(sampler);
	return pResult;
}

void CDeviceObjectFactory::AllocateNullResources()
{
	D3DBuffer* pBuffer = nullptr;
	const uint8 zero[256] = {};
	if (SUCCEEDED(CreateBuffer(sizeof(zero), 1, 0, BIND_CONSTANT_BUFFER | BIND_SHADER_RESOURCE, &pBuffer, zero)))
	{
		pBuffer->isNullBuffer = true;
		m_NullResources[D3D11_RESOURCE_DIMENSION_BUFFER] = pBuffer;
	}
	auto* pDevice = NCryMetal::CDevice::GetInstance().GetMetalDevice();
	for (const auto type : { MTL::TextureType1D, MTL::TextureType2D, MTL::TextureType3D })
	{
		auto desc = NS::TransferPtr(MTL::TextureDescriptor::alloc()->init());
		desc->setTextureType(type);
		desc->setWidth(1);
		desc->setHeight(1);
		desc->setDepth(1);
		desc->setPixelFormat(MTL::PixelFormatRGBA8Unorm);
		desc->setStorageMode(MTL::StorageModeShared);
		desc->setUsage(MTL::TextureUsageShaderRead);
		auto texture = NS::TransferPtr(pDevice->newTexture(desc.get()));
		if (!texture)
			continue;
		texture->replaceRegion(MTL::Region(0, 0, 0, 1, 1, 1), 0, 0, zero, 4, 4);
		auto* pImage = new NCryMetal::CTexture();
		pImage->texture = std::move(texture);
		pImage->format = DXGI_FORMAT_R8G8B8A8_UNORM;
		m_NullResources[pImage->GetDimension()] = pImage;
	}
}

void CDeviceObjectFactory::ReleaseNullResources()
{
	for (auto*& pResource : m_NullResources)
		SAFE_RELEASE(pResource);
}

void CDeviceObjectFactory::ReleaseResource(D3DResource* pResource) { SAFE_RELEASE(pResource); }
void CDeviceObjectFactory::RecycleResource(D3DResource* pResource) { ReleaseResource(pResource); }

D3DOcclusionQuery* CDeviceObjectFactory::CreateOcclusionQuery()
{
	auto* pDevice = NCryMetal::CDevice::GetInstance().GetMetalDevice();
	const uint64 zero = 0;
	auto buffer = NS::TransferPtr(pDevice->newBuffer(&zero, sizeof(zero), MTL::ResourceStorageModeShared));
	if (!buffer)
		return nullptr;
	auto* pQuery = new D3DOcclusionQuery();
	pQuery->visibility = std::move(buffer);
	return pQuery;
}

bool CDeviceObjectFactory::GetOcclusionQueryResults(D3DOcclusionQuery* pQuery, uint64& samples)
{
	if (!pQuery || !pQuery->available.load(std::memory_order_acquire))
		return false;
	samples = *static_cast<const uint64*>(pQuery->visibility->contents());
	return true;
}

bool CDeviceRenderPass::UpdateImpl(const CDeviceRenderPassDesc& desc)
{
	m_RenderTargetViews.fill(nullptr);
	m_RenderTargetFormats.fill(MTL::PixelFormatInvalid);
	m_pDepthStencilView = nullptr;
	m_DepthStencilFormat = MTL::PixelFormatInvalid;
	m_SampleCount = 1;
	const bool colorsReady = desc.GetDeviceRendertargetViews(m_RenderTargetViews, m_RenderTargetCount);
	const bool depthReady = desc.GetDeviceDepthstencilView(m_pDepthStencilView);

	// Shadow passes compile their PSOs against format-only targets before allocating the shadow maps.
	const auto& targets = desc.GetRenderTargets();
	for (size_t i = 0; i < targets.size() && targets[i].pTexture; ++i)
	{
		if (auto* pView = m_RenderTargetViews[i])
		{
			m_RenderTargetFormats[i] = pView->texture->pixelFormat();
			m_SampleCount = pView->texture->sampleCount();
		}
		else
			m_RenderTargetFormats[i] = NCryMetal::GetTextureFormat(targets[i].GetResourceFormat()).format;
	}
	if (m_pDepthStencilView)
	{
		m_DepthStencilFormat = m_pDepthStencilView->texture->pixelFormat();
		m_SampleCount = m_pDepthStencilView->texture->sampleCount();
	}
	else if (desc.GetDepthTarget().pTexture)
		m_DepthStencilFormat = NCryMetal::GetTextureFormat(desc.GetDepthTarget().GetResourceFormat()).format;

	return colorsReady && depthReady;
}
