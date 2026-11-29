#include <CryCore/Platform/platform.h>
#include "DeviceResources_WebGPU.h"

#include <CryRenderer/ITexture.h>
#include <CryMath/Cry_Math.h>
#include <algorithm>

namespace WebGPU
{
void STextureFormat::EncodeRow(void* dst, const void* src, uint32_t blocks) const
{
	if (encoding == EEncoding::Alpha)
	{
		auto* out = static_cast<uint32_t*>(dst);
		for (uint32_t i = 0; i < blocks; ++i)
			out[i] = uint32_t(static_cast<const uint8_t*>(src)[i]) << 24;
	}
	else if (encoding == EEncoding::UNorm16 || encoding == EEncoding::SNorm16)
	{
		const uint32_t count = blocks * bytesPerBlock / sizeof(uint16_t);
		auto* out = static_cast<CryHalf*>(dst);
		for (uint32_t i = 0; i < count; ++i)
		{
			const float value = encoding == EEncoding::UNorm16 ? static_cast<const uint16_t*>(src)[i] / 65535.f
				: std::max(-1.f, static_cast<const int16_t*>(src)[i] / 32767.f);
			out[i] = CryConvertFloatToHalf(value);
		}
	}
	else
	{
		memcpy(dst, src, size_t(blocks) * bytesPerBlock);
		if (encoding == EEncoding::Bgrx)
			for (uint32_t i = 0; i < blocks; ++i)
				static_cast<uint8_t*>(dst)[i * 4 + 3] = 255;
	}
}

void STextureFormat::DecodeRow(void* dst, const void* src, uint32_t blocks) const
{
	if (encoding == EEncoding::Alpha)
	{
		for (uint32_t i = 0; i < blocks; ++i)
			static_cast<uint8_t*>(dst)[i] = static_cast<const uint8_t*>(src)[i * 4 + 3];
	}
	else if (encoding == EEncoding::UNorm16 || encoding == EEncoding::SNorm16)
	{
		const uint32_t count = blocks * bytesPerBlock / sizeof(uint16_t);
		for (uint32_t i = 0; i < count; ++i)
		{
			const float value = CryConvertHalfToFloat(static_cast<const CryHalf*>(src)[i]);
			if (encoding == EEncoding::UNorm16)
				static_cast<uint16_t*>(dst)[i] = uint16_t(std::clamp(value, 0.f, 1.f) * 65535.f + 0.5f);
			else
				static_cast<int16_t*>(dst)[i] = int16_t(std::round(std::clamp(value, -1.f, 1.f) * 32767.f));
		}
	}
	else
		memcpy(dst, src, size_t(blocks) * bytesPerBlock);
}

STextureFormat GetTextureFormat(ETEX_Format format, bool sRGB)
{
	using F = wgpu::TextureFormat;
	using E = STextureFormat::EEncoding;
	auto norm16 = [](F native, F fallback, uint32_t bytes, E encoding) -> STextureFormat
	{
		const auto& device = CDevice::GetInstance().GetDevice();
		if (device && device.HasFeature(wgpu::FeatureName::TextureFormatsTier1))
			return { native, 1, bytes };
		return { fallback, 1, bytes, encoding };
	};
	switch (format)
	{
	case eTF_A8:              return { F::RGBA8Unorm, 1, 4, E::Alpha };
	case eTF_R8:              return { F::R8Unorm, 1, 1 };
	case eTF_R8S:             return { F::R8Snorm, 1, 1 };
	case eTF_R8G8:            return { F::RG8Unorm, 1, 2 };
	case eTF_R8G8S:           return { F::RG8Snorm, 1, 2 };
	case eTF_R8G8B8A8:        return { sRGB ? F::RGBA8UnormSrgb : F::RGBA8Unorm, 1, 4 };
	case eTF_R8G8B8A8S:       return { F::RGBA8Snorm, 1, 4 };
	case eTF_B8G8R8X8:        return { sRGB ? F::BGRA8UnormSrgb : F::BGRA8Unorm, 1, 4, E::Bgrx };
	case eTF_B8G8R8A8:        return { sRGB ? F::BGRA8UnormSrgb : F::BGRA8Unorm, 1, 4 };
	case eTF_R10G10B10A2:     return { F::RGB10A2Unorm, 1, 4 };
	case eTF_R11G11B10F:      return { F::RG11B10Ufloat, 1, 4 };
	case eTF_R9G9B9E5:        return { F::RGB9E5Ufloat, 1, 4 };
	case eTF_R16:             return norm16(F::R16Unorm, F::R16Float, 2, E::UNorm16);
	case eTF_R16S:            return norm16(F::R16Snorm, F::R16Float, 2, E::SNorm16);
	case eTF_R16G16:          return norm16(F::RG16Unorm, F::RG16Float, 4, E::UNorm16);
	case eTF_R16G16S:         return norm16(F::RG16Snorm, F::RG16Float, 4, E::SNorm16);
	case eTF_R16G16B16A16:    return norm16(F::RGBA16Unorm, F::RGBA16Float, 8, E::UNorm16);
	case eTF_R16G16B16A16S:   return norm16(F::RGBA16Snorm, F::RGBA16Float, 8, E::SNorm16);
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

}
