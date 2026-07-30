// Copyright 2013-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include <Controls/EditorDialog.h>
#include "MannequinBase.h"
#include "Controls/PropertiesPanel.h"
#include "Objects/EntityScript.h"

class QLineEdit;
class QListWidget;
class QPushButton;

class CMannNewSubADBFilterDialog : public CEditorDialog
{
public:
	enum EContextDialogModes { eContextDialog_New = 0, eContextDialog_Edit, eContextDialog_CloneAndEdit };

	CMannNewSubADBFilterDialog(SMiniSubADB* context, IAnimationDatabase* animDB, const string& parentName,
	                           EContextDialogModes mode, QWidget* pParent = nullptr);
	~CMannNewSubADBFilterDialog() override;
	int DoModal();

private:
	void Accept();
	void EnableControls();
	bool VerifyFilename() const;
	void PopulateControls();
	void PopulateFragIDList();
	void CloneSubADBData(const SMiniSubADB* context);
	void CopySubADBData(const SMiniSubADB* data);
	void SaveNewSubADBFile(const string& filename);
	void MoveSelected(QListWidget* pFrom, QListWidget* pTo);

	const EContextDialogModes m_mode;
	SMiniSubADB*              m_pData;
	SMiniSubADB*              m_pDataCopy;
	IAnimationDatabase*       m_animDB;
	string                    m_parentName;
	QLineEdit*                m_pNameEdit;
	QListWidget*              m_pFragIDList;
	QListWidget*              m_pFragUsedIDList;
	QPushButton*              m_pOkButton;
	CPropertiesPanel          m_tagsPanel;
	TSmartPtr<CVarBlock>      m_tagVars;
	CTagControl               m_tagControls;
};
