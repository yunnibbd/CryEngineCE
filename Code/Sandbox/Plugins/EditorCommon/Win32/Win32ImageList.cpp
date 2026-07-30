// Copyright 2016-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "Win32ImageList.h"

bool Win32ImageList::LoadTrueColorBitmapResource(
	HIMAGELIST& imageList, UINT resourceId, int iconWidth, COLORREF maskColor, HINSTANCE resourceInstance)
{
	if (iconWidth <= 0)
		return false;

	if (!resourceInstance)
		resourceInstance = GetModuleHandle(nullptr);

	HBITMAP bitmap = static_cast<HBITMAP>(LoadImage(
		resourceInstance, MAKEINTRESOURCE(resourceId), IMAGE_BITMAP, 0, 0, LR_DEFAULTSIZE | LR_CREATEDIBSECTION));
	if (!bitmap)
		return false;

	BITMAP bitmapInfo = {};
	if (!GetObject(bitmap, sizeof(bitmapInfo), &bitmapInfo) || bitmapInfo.bmWidth <= 0 || bitmapInfo.bmHeight <= 0)
	{
		DeleteObject(bitmap);
		return false;
	}

	const bool createdImageList = imageList == nullptr;
	if (createdImageList)
	{
		const int imageCount = bitmapInfo.bmWidth / iconWidth;
		imageList = ImageList_Create(iconWidth, bitmapInfo.bmHeight, ILC_COLOR32 | ILC_MASK, imageCount, 0);
	}

	const bool loaded = imageList && ImageList_AddMasked(imageList, bitmap, maskColor) != -1;
	DeleteObject(bitmap);

	if (!loaded && createdImageList && imageList)
	{
		ImageList_Destroy(imageList);
		imageList = nullptr;
	}
	return loaded;
}
