#include "StdAfx.h"
#include "DeviceResources_WebGPU.h"

static_assert(sizeof(HRESULT) == 4 && SUCCEEDED(S_FALSE) && FAILED(E_FAIL) && FAILED(E_INVALIDARG) && FAILED(DXGI_ERROR_DEVICE_REMOVED), "WebGPU requires signed 32-bit HRESULTs");

namespace
{
using Factory = CDeviceObjectFactory;

WebGPU::STextureFormat NativeFormat(DXGI_FORMAT format, bool srgb = false)
{
	switch (format)
	{
	case DXGI_FORMAT_R8G8B8A8_UNORM_SRGB: case DXGI_FORMAT_B8G8R8A8_UNORM_SRGB: case DXGI_FORMAT_B8G8R8X8_UNORM_SRGB:
	case DXGI_FORMAT_BC1_UNORM_SRGB: case DXGI_FORMAT_BC2_UNORM_SRGB: case DXGI_FORMAT_BC3_UNORM_SRGB: case DXGI_FORMAT_BC7_UNORM_SRGB:
		srgb = true;
		break;
	default: break;
	}
	return WebGPU::GetTextureFormat(DeviceFormats::ConvertToTexFormat(format), srgb);
}

WebGPU::CTexture* CreateImage(uint32 width, uint32 height, uint32 depth, uint32 mips, uint32 layers,
	uint32 flags, DXGI_FORMAT format, wgpu::TextureDimension dimension, bool cube, const STexturePayload* payload)
{
	auto& device = WebGPU::CDevice::GetInstance();
	const auto pixel = NativeFormat((flags & Factory::BIND_DEPTH_STENCIL) ? DeviceFormats::ConvertToDepthStencil(format) : format);
	if (!width || !height || !depth || !mips || !layers || pixel.format == wgpu::TextureFormat::Undefined ||
		(pixel.blockSize > 1 && !device.GetCapabilities().blockCompression))
		return nullptr;
	wgpu::TextureDescriptor desc{};
	desc.dimension = dimension;
	desc.size = { width, height, dimension == wgpu::TextureDimension::e3D ? depth : layers };
	desc.mipLevelCount = mips;
	desc.format = pixel.format;
	desc.sampleCount = payload ? std::max<uint32>(1, payload->m_nDstMSAASamples) : 1;
	desc.usage = wgpu::TextureUsage::None;
	if (desc.sampleCount == 1)
		desc.usage |= wgpu::TextureUsage::CopySrc | wgpu::TextureUsage::CopyDst;
	if (flags & Factory::BIND_SHADER_RESOURCE) desc.usage |= wgpu::TextureUsage::TextureBinding;
	if (flags & (Factory::BIND_DEPTH_STENCIL | Factory::BIND_RENDER_TARGET)) desc.usage |= wgpu::TextureUsage::RenderAttachment;
	if (flags & Factory::BIND_UNORDERED_ACCESS) desc.usage |= wgpu::TextureUsage::StorageBinding;
	const auto altFormat = DeviceFormats::IsSRGBReadable(format) ? NativeFormat(DeviceFormats::ConvertToSRGB(format)).format : desc.format;
	if (altFormat != desc.format && altFormat != wgpu::TextureFormat::Undefined)
	{
		desc.viewFormatCount = 1;
		desc.viewFormats = &altFormat;
	}
	auto native = device.GetDevice().CreateTexture(&desc);
	if (!native) return nullptr;
	if (payload && payload->m_pSysMemSubresourceData)
	{
		for (uint32 layer = 0; layer < layers; ++layer)
			for (uint32 mip = 0; mip < mips; ++mip)
			{
				const auto& data = payload->m_pSysMemSubresourceData[layer * mips + mip];
				if (!data.m_pSysMem) continue;
				wgpu::TexelCopyTextureInfo target{};
				target.texture = native;
				target.mipLevel = mip;
				target.origin.z = layer;
				wgpu::Extent3D extent = { std::max(1u, width >> mip), std::max(1u, height >> mip), std::max(1u, depth >> mip) };
				// Compressed mips occupy whole blocks, even below the nominal block size.
				extent.width = ((extent.width + pixel.blockSize - 1) / pixel.blockSize) * pixel.blockSize;
				extent.height = ((extent.height + pixel.blockSize - 1) / pixel.blockSize) * pixel.blockSize;
				const uint32 rows = extent.height / pixel.blockSize;
				wgpu::TexelCopyBufferLayout source{};
				source.bytesPerRow = data.m_sSysMemAlignment.rowStride;
				if (!source.bytesPerRow) return nullptr;
				source.rowsPerImage = data.m_sSysMemAlignment.planeStride ? data.m_sSysMemAlignment.planeStride / source.bytesPerRow : rows;
				const uint32 blocks = extent.width / pixel.blockSize;
				if (source.bytesPerRow < blocks * pixel.SourceBytesPerBlock() || source.rowsPerImage < rows) return nullptr;
				uint64 bytes = uint64(extent.depthOrArrayLayers - 1) * source.bytesPerRow * source.rowsPerImage
					+ uint64(rows - 1) * source.bytesPerRow + uint64(blocks) * pixel.SourceBytesPerBlock();
				if (data.m_sSysMemAlignment.volumeStride && bytes > data.m_sSysMemAlignment.volumeStride) return nullptr;
				const void* upload = data.m_pSysMem;
				std::vector<uint8> converted;
				if (pixel.encoding != WebGPU::STextureFormat::EEncoding::Native)
				{
					const uint32 pitch = blocks * pixel.bytesPerBlock;
					converted.resize(size_t(pitch) * rows * extent.depthOrArrayLayers);
					for (uint32 z = 0; z < extent.depthOrArrayLayers; ++z)
						for (uint32 y = 0; y < rows; ++y)
							pixel.EncodeRow(converted.data() + (size_t(z) * rows + y) * pitch,
								static_cast<const uint8*>(upload) + (size_t(z) * source.rowsPerImage + y) * source.bytesPerRow, blocks);
					source.bytesPerRow = pitch;
					source.rowsPerImage = rows;
					upload = converted.data();
					bytes = converted.size();
				}
				device.GetQueue().WriteTexture(&target, upload, bytes, &source, &extent);
			}
	}
	auto* image = new WebGPU::CTexture();
	image->texture = std::move(native);
	image->format = format;
	image->flags = flags;
	image->cube = cube;
	return image;
}
}

HRESULT CDeviceObjectFactory::Create2DTexture(uint32 w, uint32 h, uint32 mips, uint32 layers, uint32 flags,
	const ColorF&, D3DFormat format, LPDEVICETEXTURE* out, const STexturePayload* payload)
{
	*out = nullptr;
	auto* image = CreateImage(w, h, 1, mips, layers, flags, format, wgpu::TextureDimension::e2D, false, payload);
	if (!image) return E_FAIL;
	*out = new CDeviceTexture();
	(*out)->m_pNativeResource = image;
	(*out)->m_nBaseAllocatedSize = CDeviceTexture::TextureDataSize(w, h, 1, mips, layers, DeviceFormats::ConvertToTexFormat(format), eTM_Optimal, flags);
	return S_OK;
}

HRESULT CDeviceObjectFactory::CreateCubeTexture(uint32 w, uint32 mips, uint32 layers, uint32 flags, const ColorF& clear,
	D3DFormat format, LPDEVICETEXTURE* out, const STexturePayload* payload)
{
	const HRESULT hr = Create2DTexture(w, w, mips, layers, flags, clear, format, out, payload);
	if (SUCCEEDED(hr))
	{
		(*out)->m_bCube = true;
		(*out)->GetBaseTexture()->cube = true;
	}
	return hr;
}

HRESULT CDeviceObjectFactory::CreateVolumeTexture(uint32 w, uint32 h, uint32 d, uint32 mips, uint32 flags,
	const ColorF&, D3DFormat format, LPDEVICETEXTURE* out, const STexturePayload* payload)
{
	*out = nullptr;
	auto* image = CreateImage(w, h, d, mips, 1, flags, format, wgpu::TextureDimension::e3D, false, payload);
	if (!image) return E_FAIL;
	*out = new CDeviceTexture();
	(*out)->m_pNativeResource = image;
	(*out)->m_nBaseAllocatedSize = CDeviceTexture::TextureDataSize(w, h, d, mips, 1, DeviceFormats::ConvertToTexFormat(format), eTM_Optimal, flags);
	return S_OK;
}

CDeviceResourceView* CDeviceResource::CreateResourceView(const SResourceView view)
{
	if (!m_pNativeResource) return nullptr;
	const auto& v = view.m_Desc;
	const bool target = v.eViewType == SResourceView::eRenderTargetView;
	const bool depth = v.eViewType == SResourceView::eDepthStencilView;
	const bool sampled = v.eViewType == SResourceView::eShaderResourceView;
	std::unique_ptr<WebGPU::CResourceView> result;
	if (target) result.reset(new WebGPU::CRenderTargetView());
	else if (depth) result.reset(new WebGPU::CDepthStencilView());
	else result.reset(new WebGPU::CResourceView());
	result->resource = m_pNativeResource;
	if (m_pNativeResource->GetDimension() == D3D11_RESOURCE_DIMENSION_BUFFER)
	{
		auto* buffer = static_cast<WebGPU::CBuffer*>(m_pNativeResource);
		const uint32 shift = 46 - v.nOffsetBits;
		const uint32 stride = (m_eFlags & Factory::USAGE_RAW) ? 1u : buffer->desc.StructureByteStride;
		result->offset = (v.nOffsetAndSize >> shift) * stride;
		result->size = (v.nOffsetAndSize & MASK64(shift)) * stride;
		if (buffer->isNullBuffer)
		{
			result->offset = 0;
			result->size = buffer->buffer.GetSize();
		}
		if (!result->size || result->offset > buffer->buffer.GetSize() || result->size > buffer->buffer.GetSize() - result->offset)
			return nullptr;
	}
	else
	{
		auto* image = static_cast<WebGPU::CTexture*>(m_pNativeResource);
		const auto& native = image->texture;
		const bool volume = native.GetDimension() == wgpu::TextureDimension::e3D;
		const uint32 layers = volume ? 1 : native.GetDepthOrArrayLayers();
		const auto all = SResourceView(~0ULL).m_Desc;
		if (v.nFirstSlice >= layers || v.nMostDetailedMip >= native.GetMipLevelCount())
			return nullptr;
		wgpu::TextureViewDescriptor desc{};
		desc.baseArrayLayer = result->slice = v.nFirstSlice;
		desc.baseMipLevel = result->mip = v.nMostDetailedMip;
		desc.arrayLayerCount = result->sliceCount = !v.nSliceCount || v.nSliceCount == all.nSliceCount ? layers - desc.baseArrayLayer : uint32(v.nSliceCount);
		desc.mipLevelCount = result->mipCount = !sampled ? 1 : (!v.nMipCount || v.nMipCount == all.nMipCount ? native.GetMipLevelCount() - desc.baseMipLevel : uint32(v.nMipCount));
		desc.format = native.GetFormat();
		if (v.bSrgbRead && DeviceFormats::IsSRGBReadable(image->format))
			desc.format = NativeFormat(DeviceFormats::ConvertToSRGB(image->format)).format;
		if (volume) desc.dimension = wgpu::TextureViewDimension::e3D;
		else if (native.GetDimension() == wgpu::TextureDimension::e1D) desc.dimension = wgpu::TextureViewDimension::e1D;
		else if (sampled && image->cube && result->sliceCount >= 6)
			desc.dimension = result->sliceCount == 6 ? wgpu::TextureViewDimension::Cube : wgpu::TextureViewDimension::CubeArray;
		else desc.dimension = result->sliceCount > 1 ? wgpu::TextureViewDimension::e2DArray : wgpu::TextureViewDimension::e2D;
		if (sampled && (m_eFlags & Factory::BIND_DEPTH_STENCIL))
		{
			const bool stencil = (v.nFlags & SResourceView::eSRV_StencilOnly) != 0;
			desc.aspect = stencil ? wgpu::TextureAspect::StencilOnly : wgpu::TextureAspect::DepthOnly;
			if (stencil) desc.format = wgpu::TextureFormat::Stencil8;
			else if (desc.format == wgpu::TextureFormat::Depth24PlusStencil8) desc.format = wgpu::TextureFormat::Depth24Plus;
			else if (desc.format == wgpu::TextureFormat::Depth32FloatStencil8) desc.format = wgpu::TextureFormat::Depth32Float;
		}
		result->format = desc.format;
		result->textureView = native.CreateView(&desc);
		if (!result->textureView) return nullptr;
	}
	return result.release();
}

UINT64 CDeviceObjectFactory::QueryFormatSupport(D3DFormat format)
{
	const auto pixel = NativeFormat(format);
	if (pixel.format == wgpu::TextureFormat::Undefined || (pixel.blockSize > 1 && !WebGPU::CDevice::GetInstance().GetCapabilities().blockCompression))
		return 0;
	uint64 flags = FMTSUPPORT_TEXTURE2D | FMTSUPPORT_TEXTURECUBE | FMTSUPPORT_SHADER_LOAD | FMTSUPPORT_SHADER_SAMPLE | FMTSUPPORT_MIP;
	if (pixel.blockSize > 1)
		return flags;
	if (DeviceFormats::IsDepthStencil(format))
		return flags | FMTSUPPORT_DEPTH_STENCIL | FMTSUPPORT_SHADER_SAMPLE_COMPARISON;
	flags |= FMTSUPPORT_TEXTURE1D | FMTSUPPORT_TEXTURE3D;
	switch (pixel.format)
	{
	case wgpu::TextureFormat::RGBA8Unorm:
	case wgpu::TextureFormat::RGBA16Float:
		return flags | FMTSUPPORT_RENDER_TARGET | FMTSUPPORT_BLENDABLE | FMTSUPPORT_TYPED_UNORDERED_ACCESS_VIEW;
	case wgpu::TextureFormat::R32Float:
	case wgpu::TextureFormat::RG32Float:
	case wgpu::TextureFormat::RGBA32Float:
		return flags | FMTSUPPORT_RENDER_TARGET | FMTSUPPORT_TYPED_UNORDERED_ACCESS_VIEW;
	case wgpu::TextureFormat::R8Unorm:
	case wgpu::TextureFormat::RG8Unorm:
	case wgpu::TextureFormat::R16Float:
	case wgpu::TextureFormat::RG16Float:
	case wgpu::TextureFormat::BGRA8Unorm:
	case wgpu::TextureFormat::BGRA8UnormSrgb:
	case wgpu::TextureFormat::RGBA8UnormSrgb:
	case wgpu::TextureFormat::RGB10A2Unorm:
		return flags | FMTSUPPORT_RENDER_TARGET | FMTSUPPORT_BLENDABLE;
	default:
		return flags;
	}
}

SResourceLayout CDeviceResource::GetLayout() const
{
	SResourceLayout layout = {};
	if (!m_pNativeResource) return layout;
	layout.m_eFlags = m_eFlags;
	if (m_pNativeResource->GetDimension() == D3D11_RESOURCE_DIMENSION_BUFFER)
	{
		const auto& desc = static_cast<WebGPU::CBuffer*>(m_pNativeResource)->desc;
		layout.m_byteCount = desc.ByteWidth;
		layout.m_elementCount = desc.ByteWidth / desc.StructureByteStride;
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
	return eSubResult_Kept; // WebGPU retains submitted resources until their commands complete.
}

SBufferLayout CDeviceBuffer::GetLayout() const
{
	SBufferLayout layout = { m_eNativeFormat };
	if (const auto* buffer = GetBuffer())
	{
		layout.m_elementSize = m_eNativeFormat == DXGI_FORMAT_UNKNOWN ? buffer->desc.StructureByteStride : DeviceFormats::GetStride(m_eNativeFormat);
		if (layout.m_elementSize)
			layout.m_elementCount = buffer->desc.ByteWidth / layout.m_elementSize;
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
	const auto* image = GetBaseTexture();
	if (!image) return result;
	const auto& texture = image->texture;
	result.m_nWidth = texture.GetWidth();
	result.m_nHeight = texture.GetHeight();
	result.m_nDepth = image->GetDimension() == D3D11_RESOURCE_DIMENSION_TEXTURE3D ? texture.GetDepthOrArrayLayers() : 1;
	result.m_nArraySize = image->GetDimension() == D3D11_RESOURCE_DIMENSION_TEXTURE3D ? 1 : texture.GetDepthOrArrayLayers();
	result.m_nMips = texture.GetMipLevelCount();
	result.m_eSrcFormat = result.m_eDstFormat = DeviceFormats::ConvertToTexFormat(image->format);
	result.m_eTT = m_eTT;
	result.m_bIsSRGB = m_bIsSrgb;
	result.m_eFlags = m_eFlags;
	return result;
}

STextureLayout CDeviceTexture::GetLayout(D3DBaseView* view)
{
	STextureLayout result = {};
	if (!view || !view->textureView) return result;
	auto* image = static_cast<WebGPU::CTexture*>(view->resource.get());
	const bool volume = image->GetDimension() == D3D11_RESOURCE_DIMENSION_TEXTURE3D;
	result.m_nWidth = std::max(1u, image->texture.GetWidth() >> view->mip);
	result.m_nHeight = std::max(1u, image->texture.GetHeight() >> view->mip);
	result.m_nDepth = volume ? std::max(1u, image->texture.GetDepthOrArrayLayers() >> view->mip) : 1;
	result.m_nArraySize = view->sliceCount;
	result.m_nMips = view->mipCount;
	result.m_eSrcFormat = result.m_eDstFormat = DeviceFormats::ConvertToTexFormat(image->format);
	result.m_eTT = volume ? eTT_3D : image->cube ? eTT_Cube : eTT_2D;
	result.m_eFlags = image->flags;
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
	const auto pixel = NativeFormat(m_eNativeFormat);
	return SResourceMemoryAlignment::Linear(pixel.SourceBytesPerBlock(), (size.Width + pixel.blockSize - 1) / pixel.blockSize,
		(size.Height + pixel.blockSize - 1) / pixel.blockSize, size.Depth);
}
