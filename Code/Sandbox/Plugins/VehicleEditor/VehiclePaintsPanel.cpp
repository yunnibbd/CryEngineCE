// Copyright 2010-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "VehiclePaintsPanel.h"

#include "PathUtils.h"
#include "VehicleData.h"

#include "Material/MaterialManager.h"
#include "QT/Widgets/QVarBlockPropertyTree.h"

#include <QHBoxLayout>
#include <QListWidget>
#include <QPushButton>
#include <QSignalBlocker>
#include <QVBoxLayout>

CVehiclePaintsPanel::CVehiclePaintsPanel(QWidget* pParent)
	: QWidget(pParent)
	, m_pPaintNames(new QListWidget(this))
	, m_pPaintProperties(new QVarBlockPropertyTree(this))
	, m_pAssignMaterialButton(new QPushButton(tr("Assign Material"), this))
{
	auto* pNewButton = new QPushButton(tr("+"), this);
	auto* pRemoveButton = new QPushButton(tr("-"), this);
	pNewButton->setToolTip(tr("Add paint"));
	pRemoveButton->setToolTip(tr("Remove selected paint"));
	m_pPaintNames->setSortingEnabled(true);

	auto* pToolbar = new QHBoxLayout;
	pToolbar->setContentsMargins(0, 0, 0, 0);
	pToolbar->addWidget(pNewButton);
	pToolbar->addWidget(pRemoveButton);
	pToolbar->addWidget(m_pAssignMaterialButton);
	pToolbar->addStretch(1);
	auto* pLayout = new QVBoxLayout(this);
	pLayout->setContentsMargins(2, 2, 2, 2);
	pLayout->addLayout(pToolbar);
	pLayout->addWidget(m_pPaintNames, 1);
	pLayout->addWidget(m_pPaintProperties, 1);

	connect(pNewButton, &QPushButton::clicked, this, &CVehiclePaintsPanel::OnAddNewPaint);
	connect(pRemoveButton, &QPushButton::clicked, this, &CVehiclePaintsPanel::OnRemoveSelectedPaint);
	connect(m_pAssignMaterialButton, &QPushButton::clicked, this, &CVehiclePaintsPanel::OnAssignMaterialToSelectedPaint);
	connect(m_pPaintNames, &QListWidget::currentRowChanged, this, [this](int) { OnPaintNameSelectionChanged(); });
	m_pPaintProperties->SetUpdateCallback([this](IVariable* pVariable)
	{
		if (m_pSelectedPaint && pVariable == GetChildVar(m_pSelectedPaint, "name"))
			OnSelectedPaintNameChanged(pVariable);
	});

	GetIEditor()->GetMaterialManager()->AddListener(this);
	UpdateAssignMaterialButtonState();
}

CVehiclePaintsPanel::~CVehiclePaintsPanel()
{
	GetIEditor()->GetMaterialManager()->RemoveListener(this);
}

void CVehiclePaintsPanel::InitPaints(IVariable* pPaints)
{
	if (!pPaints)
	{
		CryWarning(VALIDATOR_MODULE_EDITOR, VALIDATOR_WARNING, "Could not initialize paints for vehicle");
		return;
	}
	m_pPaints = pPaints;
	RebuildPaintNames();
}

void CVehiclePaintsPanel::Clear()
{
	ClearPaintNames();
	m_pPaints = nullptr;
}

void CVehiclePaintsPanel::RebuildPaintNames()
{
	if (!m_pPaints)
		return;

	ClearPaintNames();
	for (int index = 0; index < m_pPaints->GetNumVariables(); ++index)
	{
		IVariable* pPaint = m_pPaints->GetVariable(index);
		if (IVariable* pPaintName = GetChildVar(pPaint, "name"))
		{
			string paintName;
			pPaintName->Get(paintName);
			AddPaintName(paintName, index);
		}
	}
}

void CVehiclePaintsPanel::CreateNewPaint(const string& paintName)
{
	if (!m_pPaints)
		return;

	IVariablePtr pNewPaint(new CVariableArray());
	pNewPaint->SetName("Paint");
	IVariablePtr pPaintName(new CVariable<string>());
	pPaintName->SetName("name");
	pPaintName->Set(paintName);
	pNewPaint->AddVariable(pPaintName);
	IVariablePtr pPaintMaterial(new CVariable<string>());
	pPaintMaterial->SetName("material");
	pNewPaint->AddVariable(pPaintMaterial);
	m_pPaints->AddVariable(pNewPaint);
	AddPaintName(paintName, m_pPaints->GetNumVariables() - 1);
}

void CVehiclePaintsPanel::OnAddNewPaint()
{
	CreateNewPaint("NewPaint");
}

void CVehiclePaintsPanel::OnRemoveSelectedPaint()
{
	if (!m_pPaints || !IsPaintNameSelected())
		return;
	if (IVariable* pPaint = GetPaintVarByIndex(GetSelectedPaintNameVarIndex()))
	{
		m_pPaints->DeleteVariable(pPaint);
		RebuildPaintNames();
	}
}

void CVehiclePaintsPanel::OnDataBaseItemEvent(IDataBaseItem*, EDataBaseItemEvent event)
{
	if (event == EDB_ITEM_EVENT_SELECTED)
		UpdateAssignMaterialButtonState();
}

void CVehiclePaintsPanel::OnAssignMaterialToSelectedPaint()
{
	if (!m_pSelectedPaint)
		return;
	CMaterial* pMaterial = GetIEditor()->GetMaterialManager()->GetCurrentMaterial();
	IVariable* pMaterialVariable = GetChildVar(m_pSelectedPaint, "material");
	if (!pMaterial || !pMaterialVariable)
		return;
	const string materialName = PathUtil::AbsolutePathToGamePath(pMaterial->GetFilename().GetString());
	pMaterialVariable->Set(materialName);
}

bool CVehiclePaintsPanel::IsPaintNameSelected() const
{
	return m_pPaintNames->currentItem() != nullptr;
}

string CVehiclePaintsPanel::GetSelectedPaintName() const
{
	if (!IsPaintNameSelected())
		return string();
	return m_pPaintNames->currentItem()->text().toUtf8().constData();
}

int CVehiclePaintsPanel::GetSelectedPaintNameVarIndex() const
{
	return IsPaintNameSelected() ? m_pPaintNames->currentItem()->data(Qt::UserRole).toInt() : -1;
}

void CVehiclePaintsPanel::RenameSelectedPaintName(const string& name)
{
	if (!IsPaintNameSelected())
		return;
	QListWidgetItem* pItem = m_pPaintNames->currentItem();
	pItem->setText(QString::fromUtf8(name.c_str()));
	m_pPaintNames->sortItems();
	m_pPaintNames->setCurrentItem(pItem);
}

void CVehiclePaintsPanel::AddPaintName(const string& paintName, int paintVarIndex)
{
	auto* pItem = new QListWidgetItem(QString::fromUtf8(paintName.c_str()), m_pPaintNames);
	pItem->setData(Qt::UserRole, paintVarIndex);
	m_pPaintNames->setCurrentItem(pItem);
}

void CVehiclePaintsPanel::ClearPaintNames()
{
	HidePaintProperties();
	const QSignalBlocker blocker(m_pPaintNames);
	m_pPaintNames->clear();
}

void CVehiclePaintsPanel::OnPaintNameSelectionChanged()
{
	if (!IsPaintNameSelected())
	{
		HidePaintProperties();
		return;
	}
	ShowPaintPropertiesByVarIndex(GetSelectedPaintNameVarIndex());
}

void CVehiclePaintsPanel::HidePaintProperties()
{
	m_pPaintProperties->Clear();
	m_pSelectedPaint = nullptr;
}

void CVehiclePaintsPanel::ShowPaintPropertiesByName(const string& paintName)
{
	ShowPaintProperties(GetPaintVarByName(paintName));
}

void CVehiclePaintsPanel::ShowPaintPropertiesByVarIndex(int paintVarIndex)
{
	ShowPaintProperties(GetPaintVarByIndex(paintVarIndex));
}

void CVehiclePaintsPanel::ShowPaintProperties(IVariable* pPaint)
{
	HidePaintProperties();
	if (!pPaint)
		return;
	CVarBlockPtr pVarBlock(new CVarBlock());
	pVarBlock->AddVariable(pPaint);
	m_pSelectedPaint = pPaint;
	m_pPaintProperties->SetVarBlock(pVarBlock);
	m_pPaintProperties->expandAll();
}

IVariable* CVehiclePaintsPanel::GetPaintVarByName(const string& paintName)
{
	if (!m_pPaints)
		return nullptr;
	for (int index = 0; index < m_pPaints->GetNumVariables(); ++index)
	{
		IVariable* pPaint = m_pPaints->GetVariable(index);
		if (IVariable* pName = GetChildVar(pPaint, "name"))
		{
			string currentName;
			pName->Get(currentName);
			if (paintName.CompareNoCase(currentName) == 0)
				return pPaint;
		}
	}
	return nullptr;
}

IVariable* CVehiclePaintsPanel::GetPaintVarByIndex(int index)
{
	return m_pPaints && index >= 0 && index < m_pPaints->GetNumVariables() ? m_pPaints->GetVariable(index) : nullptr;
}

void CVehiclePaintsPanel::OnSelectedPaintNameChanged(IVariable* pVariable)
{
	if (!pVariable)
		return;
	string name;
	pVariable->Get(name);
	RenameSelectedPaintName(name);
}

void CVehiclePaintsPanel::UpdateAssignMaterialButtonState()
{
	m_pAssignMaterialButton->setEnabled(GetIEditor()->GetMaterialManager()->GetCurrentMaterial() != nullptr);
}
