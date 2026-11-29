// Copyright 2016-2021 Crytek GmbH / Crytek Group. All rights reserved.
#include "StdAfx.h"
#include <emscripten/emscripten.h>

namespace
{
struct SFence : WebGPU::CObject
{
	uint64 issued = 0;
	uint64 completed = 0;
	bool failed = false;
};

wgpu::AddressMode AddressMode(int mode)
{
	switch (mode)
	{
	case eSamplerAddressMode_Wrap: return wgpu::AddressMode::Repeat;
	case eSamplerAddressMode_Mirror: return wgpu::AddressMode::MirrorRepeat;
	default: return wgpu::AddressMode::ClampToEdge;
	}
}
}

CDeviceObjectFactory::CDeviceObjectFactory()
{
	memset(m_NullResources, 0, sizeof(m_NullResources));
	m_pCoreCommandList.reset(new CDeviceCommandList());
	m_objectValidator = CDeviceObjectValidator::CreateForMobile();
}

void CDeviceObjectFactory::AssignDevice(D3DDevice* device)
{
	CRY_ASSERT(device && device->GetNative());
}

CDeviceCommandListUPtr CDeviceObjectFactory::AcquireCommandList(EQueueType)
{
	m_pCoreCommandList->Submit();
	return stl::make_unique<CDeviceCommandList>();
}

std::vector<CDeviceCommandListUPtr> CDeviceObjectFactory::AcquireCommandLists(uint32 count, EQueueType queue)
{
	std::vector<CDeviceCommandListUPtr> result;
	result.reserve(count);
	while (result.size() < count)
		result.emplace_back(AcquireCommandList(queue));
	return result;
}

void CDeviceObjectFactory::ForfeitCommandList(CDeviceCommandListUPtr list, EQueueType)
{
	// Render jobs may already have returned individual lists before the batch is retired.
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
	handle = reinterpret_cast<DeviceFenceHandle>(new SFence);
	return S_OK;
}

HRESULT CDeviceObjectFactory::ReleaseFence(DeviceFenceHandle handle)
{
	if (auto* fence = reinterpret_cast<SFence*>(handle))
		fence->Release();
	return S_OK;
}

HRESULT CDeviceObjectFactory::IssueFence(DeviceFenceHandle handle)
{
	_smart_ptr<SFence> fence = reinterpret_cast<SFence*>(handle);
	if (!fence) return E_INVALIDARG;
	const uint64 serial = ++fence->issued;
	m_pCoreCommandList->Submit();
	WebGPU::CDevice::GetInstance().GetQueue().OnSubmittedWorkDone(wgpu::CallbackMode::AllowSpontaneous,
		[fence, serial](wgpu::QueueWorkDoneStatus status, wgpu::StringView)
		{
			fence->failed |= status != wgpu::QueueWorkDoneStatus::Success;
			fence->completed = std::max(fence->completed, serial);
		});
	return S_OK;
}

HRESULT CDeviceObjectFactory::SyncFence(DeviceFenceHandle handle, bool block, bool flush)
{
	auto* fence = reinterpret_cast<SFence*>(handle);
	if (!fence) return E_INVALIDARG;
	if (flush && fence->completed < fence->issued)
		m_pCoreCommandList->Submit();
	while (block && fence->completed < fence->issued)
		emscripten_sleep(0);
	if (fence->failed) return E_FAIL;
	return fence->completed == fence->issued ? S_OK : S_FALSE;
}

CDeviceSamplerState* CDeviceObjectFactory::CreateSamplerState(const SSamplerState& state)
{
	wgpu::SamplerDescriptor desc{};
	desc.addressModeU = AddressMode(state.m_nAddressU);
	desc.addressModeV = AddressMode(state.m_nAddressV);
	desc.addressModeW = AddressMode(state.m_nAddressW);
	desc.minFilter = state.m_nMinFilter >= FILTER_LINEAR ? wgpu::FilterMode::Linear : wgpu::FilterMode::Nearest;
	desc.magFilter = state.m_nMagFilter >= FILTER_LINEAR ? wgpu::FilterMode::Linear : wgpu::FilterMode::Nearest;
	desc.mipmapFilter = state.m_nMipFilter >= FILTER_LINEAR ? wgpu::MipmapFilterMode::Linear : wgpu::MipmapFilterMode::Nearest;
	if (state.m_nMipFilter == FILTER_NONE) desc.lodMaxClamp = 0;
	if (state.m_bComparison) desc.compare = wgpu::CompareFunction::Less;
	if (state.m_nAnisotropy > 1)
	{
		desc.maxAnisotropy = std::min<int>(16, state.m_nAnisotropy);
		desc.minFilter = desc.magFilter = wgpu::FilterMode::Linear;
		desc.mipmapFilter = wgpu::MipmapFilterMode::Linear;
	}
	auto* sampler = new WebGPU::CSampler();
	sampler->sampler = WebGPU::CDevice::GetInstance().GetDevice().CreateSampler(&desc);
	return sampler;
}

void CDeviceObjectFactory::AllocateNullResources()
{
	D3DBuffer* buffer = nullptr;
	if (SUCCEEDED(CreateBuffer(256, 1, 0, BIND_CONSTANT_BUFFER | BIND_SHADER_RESOURCE, &buffer)))
	{
		buffer->isNullBuffer = true;
		m_NullResources[D3D11_RESOURCE_DIMENSION_BUFFER] = buffer;
	}
	for (auto dimension : {wgpu::TextureDimension::e1D, wgpu::TextureDimension::e2D, wgpu::TextureDimension::e3D})
	{
		wgpu::TextureDescriptor desc{};
		desc.dimension = dimension;
		desc.size = {1, 1, 1};
		desc.format = wgpu::TextureFormat::RGBA8Unorm;
		desc.usage = wgpu::TextureUsage::TextureBinding | wgpu::TextureUsage::CopyDst;
		auto* image = new WebGPU::CTexture();
		image->texture = WebGPU::CDevice::GetInstance().GetDevice().CreateTexture(&desc);
		image->format = DXGI_FORMAT_R8G8B8A8_UNORM;
		m_NullResources[image->GetDimension()] = image;
	}
}

void CDeviceObjectFactory::ReleaseNullResources()
{
	for (auto*& resource : m_NullResources)
		SAFE_RELEASE(resource);
}

void CDeviceObjectFactory::ReleaseResource(D3DResource* resource) { SAFE_RELEASE(resource); }
void CDeviceObjectFactory::RecycleResource(D3DResource* resource) { ReleaseResource(resource); }

D3DOcclusionQuery* CDeviceObjectFactory::CreateOcclusionQuery()
{
	wgpu::QuerySetDescriptor desc{};
	desc.type = wgpu::QueryType::Occlusion;
	desc.count = 1;
	auto* query = new D3DOcclusionQuery();
	query->queries = WebGPU::CDevice::GetInstance().GetDevice().CreateQuerySet(&desc);
	return query;
}

bool CDeviceObjectFactory::GetOcclusionQueryResults(D3DOcclusionQuery* query, uint64& samples)
{
	if (!query || !query->ready) return false;
	samples = query->samples;
	return true;
}

bool CDeviceRenderPass::UpdateImpl(const CDeviceRenderPassDesc& desc)
{
	return desc.GetDeviceRendertargetViews(m_RenderTargetViews, m_RenderTargetCount)
		&& desc.GetDeviceDepthstencilView(m_pDepthStencilView);
}
