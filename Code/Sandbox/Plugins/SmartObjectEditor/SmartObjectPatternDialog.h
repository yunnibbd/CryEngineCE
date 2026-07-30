// Copyright 2005-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include <Controls/EditorDialog.h>

class QListWidget;
class QPushButton;

class CSmartObjectPatternDialog : public CEditorDialog
{
public:
	CSmartObjectPatternDialog(QWidget* pParent = nullptr);

	void          SetPattern(const string& pattern) { m_pattern = pattern; }
	const string& GetPattern() const                 { return m_pattern; }
	int           DoModal();

private:
	void ReloadPattern();
	void AddPattern();
	void EditPattern();
	void DeletePattern();
	void StorePattern();
	void UpdateButtons();
	void MarkModified();

	string       m_pattern;
	QListWidget* m_pList;
	QPushButton* m_pEditButton;
	QPushButton* m_pDeleteButton;
	QPushButton* m_pOkButton;
	bool         m_modified;
};
