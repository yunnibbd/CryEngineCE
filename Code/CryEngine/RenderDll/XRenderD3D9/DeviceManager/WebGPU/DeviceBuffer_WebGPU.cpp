// Copyright 2016-2021 Crytek GmbH / Crytek Group. All rights reserved.
#include "StdAfx.h"

D3D11_MAP D3D11_MAP_WRITE_NO_OVERWRITE_OPTIONAL[3] =
{
	D3D11_MAP_WRITE_NO_OVERWRITE, D3D11_MAP_WRITE_NO_OVERWRITE, D3D11_MAP_WRITE_NO_OVERWRITE
};

HRESULT CDeviceObjectFactory::CreateBuffer(buffer_size_t count, buffer_size_t stride, uint32 flags, uint32 bindings, D3DBuffer** out, const void* data)
{
	*out = nullptr;
	auto& device = WebGPU::CDevice::GetInstance();
	const uint64 bytes = uint64(count) * stride;
	const uint64 allocation = (bytes + 3) & ~uint64(3);
	if (!bytes || allocation > device.GetCapabilities().maxBufferSize || allocation > UINT32_MAX)
		return E_INVALIDARG;
	wgpu::BufferDescriptor desc{};
	desc.size = allocation;
	desc.usage = wgpu::BufferUsage::CopySrc | wgpu::BufferUsage::CopyDst;
	if (bindings & BIND_VERTEX_BUFFER) desc.usage |= wgpu::BufferUsage::Vertex;
	if (bindings & BIND_INDEX_BUFFER) desc.usage |= wgpu::BufferUsage::Index;
	if (bindings & BIND_CONSTANT_BUFFER) desc.usage |= wgpu::BufferUsage::Uniform;
	if (bindings & (BIND_SHADER_RESOURCE | BIND_UNORDERED_ACCESS)) desc.usage |= wgpu::BufferUsage::Storage;
	if (flags & USAGE_INDIRECTARGS) desc.usage |= wgpu::BufferUsage::Indirect;
	desc.mappedAtCreation = data != nullptr;
	auto native = device.GetDevice().CreateBuffer(&desc);
	if (!native)
		return E_FAIL;
	if (data)
	{
		memcpy(native.GetMappedRange(), data, bytes);
		native.Unmap();
	}
	auto* buffer = new D3DBuffer();
	buffer->buffer = std::move(native);
	buffer->flags = flags | bindings;
	buffer->desc.ByteWidth = bytes;
	buffer->desc.StructureByteStride = stride;
	buffer->desc.BindFlags = bindings;
	if (data && (flags & USAGE_CPU_WRITE))
	{
		buffer->hostData.resize(allocation);
		memcpy(buffer->hostData.data(), data, bytes);
	}
	*out = buffer;
	return S_OK;
}

uint8* CDeviceObjectFactory::Map(D3DBuffer* buffer, uint32 subresource, buffer_size_t offset, buffer_size_t size, D3D11_MAP mode)
{
	if (!buffer || subresource || offset > buffer->desc.ByteWidth || size > buffer->desc.ByteWidth - offset)
		return nullptr;
	buffer->hostData.resize(buffer->buffer.GetSize());
	if ((mode == D3D11_MAP_READ || mode == D3D11_MAP_READ_WRITE) && size)
	{
		GetDeviceObjectFactory().GetCoreCommandList().Submit();
		if (!WebGPU::CDevice::GetInstance().ReadBuffer(buffer->buffer, offset, size, buffer->hostData.data() + offset))
			return nullptr;
	}
	return buffer->hostData.data();
}

void CDeviceObjectFactory::Unmap(D3DBuffer* buffer, uint32, buffer_size_t offset, buffer_size_t size, D3D11_MAP mode)
{
	if (mode != D3D11_MAP_READ && size && buffer && offset <= buffer->desc.ByteWidth && size <= buffer->desc.ByteWidth - offset)
	{
		const uint64 begin = offset & ~uint64(3);
		const uint64 end = (uint64(offset) + size + 3) & ~uint64(3);
		GetDeviceObjectFactory().GetCoreCommandList().Upload(buffer->buffer, begin, buffer->hostData.data() + begin, end - begin);
	}
}

template<const bool direct>
void CDeviceObjectFactory::UploadContents(D3DBuffer* buffer, uint32 subresource, buffer_size_t offset, buffer_size_t size, D3D11_MAP mode, const void* src, void*, UINT)
{
	if (auto* address = Map(buffer, subresource, offset, size, mode))
	{
		memcpy(address + offset, src, size);
		Unmap(buffer, subresource, offset, size, mode);
	}
}

template<const bool direct>
void CDeviceObjectFactory::DownloadContents(D3DBuffer* buffer, uint32 subresource, buffer_size_t offset, buffer_size_t size, D3D11_MAP, void* dst, const void*, UINT)
{
	if (auto* address = Map(buffer, subresource, offset, size, D3D11_MAP_READ))
		memcpy(dst, address + offset, size);
}

template void CDeviceObjectFactory::UploadContents<true>(D3DBuffer*, uint32, buffer_size_t, buffer_size_t, D3D11_MAP, const void*, void*, UINT);
template void CDeviceObjectFactory::UploadContents<false>(D3DBuffer*, uint32, buffer_size_t, buffer_size_t, D3D11_MAP, const void*, void*, UINT);
template void CDeviceObjectFactory::DownloadContents<true>(D3DBuffer*, uint32, buffer_size_t, buffer_size_t, D3D11_MAP, void*, const void*, UINT);
template void CDeviceObjectFactory::DownloadContents<false>(D3DBuffer*, uint32, buffer_size_t, buffer_size_t, D3D11_MAP, void*, const void*, UINT);

HRESULT CDeviceObjectFactory::InvalidateCpuCache(void*, size_t, size_t) { return S_OK; }
HRESULT CDeviceObjectFactory::InvalidateGpuCache(D3DBuffer*, void*, buffer_size_t, buffer_size_t) { return S_OK; }
