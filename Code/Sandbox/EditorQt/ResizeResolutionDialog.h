// Copyright 2007-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include <CryCore/Platform/platform.h>

#include <QDialog>

class QComboBox;

class CResizeResolutionDialog : public QDialog
{
public:
	explicit CResizeResolutionDialog(QWidget* pParent = nullptr);

	void   SetSize(uint32 size);
	uint32 GetSize() const;

private:
	void SelectInitialSize();

	QComboBox* m_pResolution;
	uint32     m_initialSize;
};
