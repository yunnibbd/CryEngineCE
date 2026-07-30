// Copyright 2006-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "VehicleModificationDialog.h"

#include "QT/Widgets/QVarBlockPropertyTree.h"

#include <QDialogButtonBox>
#include <QHBoxLayout>
#include <QListWidget>
#include <QPushButton>
#include <QVBoxLayout>

CVehicleModificationDialog::CVehicleModificationDialog(QWidget* pParent)
	: CEditorDialog(QStringLiteral("VehicleModifications"), pParent)
	, m_pModificationList(new QListWidget(this))
	, m_pProperties(new QVarBlockPropertyTree(this))
{
	setWindowTitle(tr("Vehicle Modifications"));
	auto* pNewButton = new QPushButton(tr("Add New"), this);
	auto* pCloneButton = new QPushButton(tr("Clone"), this);
	auto* pDeleteButton = new QPushButton(tr("Delete"), this);
	auto* pLeftLayout = new QVBoxLayout;
	pLeftLayout->addWidget(m_pModificationList, 1);
	pLeftLayout->addWidget(pNewButton);
	pLeftLayout->addWidget(pCloneButton);
	pLeftLayout->addWidget(pDeleteButton);
	pLeftLayout->addStretch(1);

	auto* pContentLayout = new QHBoxLayout;
	pContentLayout->addLayout(pLeftLayout);
	pContentLayout->addWidget(m_pProperties, 1);
	auto* pButtons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, this);
	auto* pLayout = new QVBoxLayout(this);
	pLayout->addLayout(pContentLayout, 1);
	pLayout->addWidget(pButtons);

	connect(m_pModificationList, &QListWidget::currentRowChanged, this, &CVehicleModificationDialog::OnSelectionChanged);
	connect(pNewButton, &QPushButton::clicked, this, &CVehicleModificationDialog::OnModificationNew);
	connect(pCloneButton, &QPushButton::clicked, this, &CVehicleModificationDialog::OnModificationClone);
	connect(pDeleteButton, &QPushButton::clicked, this, &CVehicleModificationDialog::OnModificationDelete);
	connect(pButtons, &QDialogButtonBox::accepted, this, &QDialog::accept);
	connect(pButtons, &QDialogButtonBox::rejected, this, &QDialog::reject);
	m_pProperties->SetUpdateCallback([this](IVariable* pVariable)
	{
		if (!pVariable || strcmp(pVariable->GetName(), "name") != 0 || !m_pModificationList->currentItem())
			return;
		string name;
		pVariable->Get(name);
		m_pModificationList->currentItem()->setText(QString::fromLocal8Bit(name.c_str()));
	});
	resize(900, 520);
}

int CVehicleModificationDialog::DoModal()
{
	return exec() == QDialog::Accepted ? IDOK : IDCANCEL;
}

void CVehicleModificationDialog::SetVariable(IVariable* pVariable)
{
	if (pVariable)
		m_pVariable = pVariable->Clone(true);
	else
	{
		m_pVariable = new CVariableArray();
		m_pVariable->SetName("Modifications");
	}
	ReloadModificationList();
}

void CVehicleModificationDialog::OnSelectionChanged()
{
	IVariable* pModification = GetSelectedVariable();
	if (!pModification)
	{
		m_pSelectedBlock = nullptr;
		m_pProperties->Clear();
		return;
	}

	if (IVariable* pElements = GetChildVar(pModification, "Elems"))
	{
		for (int index = 0; index < pElements->GetNumVariables(); ++index)
		{
			if (IVariable* pId = GetChildVar(pElements->GetVariable(index), "idRef"))
				pId->SetFlags(pId->GetFlags() | IVariable::UI_DISABLED);
		}
	}

	m_pSelectedBlock = new CVarBlock();
	m_pSelectedBlock->AddVariable(pModification);
	m_pProperties->SetVarBlock(m_pSelectedBlock);
	m_pProperties->expandAll();
}

void CVehicleModificationDialog::OnModificationNew()
{
	if (!m_pVariable)
		return;
	IVariable* pModification = new CVariableArray();
	pModification->SetName("Modification");
	IVariable* pName = new CVariable<string>();
	pName->SetName("name");
	pName->Set("new modification");
	pModification->AddVariable(pName);
	m_pVariable->AddVariable(pModification);
	ReloadModificationList();
	SelectModification(pModification);
}

void CVehicleModificationDialog::OnModificationClone()
{
	IVariable* pModification = GetSelectedVariable();
	if (!pModification || !m_pVariable)
		return;
	IVariable* pClone = pModification->Clone(true);
	m_pVariable->AddVariable(pClone);
	ReloadModificationList();
	SelectModification(pClone);
}

void CVehicleModificationDialog::OnModificationDelete()
{
	const int row = m_pModificationList->currentRow();
	IVariable* pModification = GetSelectedVariable();
	if (!pModification || !m_pVariable)
		return;
	m_pVariable->DeleteVariable(pModification);
	ReloadModificationList();
	if (m_pModificationList->count() > 0)
		m_pModificationList->setCurrentRow(std::max(0, row - 1));
	else
		OnSelectionChanged();
}

void CVehicleModificationDialog::ReloadModificationList()
{
	m_pSelectedBlock = nullptr;
	m_pProperties->Clear();
	m_pModificationList->clear();
	if (!m_pVariable)
		return;
	for (int index = 0; index < m_pVariable->GetNumVariables(); ++index)
	{
		IVariable* pModification = m_pVariable->GetVariable(index);
		IVariable* pName = GetChildVar(pModification, "name");
		if (!pName)
			continue;
		string name;
		pName->Get(name);
		auto* pItem = new QListWidgetItem(QString::fromLocal8Bit(name.c_str()), m_pModificationList);
		pItem->setData(Qt::UserRole, QVariant::fromValue(reinterpret_cast<quintptr>(pModification)));
	}
}

void CVehicleModificationDialog::SelectModification(IVariable* pModification)
{
	for (int row = 0; row < m_pModificationList->count(); ++row)
	{
		QListWidgetItem* pItem = m_pModificationList->item(row);
		if (reinterpret_cast<IVariable*>(pItem->data(Qt::UserRole).value<quintptr>()) == pModification)
		{
			m_pModificationList->setCurrentRow(row);
			return;
		}
	}
}

IVariable* CVehicleModificationDialog::GetSelectedVariable() const
{
	QListWidgetItem* pItem = m_pModificationList->currentItem();
	return pItem ? reinterpret_cast<IVariable*>(pItem->data(Qt::UserRole).value<quintptr>()) : nullptr;
}
