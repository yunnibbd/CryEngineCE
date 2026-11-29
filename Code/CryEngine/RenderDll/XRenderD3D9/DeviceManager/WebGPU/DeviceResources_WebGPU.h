#pragma once

#include "WebGPUDevice.h"

enum ETEX_Format : uint8_t;

namespace WebGPU
{
struct STextureFormat
{
	wgpu::TextureFormat format = wgpu::TextureFormat::Undefined;
	uint32_t blockSize = 1;
	uint32_t bytesPerBlock = 0;
};

STextureFormat GetTextureFormat(ETEX_Format format, bool sRGB = false);

class CUploadBuffer
{
public:
	bool Upload(const CDevice& device, wgpu::BufferUsage usage, const void* pData, size_t bytes);
	const wgpu::Buffer& GetBuffer() const { return m_buffer; }

private:
	wgpu::Buffer m_buffer;
	uint64_t m_capacity = 0;
	uint32_t m_generation = 0;
	wgpu::BufferUsage m_usage = wgpu::BufferUsage::None;
};
}
