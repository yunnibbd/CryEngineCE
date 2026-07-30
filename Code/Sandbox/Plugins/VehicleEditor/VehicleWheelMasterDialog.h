// Copyright 2006-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include <Controls/EditorDialog.h>
#include <Util/Variable.h>

#include <array>
#include <vector>

class QCheckBox;
class QListWidget;
class QVarBlockPropertyTree;
class CVehiclePart;

class CWheelMasterDialog final : public CEditorDialog
{
public:
	explicit CWheelMasterDialog(QWidget* pParent = nullptr);

	int        DoModal();
	void       SetVariable(IVariable* pVariable);
	IVariable* GetVariable() const { return m_pVariable.get(); }
	void       SetWheels(std::vector<CVehiclePart*>* pWheels) { m_pWheels = pWheels; }

private:
	static constexpr int NumBoxes = 9;

	void ApplyCheckBoxes();
	void OnApplyWheels();
	void OnToggleAll(bool checked);
	void PopulateWheelList();
	void RefreshPropertyTree();

	QVarBlockPropertyTree*       m_pProperties;
	QListWidget*                 m_pWheelList;
	QCheckBox*                   m_pToggleAll;
	std::array<QCheckBox*, NumBoxes> m_checkBoxes;
	IVariablePtr                 m_pVariable;
	CVarBlockPtr                 m_pPropertyBlock;
	std::vector<CVehiclePart*>*  m_pWheels = nullptr;
};
