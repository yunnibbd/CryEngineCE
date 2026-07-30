// Copyright 2005-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "VehicleMovementPanel.h"

#include "VehicleData.h"
#include "VehicleEditorDialog.h"
#include "VehiclePrototype.h"

#include "QT/Widgets/QVarBlockPropertyTree.h"

#include <QVBoxLayout>

CVehicleMovementPanel::CVehicleMovementPanel(CVehicleEditorDialog* pDialog, QWidget* pParent)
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

CVehicleMovementPanel::~CVehicleMovementPanel()
{
	if (m_pTypeVariable)
		m_pTypeVariable->RemoveOnSetCallback(functor(*this, &CVehicleMovementPanel::OnMovementTypeChange));
}

void CVehicleMovementPanel::UpdateVehiclePrototype(CVehiclePrototype* pPrototype)
{
	CRY_ASSERT(pPrototype);
	if (m_pTypeVariable)
		m_pTypeVariable->RemoveOnSetCallback(functor(*this, &CVehicleMovementPanel::OnMovementTypeChange));

	m_pVehicle = pPrototype;
	m_pDisplayBlock = new CVarBlock();

	auto* pTypeVariable = new CVariableEnum<string>();
	pTypeVariable->SetName("Type");
	const XmlNodeRef& definition = CVehicleData::GetXMLDef();
	for (int index = 0; index < definition->getChildCount(); ++index)
	{
		XmlNodeRef node = definition->getChild(index);
		if (strcmp("MovementParams", node->getAttr("name")) != 0)
			continue;
		for (int childIndex = 0; childIndex < node->getChildCount(); ++childIndex)
		{
			const string name = node->getChild(childIndex)->getAttr("name");
			pTypeVariable->AddEnumItem(name, name);
		}
		break;
	}
	m_pTypeVariable = pTypeVariable;
	m_pDisplayBlock->AddVariable(m_pTypeVariable);

	IVariable* pRoot = pPrototype->GetVariable();
	if (IVariable* pMovement = GetChildVar(pRoot, "MovementParams"))
	{
		m_pDisplayBlock->AddVariable(pMovement, "MovementParams");
		if (pMovement->GetNumVariables() > 0)
		{
			const string type = pMovement->GetVariable(0)->GetName();
			pTypeVariable->Set(type);
		}
	}
	if (IVariable* pPhysics = GetChildVar(pRoot, "Physics"))
		m_pDisplayBlock->AddVariable(pPhysics);

	pTypeVariable->AddOnSetCallback(functor(*this, &CVehicleMovementPanel::OnMovementTypeChange));
	RefreshPropertyTree();
}

void CVehicleMovementPanel::OnMovementTypeChange(IVariable* pVariable)
{
	if (!pVariable || !m_pVehicle)
		return;

	const IVariable* pDefaults = CVehicleData::GetDefaultVar();
	IVariable* pMovement = GetChildVar(m_pVehicle->GetVariable(), "MovementParams");
	IVariable* pDefaultParams = GetChildVar(pDefaults, "MovementParams");
	if (!pMovement || !pDefaultParams)
		return;

	string type;
	pVariable->Get(type);
	IVariable* pDefaultType = GetChildVar(pDefaultParams, type);
	if (!pDefaultType)
		return;

	while (pMovement->GetNumVariables() > 0)
		pMovement->DeleteVariable(pMovement->GetVariable(0));
	pMovement->AddVariable(pDefaultType->Clone(true));
	RefreshPropertyTree();
}

void CVehicleMovementPanel::RefreshPropertyTree()
{
	m_pProperties->SetVarBlock(m_pDisplayBlock);
	m_pProperties->expandAll();
}
