// Copyright 2010-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include "EditorCommonAPI.h"

#include <Controls/EditorDialog.h>
#include <CryString/CryString.h>

class QTextEdit;

class EDITOR_COMMON_API CSourceControlAddDlg : public CEditorDialog
{
public:
	enum ESCDialogResult
	{
		ADD_AND_SUBMIT,
		ADD_ONLY,
		NO_OP,
	};

	CSourceControlAddDlg(const string& filename, QWidget* pParent = nullptr);

	int             DoModal();
	ESCDialogResult GetResult() const { return m_result; }

	string m_sDesc;

private:
	void AddAndSubmit();
	void AddOnly();

	string         m_filename;
	QTextEdit*     m_pDescription;
	ESCDialogResult m_result;
};
