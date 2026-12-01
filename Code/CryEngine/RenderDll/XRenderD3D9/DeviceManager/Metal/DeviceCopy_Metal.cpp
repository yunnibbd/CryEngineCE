// Copyright 2016-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "DeviceTexture_Metal.h"

namespace
{
struct SImageRegion
{
	MTL::Origin origin;
	uint32 mip;
	uint32 slice;
};

SImageRegion ImageRegion(const D3DTexture& image, const SResourceCoordinate& coordinate)
{
	const auto mipCount = image.texture->mipmapLevelCount();
	return { MTL::Origin(coordinate.Left, coordinate.Top, coordinate.Front),
		static_cast<uint32>(coordinate.Subresource % mipCount), static_cast<uint32>(coordinate.Subresource / mipCount) };
}

MTL::Size MipSize(const MTL::Texture& texture, unsigned mip)
{
	return MTL::Size(std::max<NS::UInteger>(1, texture.width() >> mip),
		std::max<NS::UInteger>(1, texture.height() >> mip), std::max<NS::UInteger>(1, texture.depth() >> mip));
}

struct SStagingTexture final : NCryMetal::CResource
{
	explicit SStagingTexture(D3D11_RESOURCE_DIMENSION type) : dimension(type) {}
	D3D11_RESOURCE_DIMENSION GetDimension() const override { return dimension; }

	D3D11_RESOURCE_DIMENSION dimension;
	NS::SharedPtr<MTL::Buffer> buffer;
	NS::SharedPtr<MTL::CommandBuffer> command;
	uint32 rowPitch = 0;
	uint32 planePitch = 0;
	uint32 subresource = ~0u;
};

SStagingTexture* PrepareStaging(D3DTexture& image, uint32 subresource, D3DResource* pResource)
{
	auto* pStaging = static_cast<SStagingTexture*>(pResource);
	if (!pStaging)
		return nullptr;
	const auto region = ImageRegion(image, SResourceCoordinate{ 0, 0, 0, subresource });
	const auto size = MipSize(*image.texture.get(), region.mip);
	const auto format = NCryMetal::GetTextureFormat(image.format);
	if (!format.bytesPerBlock)
		return nullptr;
	const auto bytesPerRow = ((size.width + format.blockSize - 1) / format.blockSize) * format.bytesPerBlock;
	pStaging->rowPitch = (bytesPerRow + 255) & ~255u;
	pStaging->planePitch = pStaging->rowPitch * ((size.height + format.blockSize - 1) / format.blockSize);
	const auto bytes = pStaging->planePitch * size.depth;
	if (!pStaging->buffer || pStaging->buffer->length() < bytes
		|| (pStaging->command && pStaging->command->status() < MTL::CommandBufferStatusCompleted))
		pStaging->buffer = NS::TransferPtr(NCryMetal::CDevice::GetInstance().GetMetalDevice()->newBuffer(bytes, MTL::ResourceStorageModeShared));
	pStaging->subresource = subresource;
	pStaging->command.reset();
	return pStaging->buffer ? pStaging : nullptr;
}
}

void CDeviceCopyCommandInterfaceImpl::CopyImpl(D3DBuffer* pSource, D3DBuffer* pTarget, const SResourceRegionMapping& mapping)
{
	if (pSource && pTarget && mapping.Extent.Width)
		if (auto* pBlit = BeginBlit())
			pBlit->copyFromBuffer(pSource->buffer.get(), mapping.SourceOffset.Left, pTarget->buffer.get(),
				mapping.DestinationOffset.Left, mapping.Extent.Width);
}

void CDeviceCopyCommandInterfaceImpl::CopyImpl(D3DBuffer* pSource, D3DBuffer* pTarget)
{
	if (!pSource || !pTarget)
		return;
	SResourceRegionMapping mapping = {};
	mapping.Extent.Width = std::min(pSource->desc.ByteWidth, pTarget->desc.ByteWidth);
	CopyImpl(pSource, pTarget, mapping);
}

void CDeviceCopyCommandInterfaceImpl::CopyImpl(CDeviceBuffer* pSource, CDeviceBuffer* pTarget) { CopyImpl(pSource->GetBuffer(), pTarget->GetBuffer()); }
void CDeviceCopyCommandInterfaceImpl::CopyImpl(CDeviceBuffer* pSource, CDeviceBuffer* pTarget, const SResourceRegionMapping& mapping) { CopyImpl(pSource->GetBuffer(), pTarget->GetBuffer(), mapping); }

void CDeviceCopyCommandInterfaceImpl::CopyImpl(D3DTexture* pSource, D3DTexture* pTarget, const SResourceRegionMapping& mapping)
{
	if (!pSource || !pTarget || !mapping.Extent.Width || !mapping.Extent.Height || !mapping.Extent.Depth)
		return;
	auto* pBlit = BeginBlit();
	if (!pBlit)
		return;
	auto source = mapping.SourceOffset;
	auto target = mapping.DestinationOffset;
	for (uint32 i = 0; i < std::max(1u, mapping.Extent.Subresources); ++i, ++source.Subresource, ++target.Subresource)
	{
		const auto a = ImageRegion(*pSource, source);
		const auto b = ImageRegion(*pTarget, target);
		const auto sourceSize = MipSize(*pSource->texture.get(), a.mip);
		const auto targetSize = MipSize(*pTarget->texture.get(), b.mip);
		if (a.origin.x >= sourceSize.width || a.origin.y >= sourceSize.height || a.origin.z >= sourceSize.depth ||
			b.origin.x >= targetSize.width || b.origin.y >= targetSize.height || b.origin.z >= targetSize.depth)
			continue;
		const MTL::Size size(
			std::min<NS::UInteger>({ mapping.Extent.Width, sourceSize.width - a.origin.x, targetSize.width - b.origin.x }),
			std::min<NS::UInteger>({ mapping.Extent.Height, sourceSize.height - a.origin.y, targetSize.height - b.origin.y }),
			std::min<NS::UInteger>({ mapping.Extent.Depth, sourceSize.depth - a.origin.z, targetSize.depth - b.origin.z }));
		pBlit->copyFromTexture(pSource->texture.get(), a.slice, a.mip, a.origin, size,
			pTarget->texture.get(), b.slice, b.mip, b.origin);
	}
}

void CDeviceCopyCommandInterfaceImpl::CopyImpl(D3DTexture* pSource, D3DTexture* pTarget)
{
	if (!pSource || !pTarget)
		return;
	SResourceRegionMapping mapping = {};
	const auto size = MipSize(*pSource->texture.get(), 0);
	const auto mips = static_cast<uint32>(pSource->texture->mipmapLevelCount());
	mapping.Extent = { static_cast<uint32>(size.width), static_cast<uint32>(size.height), static_cast<uint32>(size.depth),
		mips * NCryMetal::GetTextureSlices(*pSource->texture.get()) };
	CopyImpl(pSource, pTarget, mapping);
}

void CDeviceCopyCommandInterfaceImpl::CopyImpl(CDeviceTexture* pSource, CDeviceTexture* pTarget) { CopyImpl(pSource->GetBaseTexture(), pTarget->GetBaseTexture()); }
void CDeviceCopyCommandInterfaceImpl::CopyImpl(CDeviceTexture* pSource, D3DTexture* pTarget) { CopyImpl(pSource->GetBaseTexture(), pTarget); }
void CDeviceCopyCommandInterfaceImpl::CopyImpl(D3DTexture* pSource, CDeviceTexture* pTarget) { CopyImpl(pSource, pTarget->GetBaseTexture()); }
void CDeviceCopyCommandInterfaceImpl::CopyImpl(CDeviceTexture* pSource, CDeviceTexture* pTarget, const SResourceRegionMapping& mapping) { CopyImpl(pSource->GetBaseTexture(), pTarget->GetBaseTexture(), mapping); }
void CDeviceCopyCommandInterfaceImpl::CopyImpl(D3DTexture* pSource, CDeviceTexture* pTarget, const SResourceRegionMapping& mapping) { CopyImpl(pSource, pTarget->GetBaseTexture(), mapping); }

void CDeviceCopyCommandInterfaceImpl::CopyImpl(D3DResource* pSource, D3DResource* pTarget)
{
	if (!pSource || !pTarget || pSource->GetDimension() != pTarget->GetDimension())
		return;
	if (pSource->GetDimension() == D3D11_RESOURCE_DIMENSION_BUFFER)
		CopyImpl(static_cast<D3DBuffer*>(pSource), static_cast<D3DBuffer*>(pTarget));
	else
		CopyImpl(static_cast<D3DTexture*>(pSource), static_cast<D3DTexture*>(pTarget));
}

void CDeviceCopyCommandInterfaceImpl::CopyImpl(const void* pSource, CConstantBuffer* pTarget, const SResourceMemoryMapping& mapping)
{
	buffer_size_t offset, size;
	if (auto* pBuffer = pTarget->GetD3D(&offset, &size))
		if (mapping.ResourceOffset.Left <= size && mapping.Extent.Width <= size - mapping.ResourceOffset.Left)
			Upload(pBuffer->buffer.get(), offset + mapping.ResourceOffset.Left, pSource, mapping.Extent.Width);
}

void CDeviceCopyCommandInterfaceImpl::CopyImpl(const void* pSource, CDeviceBuffer* pTarget, const SResourceMemoryMapping& mapping)
{
	Upload(pTarget->GetBuffer()->buffer.get(), mapping.ResourceOffset.Left, pSource, mapping.Extent.Width);
}

void CDeviceCopyCommandInterfaceImpl::CopyImpl(const void* pSource, CDeviceTexture* pTarget, const SResourceMemoryMapping& mapping)
{
	auto& image = *pTarget->GetBaseTexture();
	const auto region = ImageRegion(image, mapping.ResourceOffset);
	const auto& extent = mapping.Extent;
	NCryMetal::UploadTexture(*this, image, region.slice, region.mip, region.origin, MTL::Size(extent.Width, extent.Height, extent.Depth),
		pSource, mapping.MemoryLayout.rowStride, mapping.MemoryLayout.planeStride);
}

void CDeviceCopyCommandInterfaceImpl::CopyImpl(const void* pSource, CConstantBuffer* pTarget, const SResourceMemoryAlignment& layout)
{
	CopyImpl(pSource, pTarget, { layout, {}, { layout.rowStride, 1, 1, 1 }, 0 });
}

void CDeviceCopyCommandInterfaceImpl::CopyImpl(const void* pSource, CDeviceBuffer* pTarget, const SResourceMemoryAlignment& layout)
{
	CopyImpl(pSource, pTarget, { layout, {}, { layout.rowStride, 1, 1, 1 }, 0 });
}
void CDeviceCopyCommandInterfaceImpl::CopyImpl(const void* pSource, CDeviceTexture* pTarget, const SResourceMemoryAlignment& layout) { CopyImpl(pSource, pTarget, { layout, {}, pTarget->GetDimension(0, 1), 0 }); }

void CDeviceCopyCommandInterfaceImpl::CopyImpl(CDeviceBuffer* pSource, void* pTarget, const SResourceMemoryMapping& mapping)
{
	if (auto command = Submit())
		command->waitUntilCompleted();
	CDeviceObjectFactory::DownloadContents(pSource->GetBuffer(), 0, mapping.ResourceOffset.Left, mapping.Extent.Width, D3D11_MAP_READ, pTarget);
}

void CDeviceCopyCommandInterfaceImpl::CopyImpl(CDeviceTexture* pSource, void* pTarget, const SResourceMemoryMapping& mapping)
{
	auto& image = *pSource->GetBaseTexture();
	const auto pixel = NCryMetal::GetTextureFormat(image.format);
	if (!pixel.bytesPerBlock)
		return;
	const auto region = ImageRegion(image, mapping.ResourceOffset);
	const auto& extent = mapping.Extent;
	const size_t bytesPerRow = ((extent.Width + pixel.blockSize - 1) / pixel.blockSize) * pixel.bytesPerBlock;
	const size_t rows = (extent.Height + pixel.blockSize - 1) / pixel.blockSize;
	const size_t pitch = (bytesPerRow + 255) & ~size_t(255);
	const size_t plane = pitch * rows;
	auto staging = NS::TransferPtr(NCryMetal::CDevice::GetInstance().GetMetalDevice()->newBuffer(plane * extent.Depth, MTL::ResourceStorageModeShared));
	if (!staging || mapping.MemoryLayout.rowStride < bytesPerRow)
		return;

	if (auto* pBlit = BeginBlit())
	{
		pBlit->copyFromTexture(image.texture.get(), region.slice, region.mip, region.origin,
			MTL::Size(extent.Width, extent.Height, extent.Depth), staging.get(), 0, pitch, plane);
		auto command = Submit();
		command->waitUntilCompleted();
		if (command->status() != MTL::CommandBufferStatusCompleted)
			return;
		auto* pOutput = static_cast<uint8*>(pTarget);
		const auto* pInput = static_cast<const uint8*>(staging->contents());
		for (uint32 z = 0; z < extent.Depth; ++z)
			for (size_t y = 0; y < rows; ++y)
				memcpy(pOutput + z * mapping.MemoryLayout.planeStride + y * mapping.MemoryLayout.rowStride,
					pInput + z * plane + y * pitch, bytesPerRow);
	}
}

void CDeviceCopyCommandInterfaceImpl::CopyImpl(CDeviceBuffer* pSource, void* pTarget, const SResourceMemoryAlignment& layout)
{
	CopyImpl(pSource, pTarget, { layout, {}, { layout.rowStride, 1, 1, 1 }, 0 });
}
void CDeviceCopyCommandInterfaceImpl::CopyImpl(CDeviceTexture* pSource, void* pTarget, const SResourceMemoryAlignment& layout) { CopyImpl(pSource, pTarget, { layout, {}, pSource->GetDimension(0, 1), 0 }); }

D3DResource* CDeviceObjectFactory::AllocateStagingResource(D3DResource* pSource, bool, void*& address)
{
	address = nullptr;
	return pSource ? new SStagingTexture(pSource->GetDimension()) : nullptr;
}
void CDeviceObjectFactory::ReleaseStagingResource(D3DResource* pResource) { SAFE_RELEASE(pResource); }

void CDeviceTexture::DownloadToStagingResource(uint32 subresource, StagingHook callback)
{
	auto& image = *GetBaseTexture();
	if (!m_pStagingResource[0])
	{
		void* pAddress = nullptr;
		m_pStagingResource[0] = GetDeviceObjectFactory().AllocateStagingResource(&image, false, pAddress);
	}
	auto* pStaging = PrepareStaging(image, subresource, m_pStagingResource[0]);
	if (!pStaging)
		return;
	auto& command = GetDeviceObjectFactory().GetCoreCommandList();
	const auto region = ImageRegion(image, SResourceCoordinate{ 0, 0, 0, subresource });
	if (auto* pBlit = command.BeginBlit())
	{
		pBlit->copyFromTexture(image.texture.get(), region.slice, region.mip, region.origin, MipSize(*image.texture.get(), region.mip),
			pStaging->buffer.get(), 0, pStaging->rowPitch, pStaging->planePitch);
		pStaging->command = command.Submit();
		if (callback)
		{
			pStaging->command->waitUntilCompleted();
			AccessCurrStagingResource(subresource, false, std::move(callback));
		}
	}
}
void CDeviceTexture::DownloadToStagingResource(uint32 subresource) { DownloadToStagingResource(subresource, {}); }

void CDeviceTexture::AccessCurrStagingResource(uint32 subresource, bool upload, StagingHook callback)
{
	auto* pStaging = static_cast<SStagingTexture*>(m_pStagingResource[upload ? 1 : 0]);
	if (upload)
		pStaging = PrepareStaging(*GetBaseTexture(), subresource, pStaging);
	if (callback && pStaging && pStaging->subresource == subresource && pStaging->buffer &&
		(!pStaging->command || pStaging->command->status() == MTL::CommandBufferStatusCompleted))
		callback(pStaging->buffer->contents(), pStaging->rowPitch, pStaging->planePitch);
}

bool CDeviceTexture::AccessCurrStagingResource(uint32 subresource, bool upload)
{
	auto* pStaging = static_cast<SStagingTexture*>(m_pStagingResource[upload ? 1 : 0]);
	return pStaging && pStaging->subresource == subresource && pStaging->buffer
		&& (!pStaging->command || pStaging->command->status() == MTL::CommandBufferStatusCompleted);
}

void CDeviceTexture::UploadFromStagingResource(uint32 subresource, StagingHook callback)
{
	auto& image = *GetBaseTexture();
	auto* pStaging = static_cast<SStagingTexture*>(m_pStagingResource[1]);
	if (callback)
		pStaging = PrepareStaging(image, subresource, pStaging);
	if (!pStaging || pStaging->subresource != subresource || !pStaging->buffer)
		return;
	if (callback && !callback(pStaging->buffer->contents(), pStaging->rowPitch, pStaging->planePitch))
		return;
	auto& command = GetDeviceObjectFactory().GetCoreCommandList();
	const auto region = ImageRegion(image, SResourceCoordinate{ 0, 0, 0, subresource });
	if (auto* pBlit = command.BeginBlit())
	{
		pBlit->copyFromBuffer(pStaging->buffer.get(), 0, pStaging->rowPitch, pStaging->planePitch, MipSize(*image.texture.get(), region.mip),
			image.texture.get(), region.slice, region.mip, region.origin);
		pStaging->command = command.Submit();
	}
}
void CDeviceTexture::UploadFromStagingResource(uint32 subresource) { UploadFromStagingResource(subresource, {}); }
