// Copyright 2016-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "CCryVKGIAdapter.hpp"

#include "CCryVKGIFactory.hpp"
#include "CCryVKGIOutput.hpp"

#if CRY_PLATFORM_LINUX
	#include "../../API/VKInstance.hpp"
#endif

CCryVKGIAdapter* CCryVKGIAdapter::Create(CCryVKGIFactory* pFactory, UINT Adapter)
{
	return new CCryVKGIAdapter(pFactory, Adapter);
}

///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

CCryVKGIAdapter::CCryVKGIAdapter(CCryVKGIFactory* pFactory, UINT index)
	: m_pFactory(pFactory),
	m_deviceIndex(index)
{
	VK_FUNC_LOG();
}

CCryVKGIAdapter::~CCryVKGIAdapter()
{
	VK_FUNC_LOG();
}

///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

HRESULT STDMETHODCALLTYPE CCryVKGIAdapter::EnumOutputs(UINT Output, _COM_Outptr_ IDXGIOutput** ppOutput)
{
	VK_FUNC_LOG();
	* ppOutput = CCryVKGIOutput::Create(this, Output);
	return *ppOutput ? S_OK : E_FAIL;
}

#if CRY_PLATFORM_LINUX
HRESULT STDMETHODCALLTYPE CCryVKGIAdapter::GetDesc1(DXGI_ADAPTER_DESC1* pDesc)
{
	if (!pDesc) return E_INVALIDARG;
	const auto* info = m_pFactory->GetVkInstance()->GetPhysicalDeviceInfo(m_deviceIndex);
	if (!info) return E_FAIL;
	ZeroStruct(*pDesc);
	const auto& properties = info->deviceProperties;
	const auto name = CryStringUtils::UTF8ToWStrSafe(properties.deviceName);
	cry_strcpy_wchar(pDesc->Description, name.c_str());
	pDesc->VendorId = properties.vendorID;
	pDesc->DeviceId = properties.deviceID;
	// DXGI compatibility reports the GPU-local heap capacity to the existing
	// texture streaming budget, including unified device-local memory.
	const auto& memory = info->deviceMemoryProperties;
	for (uint32 i = 0; i < memory.memoryHeapCount; ++i)
	{
		const auto& heap = memory.memoryHeaps[i];
		if (heap.flags & VK_MEMORY_HEAP_DEVICE_LOCAL_BIT)
			pDesc->DedicatedVideoMemory += heap.size;
		else
			pDesc->SharedSystemMemory += heap.size;
	}
	return S_OK;
}

HRESULT STDMETHODCALLTYPE CCryVKGIAdapter::GetDesc(DXGI_ADAPTER_DESC* pDesc)
{
	if (!pDesc) return E_INVALIDARG;
	DXGI_ADAPTER_DESC1 desc{};
	const HRESULT result = GetDesc1(&desc);
	if (FAILED(result)) return result;
	cry_strcpy_wchar(pDesc->Description, desc.Description);
	pDesc->VendorId = desc.VendorId;
	pDesc->DeviceId = desc.DeviceId;
	pDesc->SubSysId = desc.SubSysId;
	pDesc->Revision = desc.Revision;
	pDesc->DedicatedVideoMemory = desc.DedicatedVideoMemory;
	pDesc->DedicatedSystemMemory = desc.DedicatedSystemMemory;
	pDesc->SharedSystemMemory = desc.SharedSystemMemory;
	pDesc->AdapterLuid = desc.AdapterLuid;
	return S_OK;
}
#endif
