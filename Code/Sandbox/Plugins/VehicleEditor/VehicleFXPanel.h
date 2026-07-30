// Copyright 2005-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include "VehicleDialogComponent.h"

#include <Util/Variable.h>
#include <QWidget>

class CVehicleEditorDialog;
class QVarBlockPropertyTree;

class CVehicleFXPanel final : public QWidget, public IVehicleDialogComponent
{
public:
	CVehicleFXPanel(CVehicleEditorDialog* pDialog, QWidget* pParent = nullptr);
	~CVehicleFXPanel() override = default;

	void UpdateVehiclePrototype(CVehiclePrototype* pPrototype) override;
	void OnPaneClose() override {}

private:
	CVehiclePrototype*     m_pVehicle = nullptr;
	CVehicleEditorDialog*  m_pDialog;
	QVarBlockPropertyTree* m_pProperties;
	CVarBlockPtr           m_pDisplayBlock;
};
