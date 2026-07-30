// Copyright 2005-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "stdafx.h"
#include "PropertyCtrlExt.h"

#include "Objects/EntityObject.h"
#include "Objects/ObjectManager.h"
#include "Objects/SelectionGroup.h"
#include "VehicleData.h"
#include "VehicleXMLHelper.h"

#include <QAction>
#include <QMenu>

CPropertyCtrlExt::CPropertyCtrlExt(QWidget* pParent)
	: QVarBlockPropertyTree(pParent)
	, m_pVehicleVar(nullptr)
{
	setContextMenuPolicy(Qt::CustomContextMenu);
	connect(this, &QWidget::customContextMenuRequested, this, &CPropertyCtrlExt::OnContextMenu);
	QVarBlockPropertyTree::SetUpdateCallback([this](IVariable* pVariable) { OnItemChange(pVariable); });
}

void CPropertyCtrlExt::SetVarBlock(CVarBlock* pVarBlock)
{
	m_pCurrentVarBlock = pVarBlock;
	QVarBlockPropertyTree::SetVarBlock(pVarBlock);
}

void CPropertyCtrlExt::Reload()
{
	QVarBlockPropertyTree::SetVarBlock(m_pCurrentVarBlock);
}

void CPropertyCtrlExt::SetUpdateCallback(std::function<void(IVariable*)> callback)
{
	m_updateCallback = std::move(callback);
}

void CPropertyCtrlExt::OnContextMenu(const QPoint& point)
{
	IVariable* pVariable = GetSelectedVariable();
	if (!pVariable)
		return;
	IVariable* pParentVariable = GetParentVariable(pVariable);

	QMenu menu(this);
	QAction* pAddArrayElement = nullptr;
	QAction* pRemoveArrayElement = nullptr;
	QAction* pGetEffect = nullptr;
	QAction* pRemoveOptionalVariable = nullptr;

	if (pVariable->GetDataType() == IVariable::DT_EXTARRAY && pVariable->GetUserData())
	{
		const char* pElementName = static_cast<IVariable*>(pVariable->GetUserData())->GetName();
		pAddArrayElement = menu.addAction(tr("Add '%1'").arg(QString::fromUtf8(pElementName)));
	}
	else if (pParentVariable && pParentVariable->GetDataType() == IVariable::DT_EXTARRAY)
	{
		pRemoveArrayElement = menu.addAction(tr("Delete '%1'").arg(QString::fromUtf8(pVariable->GetName())));
	}
	else if (stricmp(pVariable->GetName(), "effect") == 0)
	{
		pGetEffect = menu.addAction(tr("Get effect from selection"));
	}

	std::vector<XmlNodeRef> childDefinitions;
	const XmlNodeRef nodeDefinition = VehicleXml::GetXmlNodeDefinitionByVariable(CVehicleData::GetXMLDef(), m_pVehicleVar, pVariable);
	if (nodeDefinition)
	{
		if (VehicleXml::IsOptionalNode(nodeDefinition) && !VehicleXml::IsArrayElementNode(nodeDefinition, pVariable->GetName()))
			pRemoveOptionalVariable = menu.addAction(tr("Delete '%1'").arg(QString::fromUtf8(pVariable->GetName())));

		if (pVariable->GetDataType() != IVariable::DT_EXTARRAY)
		{
			VehicleXml::GetXmlNodeChildDefinitionsByVariable(CVehicleData::GetXMLDef(), m_pVehicleVar, pVariable, childDefinitions);
			for (int index = 0; index < childDefinitions.size(); ++index)
			{
				const XmlNodeRef& childDefinition = childDefinitions[index];
				if (!VehicleXml::IsOptionalNode(childDefinition) || VehicleXml::IsDeprecatedNode(childDefinition))
					continue;
				const string propertyName = VehicleXml::GetNodeName(childDefinition);
				if (GetChildVar(pVariable, propertyName))
					continue;
				QAction* pAction = menu.addAction(tr("Add '%1'").arg(QString::fromUtf8(propertyName.c_str())));
				pAction->setData(index);
			}
		}
	}

	if (menu.isEmpty())
		return;
	QAction* pSelectedAction = menu.exec(viewport()->mapToGlobal(point));
	if (!pSelectedAction)
		return;
	if (pSelectedAction == pAddArrayElement)
		OnAddChild(pVariable);
	else if (pSelectedAction == pRemoveArrayElement || pSelectedAction == pRemoveOptionalVariable)
		OnDeleteChild(pVariable);
	else if (pSelectedAction == pGetEffect)
		OnGetEffect(pVariable);
	else if (pSelectedAction->data().isValid())
	{
		const int index = pSelectedAction->data().toInt();
		if (index >= 0 && index < childDefinitions.size())
		{
			const XmlNodeRef& node = childDefinitions[index];
			IVariablePtr pChildVariable = VehicleXml::CreateDefaultVar(CVehicleData::GetXMLDef(), node, VehicleXml::GetNodeName(node));
			if (pChildVariable)
			{
				pVariable->AddVariable(pChildVariable);
				Reload();
			}
		}
	}
}

void CPropertyCtrlExt::OnAddChild(IVariable* pVariable)
{
	if (!pVariable || !pVariable->GetUserData())
		return;
	IVariable* pClone = static_cast<IVariable*>(pVariable->GetUserData())->Clone(true);
	pVariable->AddVariable(pClone);
	Reload();
}

void CPropertyCtrlExt::OnDeleteChild(IVariable* pVariable)
{
	if (!pVariable)
		return;
	if (IVariable* pParentVariable = GetParentVariable(pVariable))
	{
		pParentVariable->DeleteVariable(pVariable);
		Reload();
	}
}

void CPropertyCtrlExt::OnItemChange(IVariable* pVariable)
{
	if (pVariable && stricmp(pVariable->GetName(), "class") == 0)
	{
		IVariable* pParentVariable = GetParentVariable(pVariable);
		if (pParentVariable)
		{
			string className;
			pVariable->Get(className);
			if (IVarEnumList* pEnumList = pVariable->GetEnumList())
			{
				std::vector<IVariable*> variablesToRemove;
				for (uint index = 0; const char* pEnumName = pEnumList->GetItemName(index); ++index)
				{
					if (IVariable* pSubVariable = GetChildVar(pParentVariable, pEnumName))
						variablesToRemove.push_back(pSubVariable);
				}
				for (IVariable* pSubVariable : variablesToRemove)
					pParentVariable->DeleteVariable(pSubVariable);

				if (IVariable* pSubProperties = CreateDefaultVar(className, true))
					pParentVariable->AddVariable(pSubProperties);
				Reload();
			}
		}
	}

	if (m_updateCallback)
		m_updateCallback(pVariable);
}

void CPropertyCtrlExt::OnGetEffect(IVariable* pVariable)
{
	if (!pVariable)
		return;
	const CSelectionGroup* pSelection = GetIEditor()->GetObjectManager()->GetSelection();
	for (int index = 0; index < pSelection->GetCount(); ++index)
	{
		CEntityObject* pEntity = dynamic_cast<CEntityObject*>(pSelection->GetObject(index));
		if (!pEntity || !pEntity->GetProperties())
			continue;
		if (IVariable* pEffectVariable = pEntity->GetProperties()->FindVariable("ParticleEffect"))
		{
			string effect;
			pEffectVariable->Get(effect);
			pVariable->Set(effect);
			break;
		}
	}
}
