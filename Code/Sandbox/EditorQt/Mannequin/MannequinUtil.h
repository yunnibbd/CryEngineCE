// Copyright 2017-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include <ICryMannequin.h>

#include <QByteArray>
#include <QMimeData>

namespace MannequinDragDropHelpers
{
	inline constexpr const char* AnimationMimeType = "application/x-cryengine-mannequin-animation";
	inline constexpr const char* FragmentMimeType = "application/x-cryengine-mannequin-fragment";
	inline constexpr const char* InternalNodeMimeType = "application/x-cryengine-mannequin-node-records";

	struct SFragmentData
	{
		FragmentID    fragID;
		SFragTagState tagState;
		uint32        option;
	};

	inline QByteArray GetPayload(const QMimeData* pData, const char* mimeType, const char* legacyWindowsFormat = nullptr)
	{
		if (!pData)
			return {};
		if (pData->hasFormat(mimeType))
			return pData->data(mimeType);

		// Qt exposes native Windows clipboard formats through an
		// application/x-qt-windows-mime entry. Keep accepting those while
		// external animation browsers are migrated to the native Qt MIME type.
		if (legacyWindowsFormat)
		{
			const QString legacyName = QString::fromLatin1(legacyWindowsFormat);
			for (const QString& format : pData->formats())
			{
				if (format.contains(legacyName, Qt::CaseInsensitive))
					return pData->data(format);
			}
		}
		return {};
	}

	inline QByteArray GetAnimationPayload(const QMimeData* pData)
	{
		return GetPayload(pData, AnimationMimeType, "AnimationBrowserCopy");
	}

	inline QByteArray GetFragmentPayload(const QMimeData* pData)
	{
		return GetPayload(pData, FragmentMimeType, "PreviewFragmentProperties");
	}
}
