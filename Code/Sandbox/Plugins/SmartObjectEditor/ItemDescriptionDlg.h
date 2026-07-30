// Copyright 2005-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include <Controls/EditorDialog.h>

class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QTextEdit;

// Shared Qt dialog used by the Smart Object editor and its picker dialogs.
class CItemDescriptionDlg : public CEditorDialog
{
public:
	CItemDescriptionDlg(QWidget* pParent = nullptr, bool bEditName = true,
	                    bool bAllowAnyName = false, bool bLocation = false, bool bTemplate = false);

	int DoModal();

	static bool ValidateItem(const char* item);
	static bool ValidateLocation(string& location);

	string m_sCaption;
	string m_sItemCaption;
	string m_sItemEdit;
	string m_sDescription;
	string m_sLocation;
	string m_sTemplate;

private:
	void LoadValues();
	void StoreValues();
	void UpdateOkState();
	void AcceptValues();

	bool m_bEditName;
	bool m_bAllowAnyName;
	bool m_bLocation;
	bool m_bTemplate;

	QLabel*      m_pItemLabel;
	QLineEdit*   m_pItemEdit;
	QLabel*      m_pLocationLabel;
	QLineEdit*   m_pLocationEdit;
	QLabel*      m_pTemplateLabel;
	QComboBox*   m_pTemplateCombo;
	QTextEdit*   m_pDescriptionEdit;
	QPushButton* m_pOkButton;
};
