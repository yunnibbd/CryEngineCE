// Copyright 2016-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "DeviceTexture_Metal.h"

namespace NCryMetal
{
STextureFormat GetTextureFormat(DXGI_FORMAT format)
{
	const bool srgb = DeviceFormats::ConvertToSRGB(format) == format;
	switch (DeviceFormats::ConvertToTexFormat(format))
	{
	case eTF_A8: return { MTL::PixelFormatA8Unorm, 1, 1 };
	case eTF_R8: return { MTL::PixelFormatR8Unorm, 1, 1 };
	case eTF_R8S: return { MTL::PixelFormatR8Snorm, 1, 1 };
	case eTF_R8G8: return { MTL::PixelFormatRG8Unorm, 1, 2 };
	case eTF_R8G8S: return { MTL::PixelFormatRG8Snorm, 1, 2 };
	case eTF_R8G8B8A8: return { srgb ? MTL::PixelFormatRGBA8Unorm_sRGB : MTL::PixelFormatRGBA8Unorm, 1, 4 };
	case eTF_R8G8B8A8S: return { MTL::PixelFormatRGBA8Snorm, 1, 4 };
	case eTF_B8G8R8X8:
	case eTF_B8G8R8A8: return { srgb ? MTL::PixelFormatBGRA8Unorm_sRGB : MTL::PixelFormatBGRA8Unorm, 1, 4 };
	case eTF_R10G10B10A2: return { MTL::PixelFormatRGB10A2Unorm, 1, 4 };
	case eTF_R11G11B10F: return { MTL::PixelFormatRG11B10Float, 1, 4 };
	case eTF_R9G9B9E5: return { MTL::PixelFormatRGB9E5Float, 1, 4 };
	case eTF_R16: return { MTL::PixelFormatR16Unorm, 1, 2 };
	case eTF_R16S: return { MTL::PixelFormatR16Snorm, 1, 2 };
	case eTF_R16G16: return { MTL::PixelFormatRG16Unorm, 1, 4 };
	case eTF_R16G16S: return { MTL::PixelFormatRG16Snorm, 1, 4 };
	case eTF_R16G16B16A16: return { MTL::PixelFormatRGBA16Unorm, 1, 8 };
	case eTF_R16G16B16A16S: return { MTL::PixelFormatRGBA16Snorm, 1, 8 };
	case eTF_R16F: return { MTL::PixelFormatR16Float, 1, 2 };
	case eTF_R16G16F: return { MTL::PixelFormatRG16Float, 1, 4 };
	case eTF_R16G16B16A16F: return { MTL::PixelFormatRGBA16Float, 1, 8 };
	case eTF_R32F: return { MTL::PixelFormatR32Float, 1, 4 };
	case eTF_R32G32F: return { MTL::PixelFormatRG32Float, 1, 8 };
	case eTF_R32G32B32A32F: return { MTL::PixelFormatRGBA32Float, 1, 16 };
	case eTF_S8: return { MTL::PixelFormatStencil8, 1, 1 };
	case eTF_D16: return { MTL::PixelFormatDepth16Unorm, 1, 2 };
	case eTF_D24:
	case eTF_D32F: return { MTL::PixelFormatDepth32Float, 1, 4 };
	case eTF_D24S8:
	case eTF_D32FS8: return { MTL::PixelFormatDepth32Float_Stencil8, 1, 0 };
	case eTF_BC1: return { srgb ? MTL::PixelFormatBC1_RGBA_sRGB : MTL::PixelFormatBC1_RGBA, 4, 8 };
	case eTF_BC2: return { srgb ? MTL::PixelFormatBC2_RGBA_sRGB : MTL::PixelFormatBC2_RGBA, 4, 16 };
	case eTF_BC3: return { srgb ? MTL::PixelFormatBC3_RGBA_sRGB : MTL::PixelFormatBC3_RGBA, 4, 16 };
	case eTF_BC4U: return { MTL::PixelFormatBC4_RUnorm, 4, 8 };
	case eTF_BC4S: return { MTL::PixelFormatBC4_RSnorm, 4, 8 };
	case eTF_BC5U: return { MTL::PixelFormatBC5_RGUnorm, 4, 16 };
	case eTF_BC5S: return { MTL::PixelFormatBC5_RGSnorm, 4, 16 };
	case eTF_BC6UH: return { MTL::PixelFormatBC6H_RGBUfloat, 4, 16 };
	case eTF_BC6SH: return { MTL::PixelFormatBC6H_RGBFloat, 4, 16 };
	case eTF_BC7: return { srgb ? MTL::PixelFormatBC7_RGBAUnorm_sRGB : MTL::PixelFormatBC7_RGBAUnorm, 4, 16 };
	default: break;
	}
	switch (format)
	{
	case DXGI_FORMAT_R8_UINT: return { MTL::PixelFormatR8Uint, 1, 1 };
	case DXGI_FORMAT_R16_UINT: return { MTL::PixelFormatR16Uint, 1, 2 };
	case DXGI_FORMAT_R32_UINT: return { MTL::PixelFormatR32Uint, 1, 4 };
	case DXGI_FORMAT_R32_SINT: return { MTL::PixelFormatR32Sint, 1, 4 };
	case DXGI_FORMAT_R32G32_UINT: return { MTL::PixelFormatRG32Uint, 1, 8 };
	case DXGI_FORMAT_R32G32B32A32_UINT: return { MTL::PixelFormatRGBA32Uint, 1, 16 };
	default: return {};
	}
}

D3D11_RESOURCE_DIMENSION CTexture::GetDimension() const
{
	switch (texture->textureType())
	{
	case MTL::TextureType1D:
	case MTL::TextureType1DArray: return D3D11_RESOURCE_DIMENSION_TEXTURE1D;
	case MTL::TextureType3D: return D3D11_RESOURCE_DIMENSION_TEXTURE3D;
	default: return D3D11_RESOURCE_DIMENSION_TEXTURE2D;
	}
}

void CTexture::SetLabel(const char* name)
{
	CObject::SetLabel(name);
	if (texture)
	{
		auto pool = NS::TransferPtr(NS::AutoreleasePool::alloc()->init());
		texture->setLabel(NS::String::string(name, NS::UTF8StringEncoding));
	}
}

uint32 GetTextureSlices(const MTL::Texture& texture)
{
	const auto type = texture.textureType();
	return static_cast<uint32>(texture.arrayLength()) * (type == MTL::TextureTypeCube || type == MTL::TextureTypeCubeArray ? 6 : 1);
}

bool UploadTexture(CDeviceCommandListImpl& command, CTexture& image, uint32 slice, uint32 mip,
	const MTL::Origin& origin, const MTL::Size& size, const void* pData, size_t rowPitch, size_t planePitch)
{
	const auto pixel = GetTextureFormat(image.format);
	if (!pixel.bytesPerBlock || !pData || !size.width || !size.height || !size.depth)
		return false;
	const size_t rowBytes = ((size.width + pixel.blockSize - 1) / pixel.blockSize) * pixel.bytesPerBlock;
	const size_t rows = (size.height + pixel.blockSize - 1) / pixel.blockSize;
	if (rowPitch < rowBytes || (size.depth > 1 && planePitch < rowPitch * rows))
		return false;

	const size_t uploadRow = (rowBytes + 255) & ~size_t(255);
	const size_t uploadPlane = uploadRow * rows;
	auto* pDevice = CDevice::GetInstance().GetMetalDevice();
	auto staging = NS::TransferPtr(pDevice->newBuffer(uploadPlane * size.depth, MTL::ResourceStorageModeShared | MTL::ResourceCPUCacheModeWriteCombined));
	if (!staging)
		return false;

	auto* pTarget = static_cast<uint8*>(staging->contents());
	const auto* pSource = static_cast<const uint8*>(pData);
	for (size_t z = 0; z < size.depth; ++z)
		for (size_t y = 0; y < rows; ++y)
			memcpy(pTarget + z * uploadPlane + y * uploadRow, pSource + z * planePitch + y * rowPitch, rowBytes);

	auto* pBlit = command.BeginBlit();
	if (!pBlit)
		return false;
	pBlit->copyFromBuffer(staging.get(), 0, uploadRow, uploadPlane, size, image.texture.get(), slice, mip, origin);
	return true;
}
}

namespace
{
using Factory = CDeviceObjectFactory;

NCryMetal::CTexture* CreateImage(uint32 width, uint32 height, uint32 depth, uint32 mips, uint32 layers,
	uint32 flags, DXGI_FORMAT format, MTL::TextureType type, const STexturePayload* pPayload)
{
	const auto nativeFormat = (flags & Factory::BIND_DEPTH_STENCIL) ? DeviceFormats::ConvertToDepthStencil(format) : format;
	const auto pixel = NCryMetal::GetTextureFormat(nativeFormat);
	auto* pDevice = NCryMetal::CDevice::GetInstance().GetMetalDevice();
	if (!width || !height || !depth || !mips || !layers || pixel.format == MTL::PixelFormatInvalid
		|| (pixel.blockSize > 1 && !pDevice->supportsBCTextureCompression()))
		return nullptr;

	const uint32 samples = pPayload ? std::max<uint32>(1, pPayload->m_nDstMSAASamples) : 1;
	if (!pDevice->supportsTextureSampleCount(samples))
		return nullptr;
	if (samples > 1)
		type = layers == 1 ? MTL::TextureType2DMultisample : MTL::TextureType2DMultisampleArray;

	auto desc = NS::TransferPtr(MTL::TextureDescriptor::alloc()->init());
	desc->setTextureType(type);
	desc->setWidth(width);
	desc->setHeight(height);
	desc->setDepth(depth);
	desc->setMipmapLevelCount(mips);
	desc->setArrayLength(type == MTL::TextureTypeCube || type == MTL::TextureTypeCubeArray ? layers / 6 : layers);
	desc->setPixelFormat(pixel.format);
	desc->setSampleCount(samples);
	desc->setStorageMode(MTL::StorageModePrivate);
	MTL::TextureUsage usage = MTL::TextureUsagePixelFormatView;
	if (flags & Factory::BIND_SHADER_RESOURCE) usage |= MTL::TextureUsageShaderRead;
	if (flags & (Factory::BIND_DEPTH_STENCIL | Factory::BIND_RENDER_TARGET)) usage |= MTL::TextureUsageRenderTarget;
	if (flags & Factory::BIND_UNORDERED_ACCESS) usage |= MTL::TextureUsageShaderRead | MTL::TextureUsageShaderWrite;
	desc->setUsage(usage);
	auto texture = NS::TransferPtr(pDevice->newTexture(desc.get()));
	if (!texture)
		return nullptr;

	auto image = std::make_unique<NCryMetal::CTexture>();
	image->texture = std::move(texture);
	image->format = nativeFormat;
	image->flags = flags;
	if (pPayload && pPayload->m_pSysMemSubresourceData)
	{
		CDeviceCommandListUPtr backgroundUpload;
		if (!gcpRendD3D->m_pRT || !Factory::CanUseCoreCommandList())
			backgroundUpload = stl::make_unique<CDeviceCommandList>();
		auto& command = backgroundUpload ? *backgroundUpload : GetDeviceObjectFactory().GetCoreCommandList();

		const auto uploadInitialData = [&]()
		{
			for (uint32 slice = 0; slice < layers; ++slice)
			{
				for (uint32 mip = 0; mip < mips; ++mip)
				{
					const auto& data = pPayload->m_pSysMemSubresourceData[slice * mips + mip];
					if (data.m_pSysMem && !NCryMetal::UploadTexture(command, *image, slice, mip, MTL::Origin(),
						MTL::Size(std::max(1u, width >> mip), std::max(1u, height >> mip), std::max(1u, depth >> mip)),
						data.m_pSysMem, data.m_sSysMemAlignment.rowStride, data.m_sSysMemAlignment.planeStride))
						return false;
				}
			}
			return true;
		};

		const bool uploaded = uploadInitialData();
		if (backgroundUpload)
		{
			if (uploaded)
				backgroundUpload->Submit();
			else
				backgroundUpload->Close();
		}
		if (!uploaded)
			return nullptr;
	}
	return image.release();
}
}

HRESULT CDeviceObjectFactory::Create2DTexture(uint32 w, uint32 h, uint32 mips, uint32 layers, uint32 flags,
	const ColorF&, D3DFormat format, LPDEVICETEXTURE* out, const STexturePayload* pPayload)
{
	*out = nullptr;
	auto* pImage = CreateImage(w, h, 1, mips, layers, flags, format, layers == 1 ? MTL::TextureType2D : MTL::TextureType2DArray, pPayload);
	if (!pImage) return E_FAIL;
	*out = new CDeviceTexture();
	(*out)->m_pNativeResource = pImage;
	(*out)->m_nBaseAllocatedSize = pImage->texture->allocatedSize();
	return S_OK;
}

HRESULT CDeviceObjectFactory::CreateCubeTexture(uint32 w, uint32 mips, uint32 layers, uint32 flags, const ColorF&,
	D3DFormat format, LPDEVICETEXTURE* out, const STexturePayload* pPayload)
{
	*out = nullptr;
	if (!layers || layers % 6 != 0)
		return E_INVALIDARG;
	auto* pImage = CreateImage(w, w, 1, mips, layers, flags, format, layers == 6 ? MTL::TextureTypeCube : MTL::TextureTypeCubeArray, pPayload);
	if (!pImage) return E_FAIL;
	*out = new CDeviceTexture();
	(*out)->m_pNativeResource = pImage;
	(*out)->m_nBaseAllocatedSize = pImage->texture->allocatedSize();
	(*out)->m_bCube = true;
	return S_OK;
}

HRESULT CDeviceObjectFactory::CreateVolumeTexture(uint32 w, uint32 h, uint32 d, uint32 mips, uint32 flags, const ColorF&,
	D3DFormat format, LPDEVICETEXTURE* out, const STexturePayload* pPayload)
{
	*out = nullptr;
	auto* pImage = CreateImage(w, h, d, mips, 1, flags, format, MTL::TextureType3D, pPayload);
	if (!pImage) return E_FAIL;
	*out = new CDeviceTexture();
	(*out)->m_pNativeResource = pImage;
	(*out)->m_nBaseAllocatedSize = pImage->texture->allocatedSize();
	return S_OK;
}

CDeviceResourceView* CDeviceResource::CreateResourceView(const SResourceView view)
{
	if (!m_pNativeResource)
		return nullptr;
	const auto& v = view.m_Desc;
	const bool sampled = v.eViewType == SResourceView::eShaderResourceView;
	std::unique_ptr<CDeviceResourceView> result(v.eViewType == SResourceView::eRenderTargetView
		? static_cast<CDeviceResourceView*>(new NCryMetal::CRenderTargetView())
		: (v.eViewType == SResourceView::eDepthStencilView ? static_cast<CDeviceResourceView*>(new NCryMetal::CDepthStencilView()) : new CDeviceResourceView()));
	result->resource = m_pNativeResource;
	if (m_pNativeResource->GetDimension() == D3D11_RESOURCE_DIMENSION_BUFFER)
	{
		const auto* pBuffer = static_cast<NCryMetal::CBuffer*>(m_pNativeResource);
		const auto stride = m_eFlags & Factory::USAGE_RAW ? 1u : pBuffer->desc.StructureByteStride;
		const uint32 bitsForSize = 46 - v.nOffsetBits;
		result->offset = (v.nOffsetAndSize >> bitsForSize) * stride;
		result->size = (v.nOffsetAndSize & MASK64(bitsForSize)) * stride;
		if (pBuffer->isNullBuffer)
		{
			result->offset = 0;
			result->size = pBuffer->desc.ByteWidth;
		}
		if (!result->size || result->offset > pBuffer->desc.ByteWidth || result->size > pBuffer->desc.ByteWidth - result->offset)
			return nullptr;
		if (!(m_eFlags & (Factory::USAGE_STRUCTURED | Factory::USAGE_RAW)) && !v.bRaw)
		{
			const auto pixel = NCryMetal::GetTextureFormat(static_cast<DXGI_FORMAT>(v.nFormat));
			if (pixel.format != MTL::PixelFormatInvalid && pixel.blockSize == 1 && pixel.bytesPerBlock)
			{
				auto* pDevice = NCryMetal::CDevice::GetInstance().GetMetalDevice();
				const auto alignment = pDevice->minimumTextureBufferAlignmentForPixelFormat(pixel.format);
				const auto width = result->size / pixel.bytesPerBlock;
				const auto rowPitch = alignment ? Align(result->size, uint64(alignment)) : 0;
				if (width && alignment && result->offset % alignment == 0 && rowPitch <= pBuffer->buffer->length() - result->offset)
				{
					auto pool = NS::TransferPtr(NS::AutoreleasePool::alloc()->init());
					MTL::TextureUsage usage = sampled ? MTL::TextureUsageShaderRead :
						MTL::TextureUsageShaderRead | MTL::TextureUsageShaderWrite;
					if (!sampled && (pixel.format == MTL::PixelFormatR32Uint || pixel.format == MTL::PixelFormatR32Sint))
						usage |= MTL::TextureUsageShaderAtomic;
					auto* pDesc = MTL::TextureDescriptor::textureBufferDescriptor(pixel.format, width, pBuffer->buffer->resourceOptions(), usage);
					result->texture = NS::TransferPtr(pBuffer->buffer->newTexture(pDesc, result->offset, rowPitch));
				}
			}
		}
		return result.release();
	}

	const auto* pImage = static_cast<NCryMetal::CTexture*>(m_pNativeResource);
	auto& texture = *pImage->texture.get();
	const uint32 layers = NCryMetal::GetTextureSlices(texture);
	const auto all = SResourceView(~0ULL).m_Desc;
	const uint32 mipLevels = static_cast<uint32>(texture.mipmapLevelCount());
	if (v.nFirstSlice >= layers || v.nMostDetailedMip >= mipLevels)
		return nullptr;
	result->mip = v.nMostDetailedMip;
	result->slice = v.nFirstSlice;
	result->mipCount = !sampled ? 1 : (!v.nMipCount || v.nMipCount == all.nMipCount ? mipLevels - result->mip : static_cast<uint32>(v.nMipCount));
	result->sliceCount = !v.nSliceCount || v.nSliceCount == all.nSliceCount ? layers - result->slice : static_cast<uint32>(v.nSliceCount);
	const auto format = v.bSrgbRead && DeviceFormats::IsSRGBReadable(pImage->format)
		? NCryMetal::GetTextureFormat(DeviceFormats::ConvertToSRGB(pImage->format)).format : texture.pixelFormat();
	auto type = texture.textureType();
	if (type == MTL::TextureTypeCube || type == MTL::TextureTypeCubeArray || type == MTL::TextureType2DArray)
	{
		if (sampled && (type == MTL::TextureTypeCube || type == MTL::TextureTypeCubeArray) && result->sliceCount >= 6)
			type = result->sliceCount == 6 ? MTL::TextureTypeCube : MTL::TextureTypeCubeArray;
		else
			type = result->sliceCount == 1 ? MTL::TextureType2D : MTL::TextureType2DArray;
	}
	if (format == texture.pixelFormat() && type == texture.textureType()
		&& result->mip == 0 && result->mipCount == mipLevels && result->slice == 0 && result->sliceCount == layers)
		result->texture = pImage->texture;
	else
		result->texture = NS::TransferPtr(texture.newTextureView(format, type, NS::Range(result->mip, result->mipCount),
			NS::Range(result->slice, result->sliceCount)));
	return result->texture ? result.release() : nullptr;
}

UINT64 CDeviceObjectFactory::QueryFormatSupport(D3DFormat format)
{
	const auto pixel = NCryMetal::GetTextureFormat(format);
	if (pixel.format == MTL::PixelFormatInvalid)
		return 0;
	uint64 result = FMTSUPPORT_TEXTURE2D | FMTSUPPORT_TEXTURECUBE | FMTSUPPORT_SHADER_LOAD | FMTSUPPORT_SHADER_SAMPLE | FMTSUPPORT_MIP;
	if (pixel.blockSize > 1)
		return NCryMetal::CDevice::GetInstance().GetMetalDevice()->supportsBCTextureCompression() ? result : 0;
	if (DeviceFormats::IsDepthStencil(format))
		return result | FMTSUPPORT_DEPTH_STENCIL | FMTSUPPORT_SHADER_SAMPLE_COMPARISON;
	result |= FMTSUPPORT_TEXTURE1D | FMTSUPPORT_TEXTURE3D;
	switch (pixel.format)
	{
	case MTL::PixelFormatRGBA8Unorm:
	case MTL::PixelFormatRGBA16Float:
		return result | FMTSUPPORT_RENDER_TARGET | FMTSUPPORT_BLENDABLE | FMTSUPPORT_TYPED_UNORDERED_ACCESS_VIEW;
	case MTL::PixelFormatR32Float:
	case MTL::PixelFormatRG32Float:
	case MTL::PixelFormatRGBA32Float:
	case MTL::PixelFormatR32Uint:
		return result | FMTSUPPORT_RENDER_TARGET | FMTSUPPORT_TYPED_UNORDERED_ACCESS_VIEW;
	default:
		return result | FMTSUPPORT_RENDER_TARGET | FMTSUPPORT_BLENDABLE;
	}
}

SResourceLayout CDeviceResource::GetLayout() const
{
	SResourceLayout layout = {};
	if (!m_pNativeResource) return layout;
	layout.m_eFlags = m_eFlags;
	if (m_pNativeResource->GetDimension() == D3D11_RESOURCE_DIMENSION_BUFFER)
	{
		const auto& desc = static_cast<NCryMetal::CBuffer*>(m_pNativeResource)->desc;
		layout.m_byteCount = desc.ByteWidth;
		layout.m_elementCount = desc.ByteWidth / std::max<UINT>(1, desc.StructureByteStride);
	}
	else
	{
		layout.m_elementCount = m_resourceElements;
		layout.m_byteCount = static_cast<const CDeviceTexture*>(this)->GetDeviceSize();
	}
	return layout;
}

CDeviceResource::ESubstitutionResult CDeviceResource::SubstituteUsedResource()
{
	if (!m_pNativeResource || m_pNativeResource->GetDimension() != D3D11_RESOURCE_DIMENSION_BUFFER ||
	    !(m_eFlags & CDeviceObjectFactory::USAGE_CPU_WRITE))
		return eSubResult_Kept;

	// The upload and geometry pools rewind here. Encoded commands still read the previous storage.
	if (!static_cast<NCryMetal::CBuffer*>(m_pNativeResource)->DiscardStorage())
		return eSubResult_Failed;
	ReleaseResourceViews();
	AllocatePredefinedResourceViews();
	return eSubResult_Substituted;
}

SBufferLayout CDeviceBuffer::GetLayout() const
{
	SBufferLayout layout = { m_eNativeFormat };
	if (const auto* pBuffer = GetBuffer())
	{
		layout.m_elementSize = m_eNativeFormat == DXGI_FORMAT_UNKNOWN ? pBuffer->desc.StructureByteStride : DeviceFormats::GetStride(m_eNativeFormat);
		if (layout.m_elementSize) layout.m_elementCount = pBuffer->desc.ByteWidth / layout.m_elementSize;
		layout.m_eFlags = m_eFlags;
	}
	return layout;
}

SResourceMemoryAlignment CDeviceBuffer::GetAlignment() const
{
	const auto layout = GetLayout();
	return SResourceMemoryAlignment::Linear(layout.m_elementSize, layout.m_elementCount);
}

SResourceDimension CDeviceBuffer::GetDimension() const
{
	return { GetBuffer() ? GetBuffer()->desc.ByteWidth : 0u, 1, 1, 1 };
}

STextureLayout CDeviceTexture::GetLayout() const
{
	STextureLayout result = {};
	const auto* pImage = GetBaseTexture();
	if (!pImage) return result;
	const auto& texture = *pImage->texture.get();
	result.m_nWidth = texture.width();
	result.m_nHeight = texture.height();
	result.m_nDepth = texture.depth();
	result.m_nArraySize = NCryMetal::GetTextureSlices(texture);
	result.m_nMips = texture.mipmapLevelCount();
	result.m_eSrcFormat = result.m_eDstFormat = DeviceFormats::ConvertToTexFormat(pImage->format);
	result.m_eTT = m_eTT;
	result.m_bIsSRGB = m_bIsSrgb;
	result.m_eFlags = m_eFlags;
	return result;
}

STextureLayout CDeviceTexture::GetLayout(D3DBaseView* pView)
{
	STextureLayout result = {};
	if (!pView || !pView->texture) return result;
	const auto* pImage = static_cast<NCryMetal::CTexture*>(pView->resource.get());
	const auto& texture = *pView->texture.get();
	result.m_nWidth = texture.width();
	result.m_nHeight = texture.height();
	result.m_nDepth = texture.depth();
	result.m_nArraySize = pView->sliceCount;
	result.m_nMips = pView->mipCount;
	result.m_eSrcFormat = result.m_eDstFormat = DeviceFormats::ConvertToTexFormat(pImage->format);
	result.m_eTT = texture.textureType() == MTL::TextureType3D ? eTT_3D : (texture.textureType() == MTL::TextureTypeCube ? eTT_Cube : eTT_2D);
	result.m_eFlags = pImage->flags;
	return result;
}

SResourceDimension CDeviceTexture::GetDimension(uint8 mip, uint8 slices) const
{
	const auto layout = GetLayout();
	return { std::max(1u, uint32(layout.m_nWidth) >> mip), std::max(1u, uint32(layout.m_nHeight) >> mip),
		std::max(1u, uint32(layout.m_nDepth) >> mip), slices ? uint32(slices) : uint32(layout.m_nArraySize) };
}

SResourceMemoryAlignment CDeviceTexture::GetAlignment(uint8 mip, uint8 slices) const
{
	const auto size = GetDimension(mip, slices);
	const auto pixel = NCryMetal::GetTextureFormat(m_eNativeFormat);
	return SResourceMemoryAlignment::Linear(pixel.bytesPerBlock, (size.Width + pixel.blockSize - 1) / pixel.blockSize,
		(size.Height + pixel.blockSize - 1) / pixel.blockSize, size.Depth);
}
