// Copyright 2005-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "VehicleFXPanel.h"

#include "VehicleData.h"
#include "VehicleEditorDialog.h"
#include "VehiclePrototype.h"

#include "QT/Widgets/QVarBlockPropertyTree.h"

#include <QVBoxLayout>

CVehicleFXPanel::CVehicleFXPanel(CVehicleEditorDialog* pDialog, QWidget* pParent)
	: QWidget(pParent)
	, m_pDialog(pDialog)
	, m_pProperties(new QVarBlockPropertyTree(this))
{
	CRY_ASSERT(m_pDialog);
	auto* pLayout = new QVBoxLayout(this);
	pLayout->setContentsMargins(0, 0, 0, 0);
	pLayout->addWidget(m_pProperties);
	m_pProperties->SetSelectionCallback([this](IVariable* pVariable) { m_pDialog->OnPropsSelChanged(pVariable); });
}

void CVehicleFXPanel::UpdateVehiclePrototype(CVehiclePrototype* pPrototype)
{
	CRY_ASSERT(pPrototype);
	m_pVehicle = pPrototype;
	m_pDisplayBlock = new CVarBlock();

	if (IVariable* pParticles = GetChildVar(pPrototype->GetVariable(), "Particles"))
	{
		CVehicleData::FillDefaults(pParticles, "Particles");
		for (int index = 0; index < pParticles->GetNumVariables(); ++index)
			m_pDisplayBlock->AddVariable(pParticles->GetVariable(index));
	}

	m_pProperties->SetVarBlock(m_pDisplayBlock);
	m_pProperties->expandAll();
}
