#pragma once

#include "WebGPUDevice.h"

enum ETEX_Format : uint8_t;

namespace WebGPU
{
struct STextureFormat
{
	enum class EEncoding { Native, Bgrx, Alpha, UNorm16, SNorm16 };
	wgpu::TextureFormat format = wgpu::TextureFormat::Undefined;
	uint32_t blockSize = 1;
	uint32_t bytesPerBlock = 0;
	EEncoding encoding = EEncoding::Native;

	uint32_t SourceBytesPerBlock() const { return encoding == EEncoding::Alpha ? 1 : bytesPerBlock; }
	void EncodeRow(void* dst, const void* src, uint32_t blocks) const;
	void DecodeRow(void* dst, const void* src, uint32_t blocks) const;
};

STextureFormat GetTextureFormat(ETEX_Format format, bool sRGB = false);

}
