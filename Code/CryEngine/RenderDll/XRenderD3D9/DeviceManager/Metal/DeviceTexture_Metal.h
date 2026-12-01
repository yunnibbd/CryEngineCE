// Copyright 2016-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

namespace NCryMetal
{
struct STextureFormat
{
	MTL::PixelFormat format = MTL::PixelFormatInvalid;
	uint32 blockSize = 1;
	uint32 bytesPerBlock = 0;
};

STextureFormat GetTextureFormat(DXGI_FORMAT format);
uint32 GetTextureSlices(const MTL::Texture& texture);
bool UploadTexture(CDeviceCommandListImpl& command, CTexture& texture, uint32 slice, uint32 mip,
	const MTL::Origin& origin, const MTL::Size& size, const void* pData, size_t rowPitch, size_t planePitch);
}
