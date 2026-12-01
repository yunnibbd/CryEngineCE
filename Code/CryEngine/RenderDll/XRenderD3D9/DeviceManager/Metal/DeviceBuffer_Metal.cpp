// Copyright 2016-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"

D3D11_MAP D3D11_MAP_WRITE_NO_OVERWRITE_OPTIONAL[3] =
{
	D3D11_MAP_WRITE_NO_OVERWRITE, D3D11_MAP_WRITE_NO_OVERWRITE, D3D11_MAP_WRITE_NO_OVERWRITE
};

void NCryMetal::CBuffer::SetLabel(const char* name)
{
	CObject::SetLabel(name);
	if (buffer)
	{
		auto pool = NS::TransferPtr(NS::AutoreleasePool::alloc()->init());
		buffer->setLabel(NS::String::string(name, NS::UTF8StringEncoding));
	}
}

bool NCryMetal::CBuffer::DiscardStorage()
{
	auto replacement = NS::TransferPtr(buffer->device()->newBuffer(buffer->length(), buffer->resourceOptions()));
	if (!replacement)
		return false;
	replacement->setLabel(buffer->label());
	buffer = std::move(replacement);
	return true;
}

HRESULT CDeviceObjectFactory::CreateBuffer(buffer_size_t count, buffer_size_t stride, uint32 flags, uint32 bindings, D3DBuffer** out, const void* pData)
{
	*out = nullptr;
	auto* pDevice = NCryMetal::CDevice::GetInstance().GetMetalDevice();
	const uint64 bytes = uint64(count) * stride;
	const uint64 allocationSize = Align(bytes, uint64(256));
	if (!pDevice || !bytes || bytes > UINT32_MAX || allocationSize > pDevice->maxBufferLength())
		return E_INVALIDARG;

	MTL::ResourceOptions options = MTL::ResourceStorageModeShared;
	if (flags & USAGE_CPU_WRITE)
		options |= MTL::ResourceCPUCacheModeWriteCombined;
	auto native = NS::TransferPtr(pDevice->newBuffer(allocationSize, options));
	if (!native)
		return E_FAIL;
	if (pData)
		memcpy(native->contents(), pData, bytes);

	auto* pBuffer = new D3DBuffer();
	pBuffer->buffer = std::move(native);
	pBuffer->flags = flags | bindings;
	pBuffer->desc.ByteWidth = static_cast<UINT>(bytes);
	pBuffer->desc.StructureByteStride = stride;
	pBuffer->desc.BindFlags = bindings;
	*out = pBuffer;
	return S_OK;
}

uint8* CDeviceObjectFactory::Map(D3DBuffer* pBuffer, uint32 subresource, buffer_size_t offset, buffer_size_t size, D3D11_MAP mode)
{
	if (!pBuffer || subresource || offset > pBuffer->desc.ByteWidth)
		return nullptr;
	// Streaming uploads can include the alignment padding in the native allocation.
	if (size > pBuffer->buffer->length() - offset)
		return nullptr;
	if (mode == D3D11_MAP_WRITE_DISCARD)
	{
		if (!pBuffer->DiscardStorage())
			return nullptr;
	}
	else if (mode != D3D11_MAP_WRITE_NO_OVERWRITE)
		GetDeviceObjectFactory().FlushToGPU(true);
	return static_cast<uint8*>(pBuffer->buffer->contents());
}

void CDeviceObjectFactory::Unmap(D3DBuffer*, uint32, buffer_size_t, buffer_size_t, D3D11_MAP)
{
	// Shared storage is CPU coherent on the Apple GPU.
}

template<const bool direct>
void CDeviceObjectFactory::UploadContents(D3DBuffer* pBuffer, uint32 subresource, buffer_size_t offset, buffer_size_t size, D3D11_MAP mode, const void* pSource, void*, UINT)
{
	if (auto* pBytes = Map(pBuffer, subresource, offset, size, mode))
		memcpy(pBytes + offset, pSource, size);
}

template<const bool direct>
void CDeviceObjectFactory::DownloadContents(D3DBuffer* pBuffer, uint32 subresource, buffer_size_t offset, buffer_size_t size, D3D11_MAP, void* pTarget, const void*, UINT)
{
	if (auto* pBytes = Map(pBuffer, subresource, offset, size, D3D11_MAP_READ))
		memcpy(pTarget, pBytes + offset, size);
}

template void CDeviceObjectFactory::UploadContents<true>(D3DBuffer*, uint32, buffer_size_t, buffer_size_t, D3D11_MAP, const void*, void*, UINT);
template void CDeviceObjectFactory::UploadContents<false>(D3DBuffer*, uint32, buffer_size_t, buffer_size_t, D3D11_MAP, const void*, void*, UINT);
template void CDeviceObjectFactory::DownloadContents<true>(D3DBuffer*, uint32, buffer_size_t, buffer_size_t, D3D11_MAP, void*, const void*, UINT);
template void CDeviceObjectFactory::DownloadContents<false>(D3DBuffer*, uint32, buffer_size_t, buffer_size_t, D3D11_MAP, void*, const void*, UINT);

HRESULT CDeviceObjectFactory::InvalidateCpuCache(void*, size_t, size_t) { return S_OK; }
HRESULT CDeviceObjectFactory::InvalidateGpuCache(D3DBuffer*, void*, buffer_size_t, buffer_size_t) { return S_OK; }
