// Copyright 2006-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include <Controls/EditorDialog.h>

class COverwriteConfirmDialog : public CEditorDialog
{
public:
	COverwriteConfirmDialog(QWidget* pParent, const char* szMessage, const char* szCaption);

	int DoModal();
};
