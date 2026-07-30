// Copyright 2006-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include "EditorCommonAPI.h"

#include <Controls/EditorDialog.h>
#include <CryString/CryString.h>

class QLineEdit;

class EDITOR_COMMON_API CSourceControlDescDlg : public CEditorDialog
{
public:
	CSourceControlDescDlg(QWidget* pParent = nullptr);
	int DoModal();

	string m_sDesc;

private:
	void AcceptDescription();
	QLineEdit* m_pDescription;
};
