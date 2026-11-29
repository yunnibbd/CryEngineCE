// Copyright 2016-2021 Crytek GmbH / Crytek Group. All rights reserved.
#include "StdAfx.h"
#include "DeviceResources_WebGPU.h"
#include <emscripten/emscripten.h>

namespace
{
using WebGPU::CDevice;

wgpu::TexelCopyTextureInfo ImageRegion(D3DTexture* image, const SResourceCoordinate& offset)
{
	wgpu::TexelCopyTextureInfo out{};
	out.texture = image->texture;
	const uint32 mips = out.texture.GetMipLevelCount();
	out.mipLevel = offset.Subresource % mips;
	out.origin = {offset.Left, offset.Top, offset.Front + offset.Subresource / mips};
	return out;
}

wgpu::Extent3D ImageSize(D3DTexture* image, uint32 mip)
{
	const auto& texture = image->texture;
	const uint32 depth = texture.GetDimension() == wgpu::TextureDimension::e3D ? std::max(1u, texture.GetDepthOrArrayLayers() >> mip) : 1u;
	return {std::max(1u, texture.GetWidth() >> mip), std::max(1u, texture.GetHeight() >> mip), depth};
}

struct SReadback
{
	std::vector<uint8> data;
	uint32 pitch = 0, plane = 0;
	bool finished = false, valid = false;
};

class CStagingTexture : public WebGPU::CResource
{
public:
	explicit CStagingTexture(D3D11_RESOURCE_DIMENSION type) : dimension(type) {}
	D3D11_RESOURCE_DIMENSION GetDimension() const override { return dimension; }
	D3D11_RESOURCE_DIMENSION dimension;
	std::map<uint32, std::shared_ptr<SReadback>> regions;
};

WebGPU::STextureFormat PixelLayout(D3DTexture* image)
{
	return WebGPU::GetTextureFormat(DeviceFormats::ConvertToTexFormat(image->format));
}

std::shared_ptr<SReadback> AllocateRegion(const wgpu::Extent3D& extent, const WebGPU::STextureFormat& pixel)
{
	auto region = std::make_shared<SReadback>();
	const uint32 blocks = (extent.width + pixel.blockSize - 1) / pixel.blockSize;
	region->pitch = (blocks * pixel.bytesPerBlock + 255) & ~255u;
	region->plane = region->pitch * ((extent.height + pixel.blockSize - 1) / pixel.blockSize);
	region->data.resize(size_t(region->plane) * extent.depthOrArrayLayers);
	return region;
}

void ReadImage(D3DTexture* image, const SResourceCoordinate& offset, wgpu::Extent3D extent, const std::shared_ptr<SReadback>& result)
{
	auto& device = CDevice::GetInstance();
	const auto pixel = PixelLayout(image);
	if (!result->plane || !result->pitch) { result->finished = true; return; }
	wgpu::BufferDescriptor desc{};
	desc.size = result->data.size();
	desc.usage = wgpu::BufferUsage::CopyDst | wgpu::BufferUsage::MapRead;
	auto staging = device.GetDevice().CreateBuffer(&desc);
	wgpu::TexelCopyBufferInfo target{};
	target.buffer = staging;
	target.layout.bytesPerRow = result->pitch;
	target.layout.rowsPerImage = result->plane / result->pitch;
	auto src = ImageRegion(image, offset);
	extent.width = ((extent.width + pixel.blockSize - 1) / pixel.blockSize) * pixel.blockSize;
	extent.height = ((extent.height + pixel.blockSize - 1) / pixel.blockSize) * pixel.blockSize;
	auto encoder = device.GetDevice().CreateCommandEncoder();
	encoder.CopyTextureToBuffer(&src, &target, &extent);
	device.Submit(encoder.Finish());
	staging.MapAsync(wgpu::MapMode::Read, 0, desc.size, wgpu::CallbackMode::AllowSpontaneous,
		[staging, result, extent, pixel](wgpu::MapAsyncStatus status, wgpu::StringView)
		{
			if (status == wgpu::MapAsyncStatus::Success)
			{
				const auto* mapped = static_cast<const uint8*>(staging.GetConstMappedRange());
				if (pixel.encoding == WebGPU::STextureFormat::EEncoding::Native)
					memcpy(result->data.data(), mapped, result->data.size());
				else
				{
					const uint32 rows = extent.height / pixel.blockSize;
					for (uint32 z = 0; z < extent.depthOrArrayLayers; ++z)
						for (uint32 y = 0; y < rows; ++y)
						{
							const size_t offset = size_t(z) * result->plane + size_t(y) * result->pitch;
							pixel.DecodeRow(result->data.data() + offset, mapped + offset, extent.width / pixel.blockSize);
						}
				}
				staging.Unmap();
				result->valid = true;
			}
			result->finished = true;
		});
}
}

void CDeviceCopyCommandInterfaceImpl::CopyImpl(D3DBuffer* src, D3DBuffer* dst, const SResourceRegionMapping& region)
{
	if (!region.Extent.Width) return;
	EndPass();
	GetEncoder().CopyBufferToBuffer(src->buffer, region.SourceOffset.Left, dst->buffer, region.DestinationOffset.Left, region.Extent.Width);
}

void CDeviceCopyCommandInterfaceImpl::CopyImpl(D3DBuffer* src, D3DBuffer* dst)
{
	SResourceRegionMapping region = {};
	region.Extent.Width = std::min(src->buffer.GetSize(), dst->buffer.GetSize());
	CopyImpl(src, dst, region);
}
void CDeviceCopyCommandInterfaceImpl::CopyImpl(CDeviceBuffer* src, CDeviceBuffer* dst) { CopyImpl(src->GetBuffer(), dst->GetBuffer()); }
void CDeviceCopyCommandInterfaceImpl::CopyImpl(CDeviceBuffer* src, CDeviceBuffer* dst, const SResourceRegionMapping& region) { CopyImpl(src->GetBuffer(), dst->GetBuffer(), region); }

void CDeviceCopyCommandInterfaceImpl::CopyImpl(D3DTexture* src, D3DTexture* dst, const SResourceRegionMapping& region)
{
	EndPass();
	const auto pixel = PixelLayout(src);
	auto source = region.SourceOffset, target = region.DestinationOffset;
	for (uint32 i = 0; i < std::max(1u, region.Extent.Subresources); ++i, ++source.Subresource, ++target.Subresource)
	{
		auto a = ImageRegion(src, source), b = ImageRegion(dst, target);
		const auto limit = ImageSize(src, a.mipLevel);
		wgpu::Extent3D extent = {std::min(region.Extent.Width, limit.width), std::min(region.Extent.Height, limit.height), std::min(region.Extent.Depth, limit.depthOrArrayLayers)};
		extent.width = ((extent.width + pixel.blockSize - 1) / pixel.blockSize) * pixel.blockSize;
		extent.height = ((extent.height + pixel.blockSize - 1) / pixel.blockSize) * pixel.blockSize;
		GetEncoder().CopyTextureToTexture(&a, &b, &extent);
	}
}
void CDeviceCopyCommandInterfaceImpl::CopyImpl(D3DTexture* src, D3DTexture* dst)
{
	SResourceRegionMapping region = {};
	const auto size = ImageSize(src, 0);
	const uint32 layers = src->texture.GetDimension() == wgpu::TextureDimension::e3D ? 1u : src->texture.GetDepthOrArrayLayers();
	region.Extent = {size.width, size.height, size.depthOrArrayLayers, src->texture.GetMipLevelCount() * layers};
	CopyImpl(src, dst, region);
}
void CDeviceCopyCommandInterfaceImpl::CopyImpl(CDeviceTexture* src, CDeviceTexture* dst, const SResourceRegionMapping& r) { CopyImpl(src->GetBaseTexture(), dst->GetBaseTexture(), r); }
void CDeviceCopyCommandInterfaceImpl::CopyImpl(D3DTexture* src, CDeviceTexture* dst, const SResourceRegionMapping& r) { CopyImpl(src, dst->GetBaseTexture(), r); }
void CDeviceCopyCommandInterfaceImpl::CopyImpl(CDeviceTexture* src, CDeviceTexture* dst) { CopyImpl(src->GetBaseTexture(), dst->GetBaseTexture()); }
void CDeviceCopyCommandInterfaceImpl::CopyImpl(CDeviceTexture* src, D3DTexture* dst) { CopyImpl(src->GetBaseTexture(), dst); }
void CDeviceCopyCommandInterfaceImpl::CopyImpl(D3DTexture* src, CDeviceTexture* dst) { CopyImpl(src, dst->GetBaseTexture()); }
void CDeviceCopyCommandInterfaceImpl::CopyImpl(D3DResource* src, D3DResource* dst)
{
	if (src->GetDimension() == D3D11_RESOURCE_DIMENSION_BUFFER) CopyImpl(static_cast<D3DBuffer*>(src), static_cast<D3DBuffer*>(dst));
	else CopyImpl(static_cast<D3DTexture*>(src), static_cast<D3DTexture*>(dst));
}

void CDeviceCopyCommandInterfaceImpl::CopyImpl(const void* src, CConstantBuffer* dst, const SResourceMemoryMapping& region)
{
	buffer_size_t offset, size;
	auto* buffer = dst->GetD3D(&offset, &size);
	if (buffer && region.ResourceOffset.Left <= size && region.Extent.Width <= size - region.ResourceOffset.Left)
		CDeviceObjectFactory::UploadContents(buffer, 0, offset + region.ResourceOffset.Left, region.Extent.Width, D3D11_MAP_WRITE, src);
}
void CDeviceCopyCommandInterfaceImpl::CopyImpl(const void* src, CConstantBuffer* dst, const SResourceMemoryAlignment& layout)
{
	SResourceMemoryMapping r = {layout, {}, {layout.volumeStride, 1, 1, 1}, 0};
	CopyImpl(src, dst, r);
}
void CDeviceCopyCommandInterfaceImpl::CopyImpl(const void* src, CDeviceBuffer* dst, const SResourceMemoryMapping& r)
{
	CDeviceObjectFactory::UploadContents(dst->GetBuffer(), 0, r.ResourceOffset.Left, r.Extent.Width, D3D11_MAP_WRITE, src);
}
void CDeviceCopyCommandInterfaceImpl::CopyImpl(const void* src, CDeviceBuffer* dst, const SResourceMemoryAlignment& layout)
{
	SResourceMemoryMapping r = {layout, {}, {layout.volumeStride, 1, 1, 1}, 0};
	CopyImpl(src, dst, r);
}
void CDeviceCopyCommandInterfaceImpl::CopyImpl(const void* src, CDeviceTexture* dst, const SResourceMemoryMapping& r)
{
	EndPass();
	auto image = ImageRegion(dst->GetBaseTexture(), r.ResourceOffset);
	const auto pixel = PixelLayout(dst->GetBaseTexture());
	const uint32 blocks = (r.Extent.Width + pixel.blockSize - 1) / pixel.blockSize;
	const uint32 rows = (r.Extent.Height + pixel.blockSize - 1) / pixel.blockSize;
	const uint32 bytes = blocks * pixel.bytesPerBlock;
	const uint32 pitch = (bytes + 255) & ~255u;
	if (!pitch || !rows || !r.Extent.Depth || blocks * pixel.SourceBytesPerBlock() > r.MemoryLayout.rowStride) return;
	wgpu::Extent3D extent = {blocks * pixel.blockSize, rows * pixel.blockSize, r.Extent.Depth};
	wgpu::BufferDescriptor desc{};
	desc.size = uint64(pitch) * rows * extent.depthOrArrayLayers;
	desc.usage = wgpu::BufferUsage::CopySrc;
	desc.mappedAtCreation = true;
	wgpu::TexelCopyBufferInfo upload{};
	upload.buffer = CDevice::GetInstance().GetDevice().CreateBuffer(&desc);
	upload.layout.bytesPerRow = pitch;
	upload.layout.rowsPerImage = rows;
	auto* mapped = static_cast<uint8*>(upload.buffer.GetMappedRange());
	for (uint32 z = 0; z < extent.depthOrArrayLayers; ++z)
		for (uint32 y = 0; y < rows; ++y)
		{
			auto* row = mapped + (size_t(z) * rows + y) * pitch;
			pixel.EncodeRow(row, static_cast<const uint8*>(src) + size_t(z) * r.MemoryLayout.planeStride + size_t(y) * r.MemoryLayout.rowStride, blocks);
		}
	upload.buffer.Unmap();
	GetEncoder().CopyBufferToTexture(&upload, &image, &extent);
}
void CDeviceCopyCommandInterfaceImpl::CopyImpl(const void* src, CDeviceTexture* dst, const SResourceMemoryAlignment& layout)
{
	SResourceMemoryMapping r = {layout, {}, dst->GetDimension(0, 1), 0};
	CopyImpl(src, dst, r);
}

void CDeviceCopyCommandInterfaceImpl::CopyImpl(CDeviceBuffer* src, void* dst, const SResourceMemoryMapping& r)
{
	Submit();
	CDevice::GetInstance().ReadBuffer(src->GetBuffer()->buffer, r.ResourceOffset.Left, r.Extent.Width, dst);
}
void CDeviceCopyCommandInterfaceImpl::CopyImpl(CDeviceBuffer* src, void* dst, const SResourceMemoryAlignment& layout)
{
	SResourceMemoryMapping r = {layout, {}, {layout.volumeStride, 1, 1, 1}, 0};
	CopyImpl(src, dst, r);
}
void CDeviceCopyCommandInterfaceImpl::CopyImpl(CDeviceTexture* src, void* dst, const SResourceMemoryMapping& r)
{
	Submit();
	auto* image = src->GetBaseTexture();
	const auto pixel = PixelLayout(image);
	wgpu::Extent3D extent = {r.Extent.Width, r.Extent.Height, r.Extent.Depth};
	auto read = AllocateRegion(extent, pixel);
	ReadImage(image, r.ResourceOffset, extent, read);
	while (!read->finished) emscripten_sleep(0);
	if (!read->valid) return;
	const uint32 rows = (extent.height + pixel.blockSize - 1) / pixel.blockSize;
	const uint32 bytes = ((extent.width + pixel.blockSize - 1) / pixel.blockSize) * pixel.SourceBytesPerBlock();
	if (bytes > r.MemoryLayout.rowStride) return;
	for (uint32 z = 0; z < extent.depthOrArrayLayers; ++z)
		for (uint32 y = 0; y < rows; ++y)
			memcpy(static_cast<uint8*>(dst) + z * r.MemoryLayout.planeStride + y * r.MemoryLayout.rowStride, read->data.data() + z * read->plane + y * read->pitch, bytes);
}
void CDeviceCopyCommandInterfaceImpl::CopyImpl(CDeviceTexture* src, void* dst, const SResourceMemoryAlignment& layout)
{
	SResourceMemoryMapping r = {layout, {}, src->GetDimension(0, 1), 0};
	CopyImpl(src, dst, r);
}

D3DResource* CDeviceObjectFactory::AllocateStagingResource(D3DResource* source, bool, void*& address)
{
	address = nullptr;
	return new CStagingTexture(source->GetDimension());
}
void CDeviceObjectFactory::ReleaseStagingResource(D3DResource* resource) { SAFE_RELEASE(resource); }

void CDeviceTexture::DownloadToStagingResource(uint32 subresource, StagingHook callback)
{
	auto* image = GetBaseTexture();
	if (!m_pStagingResource[0]) m_pStagingResource[0] = new CStagingTexture(image->GetDimension());
	const auto extent = ImageSize(image, subresource % image->texture.GetMipLevelCount());
	auto data = AllocateRegion(extent, PixelLayout(image));
	static_cast<CStagingTexture*>(m_pStagingResource[0])->regions[subresource] = data;
	GetDeviceObjectFactory().GetCoreCommandList().Submit();
	ReadImage(image, {0, 0, 0, subresource}, extent, data);
	if (callback)
	{
		while (!data->finished) emscripten_sleep(0);
		if (data->valid) callback(data->data.data(), data->pitch, data->plane);
	}
}
void CDeviceTexture::DownloadToStagingResource(uint32 subresource) { DownloadToStagingResource(subresource, {}); }
void CDeviceTexture::AccessCurrStagingResource(uint32 subresource, bool upload, StagingHook callback)
{
	auto*& staging = m_pStagingResource[upload];
	auto* image = GetBaseTexture();
	if (upload && !staging) staging = new CStagingTexture(image->GetDimension());
	if (!staging || !callback) return;
	auto& data = static_cast<CStagingTexture*>(staging)->regions[subresource];
	if (upload && !data)
		data = AllocateRegion(ImageSize(image, subresource % image->texture.GetMipLevelCount()), PixelLayout(image));
	if (data && (upload || data->valid)) callback(data->data.data(), data->pitch, data->plane);
}
bool CDeviceTexture::AccessCurrStagingResource(uint32 subresource, bool upload)
{
	if (upload) return true;
	auto* staging = static_cast<CStagingTexture*>(m_pStagingResource[0]);
	if (!staging) return false;
	auto it = staging->regions.find(subresource);
	return it != staging->regions.end() && it->second && it->second->valid;
}
void CDeviceTexture::UploadFromStagingResource(uint32 subresource, StagingHook callback)
{
	AccessCurrStagingResource(subresource, true, [&](void* data, uint32 row, uint32 plane)
	{
		if (callback && !callback(data, row, plane)) return false;
		const auto mip = subresource % GetBaseTexture()->texture.GetMipLevelCount();
		auto extent = GetDimension(mip, 1);
		SResourceMemoryMapping r = {{PixelLayout(GetBaseTexture()).SourceBytesPerBlock(), row, plane, plane * extent.Depth}, {0, 0, 0, subresource}, extent, 0};
		GetDeviceObjectFactory().GetCoreCommandList().GetCopyInterface()->Copy(data, this, r);
		return true;
	});
}
void CDeviceTexture::UploadFromStagingResource(uint32 subresource) { UploadFromStagingResource(subresource, {}); }
