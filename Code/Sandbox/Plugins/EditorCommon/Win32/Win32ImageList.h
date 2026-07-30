// Copyright 2016-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include "EditorCommonAPI.h"

#include <qt_windows.h>
#include <CommCtrl.h>

namespace Win32ImageList
{
EDITOR_COMMON_API bool LoadTrueColorBitmapResource(
	HIMAGELIST& imageList, UINT resourceId, int iconWidth, COLORREF maskColor, HINSTANCE resourceInstance = nullptr);

// Keeps ownership with legacy image-list wrappers while the controls that use
// them are being migrated. The underlying loader itself is MFC-independent.
template<typename TImageList>
bool LoadTrueColorBitmapResource(
	TImageList& imageList, UINT resourceId, int iconWidth, COLORREF maskColor, HINSTANCE resourceInstance = nullptr)
{
	HIMAGELIST handle = imageList.GetSafeHandle();
	if (!LoadTrueColorBitmapResource(handle, resourceId, iconWidth, maskColor, resourceInstance))
		return false;

	if (!imageList.GetSafeHandle())
		imageList.Attach(handle);
	return true;
}
}
