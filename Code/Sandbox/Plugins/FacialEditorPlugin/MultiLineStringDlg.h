// Copyright 2016-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include <Controls/EditorDialog.h>
#include <CryString/CryString.h>

class QPlainTextEdit;

class CMultiLineStringDlg : public CEditorDialog
{
public:
	CMultiLineStringDlg(const char* title = nullptr, QWidget* pParent = nullptr);

	void        SetString(const char* text) { m_string = text ? text : ""; }
	const char* GetString() const           { return m_string.c_str(); }
	int         DoModal();

private:
	string          m_title;
	string          m_string;
	QPlainTextEdit* m_pTextEdit;
};
