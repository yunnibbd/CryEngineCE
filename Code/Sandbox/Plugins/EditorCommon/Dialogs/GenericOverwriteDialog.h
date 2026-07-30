// Copyright 2009-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include "EditorCommonAPI.h"

#include <Controls/EditorDialog.h>

class QCheckBox;

class EDITOR_COMMON_API CGenericOverwriteDialog : public CEditorDialog
{
public:
	CGenericOverwriteDialog(const char* szTitle, const char* szText, bool multipleFiles = true, QWidget* pParent = nullptr);
	int  DoModal();
	bool IsToAllToggled() const;

private:
	QCheckBox* m_pToAll;
};
