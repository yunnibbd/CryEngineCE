// Copyright 2012-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include <Controls/EditorDialog.h>
#include "MannequinBase.h"
#include "Controls/PropertiesPanel.h"
#include "Objects/EntityScript.h"

struct SScopeContextData;
class QCheckBox;
class QComboBox;
class QDoubleSpinBox;
class QLineEdit;

class CMannNewContextDialog : public CEditorDialog
{
public:
	enum EContextDialogModes { eContextDialog_New = 0, eContextDialog_Edit, eContextDialog_CloneAndEdit };

	CMannNewContextDialog(SScopeContextData* context, EContextDialogModes mode);
	~CMannNewContextDialog() override;
	int DoModal();

private:
	void Accept();
	void BrowseModel();
	void CreateDatabase();
	void PopulateControls();
	void PopulateDatabaseCombo();
	void PopulateControllerDefCombo();
	void CloneScopeContextData(const SScopeContextData* context);
	QDoubleSpinBox* CreateNumberField();

	const EContextDialogModes m_mode;
	SScopeContextData*        m_pData;
	QCheckBox*                m_pStartActive;
	QLineEdit*                m_pName;
	QComboBox*                m_pContext;
	QLineEdit*                m_pFragTags;
	QLineEdit*                m_pModel;
	QComboBox*                m_pDatabase;
	QComboBox*                m_pAttachmentContext;
	QLineEdit*                m_pAttachment;
	QLineEdit*                m_pAttachmentHelper;
	QDoubleSpinBox*           m_pStartPos[3];
	QDoubleSpinBox*           m_pStartRot[3];
	QComboBox*                m_pSlaveControllerDef;
	QComboBox*                m_pSlaveDatabase;
	CPropertiesPanel          m_tagsPanel;
	TSmartPtr<CVarBlock>      m_tagVars;
	CTagControl               m_tagControls;
};
