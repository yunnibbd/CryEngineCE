// Copyright 2006-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include <Controls/EditorDialog.h>
#include <Util/Variable.h>

class QListWidget;
class QVarBlockPropertyTree;

class CVehicleModificationDialog : public CEditorDialog
{
public:
	explicit CVehicleModificationDialog(QWidget* pParent = nullptr);

	int        DoModal();
	void       SetVariable(IVariable* pVariable);
	IVariable* GetVariable() const { return m_pVariable.get(); }

private:
	void       OnSelectionChanged();
	void       OnModificationNew();
	void       OnModificationClone();
	void       OnModificationDelete();
	void       ReloadModificationList();
	void       SelectModification(IVariable* pModification);
	IVariable* GetSelectedVariable() const;

	QListWidget*          m_pModificationList;
	QVarBlockPropertyTree* m_pProperties;
	IVariablePtr           m_pVariable;
	CVarBlockPtr           m_pSelectedBlock;
};
