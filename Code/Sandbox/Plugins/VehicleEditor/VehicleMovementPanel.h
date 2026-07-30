// Copyright 2005-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include "VehicleDialogComponent.h"

#include <Util/Variable.h>
#include <QWidget>

class CVehicleEditorDialog;
class QVarBlockPropertyTree;

class CVehicleMovementPanel final : public QWidget, public IVehicleDialogComponent
{
public:
	CVehicleMovementPanel(CVehicleEditorDialog* pDialog, QWidget* pParent = nullptr);
	~CVehicleMovementPanel() override;

	void UpdateVehiclePrototype(CVehiclePrototype* pPrototype) override;
	void OnPaneClose() override {}

private:
	void OnMovementTypeChange(IVariable* pVariable);
	void RefreshPropertyTree();

	CVehiclePrototype*     m_pVehicle = nullptr;
	CVehicleEditorDialog*  m_pDialog;
	QVarBlockPropertyTree* m_pProperties;
	CVarBlockPtr           m_pDisplayBlock;
	IVariablePtr           m_pTypeVariable;
};
