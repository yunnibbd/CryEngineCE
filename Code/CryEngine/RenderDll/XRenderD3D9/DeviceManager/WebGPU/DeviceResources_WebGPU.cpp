#include <CryCore/Platform/platform.h>
#include "DeviceResources_WebGPU.h"

#include <CryRenderer/ITexture.h>
#include <algorithm>
#include <utility>

namespace WebGPU
{
STextureFormat GetTextureFormat(ETEX_Format format, bool sRGB)
{
	using F = wgpu::TextureFormat;
	switch (format)
	{
	case eTF_R8:              return { F::R8Unorm, 1, 1 };
	case eTF_R8S:             return { F::R8Snorm, 1, 1 };
	case eTF_R8G8:            return { F::RG8Unorm, 1, 2 };
	case eTF_R8G8S:           return { F::RG8Snorm, 1, 2 };
	case eTF_R8G8B8A8:        return { sRGB ? F::RGBA8UnormSrgb : F::RGBA8Unorm, 1, 4 };
	case eTF_R8G8B8A8S:       return { F::RGBA8Snorm, 1, 4 };
	case eTF_B8G8R8A8:        return { sRGB ? F::BGRA8UnormSrgb : F::BGRA8Unorm, 1, 4 };
	case eTF_R10G10B10A2:     return { F::RGB10A2Unorm, 1, 4 };
	case eTF_R11G11B10F:      return { F::RG11B10Ufloat, 1, 4 };
	case eTF_R9G9B9E5:        return { F::RGB9E5Ufloat, 1, 4 };
	case eTF_R16F:            return { F::R16Float, 1, 2 };
	case eTF_R16G16F:         return { F::RG16Float, 1, 4 };
	case eTF_R16G16B16A16F:   return { F::RGBA16Float, 1, 8 };
	case eTF_R32F:            return { F::R32Float, 1, 4 };
	case eTF_R32G32F:         return { F::RG32Float, 1, 8 };
	case eTF_R32G32B32A32F:   return { F::RGBA32Float, 1, 16 };
	case eTF_S8:              return { F::Stencil8, 1, 1 };
	case eTF_D16:             return { F::Depth16Unorm, 1, 2 };
	case eTF_D24:             return { F::Depth24Plus, 1, 0 };
	case eTF_D24S8:           return { F::Depth24PlusStencil8, 1, 0 };
	case eTF_D32F:            return { F::Depth32Float, 1, 4 };
	case eTF_D32FS8:          return { F::Depth32FloatStencil8, 1, 0 };
	case eTF_BC1:             return { sRGB ? F::BC1RGBAUnormSrgb : F::BC1RGBAUnorm, 4, 8 };
	case eTF_BC2:             return { sRGB ? F::BC2RGBAUnormSrgb : F::BC2RGBAUnorm, 4, 16 };
	case eTF_BC3:             return { sRGB ? F::BC3RGBAUnormSrgb : F::BC3RGBAUnorm, 4, 16 };
	case eTF_BC4U:            return { F::BC4RUnorm, 4, 8 };
	case eTF_BC4S:            return { F::BC4RSnorm, 4, 8 };
	case eTF_BC5U:            return { F::BC5RGUnorm, 4, 16 };
	case eTF_BC5S:            return { F::BC5RGSnorm, 4, 16 };
	case eTF_BC6UH:           return { F::BC6HRGBUfloat, 4, 16 };
	case eTF_BC6SH:           return { F::BC6HRGBFloat, 4, 16 };
	case eTF_BC7:             return { sRGB ? F::BC7RGBAUnormSrgb : F::BC7RGBAUnorm, 4, 16 };
	default:                  return {};
	}
}

bool CUploadBuffer::Upload(const CDevice& device, wgpu::BufferUsage usage, const void* pData, size_t bytes)
{
	const uint64_t limit = device.GetCapabilities().maxBufferSize;
	if (device.GetState() != CDevice::EState::Ready || !pData || !bytes || bytes % 4 || bytes > limit)
		return false;

	if (!m_buffer || m_capacity < bytes || m_usage != usage || m_generation != device.GetGeneration())
	{
		wgpu::BufferDescriptor desc;
		const uint64_t capacity = bytes + std::min<uint64_t>(bytes / 2, limit - bytes);
		desc.size = std::min<uint64_t>(limit, std::max<uint64_t>(capacity, 256)) & ~uint64_t(3);
		desc.usage = usage | wgpu::BufferUsage::CopyDst;
		auto buffer = device.GetDevice().CreateBuffer(&desc);
		if (!buffer)
			return false;
		m_buffer = std::move(buffer);
		m_capacity = desc.size;
		m_usage = usage;
		m_generation = device.GetGeneration();
	}
	device.GetQueue().WriteBuffer(m_buffer, 0, pData, bytes);
	return true;
}
}
