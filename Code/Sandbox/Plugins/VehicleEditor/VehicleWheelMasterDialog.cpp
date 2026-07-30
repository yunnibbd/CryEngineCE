// Copyright 2006-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "VehicleWheelMasterDialog.h"

#include "VehicleData.h"
#include "VehiclePart.h"

#include "QT/Widgets/QVarBlockPropertyTree.h"

#include <QCheckBox>
#include <QDialogButtonBox>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QSignalBlocker>
#include <QVBoxLayout>

CWheelMasterDialog::CWheelMasterDialog(QWidget* pParent)
	: CEditorDialog(QStringLiteral("VehicleWheelMaster"), pParent)
	, m_pProperties(new QVarBlockPropertyTree(this))
	, m_pWheelList(new QListWidget(this))
	, m_pToggleAll(new QCheckBox(tr("Toggle all editable fields"), this))
{
	setWindowTitle(tr("Wheel Master"));
	m_pWheelList->setSelectionMode(QAbstractItemView::ExtendedSelection);

	auto* pChecksLayout = new QVBoxLayout;
	pChecksLayout->addWidget(new QLabel(tr("Apply"), this));
	for (int index = 0; index < NumBoxes; ++index)
	{
		m_checkBoxes[index] = new QCheckBox(tr("Field %1").arg(index + 1), this);
		m_checkBoxes[index]->setChecked(index != 0);
		pChecksLayout->addWidget(m_checkBoxes[index]);
		connect(m_checkBoxes[index], &QCheckBox::toggled, this, [this](bool) { ApplyCheckBoxes(); });
	}
	pChecksLayout->addWidget(m_pToggleAll);
	pChecksLayout->addStretch(1);
	m_pToggleAll->setChecked(true);
	connect(m_pToggleAll, &QCheckBox::toggled, this, &CWheelMasterDialog::OnToggleAll);

	auto* pEditorLayout = new QHBoxLayout;
	pEditorLayout->addLayout(pChecksLayout);
	pEditorLayout->addWidget(m_pProperties, 1);
	auto* pEditorGroup = new QGroupBox(tr("Master values"), this);
	pEditorGroup->setLayout(pEditorLayout);

	auto* pApplyButton = new QPushButton(tr("Apply to selected wheels"), this);
	auto* pWheelsLayout = new QVBoxLayout;
	pWheelsLayout->addWidget(m_pWheelList, 1);
	pWheelsLayout->addWidget(pApplyButton);
	auto* pWheelsGroup = new QGroupBox(tr("Wheels"), this);
	pWheelsGroup->setLayout(pWheelsLayout);

	auto* pContentLayout = new QHBoxLayout;
	pContentLayout->addWidget(pEditorGroup, 2);
	pContentLayout->addWidget(pWheelsGroup, 1);
	auto* pButtons = new QDialogButtonBox(QDialogButtonBox::Close, this);
	auto* pLayout = new QVBoxLayout(this);
	pLayout->addLayout(pContentLayout, 1);
	pLayout->addWidget(pButtons);

	connect(pApplyButton, &QPushButton::clicked, this, &CWheelMasterDialog::OnApplyWheels);
	connect(pButtons, &QDialogButtonBox::rejected, this, &QDialog::accept);
	resize(920, 560);
}

int CWheelMasterDialog::DoModal()
{
	PopulateWheelList();
	RefreshPropertyTree();
	return exec() == QDialog::Accepted ? IDOK : IDCANCEL;
}

void CWheelMasterDialog::SetVariable(IVariable* pVariable)
{
	m_pVariable = pVariable ? pVariable->Clone(true) : nullptr;
	if (!m_pVariable || m_pVariable->GetNumVariables() == 0)
		return;

	IVariable* pMaster = m_pVariable->GetVariable(0);
	for (int index = 0; index < NumBoxes; ++index)
	{
		const QSignalBlocker blocker(m_checkBoxes[index]);
		if (index < pMaster->GetNumVariables())
		{
			IVariable* pField = pMaster->GetVariable(index);
			const char* pLabel = pField->GetHumanName();
			m_checkBoxes[index]->setText(QString::fromUtf8(pLabel && pLabel[0] ? pLabel : pField->GetName()));
			m_checkBoxes[index]->setVisible(true);
		}
		else
		{
			m_checkBoxes[index]->setVisible(false);
		}
	}
	ApplyCheckBoxes();
}

void CWheelMasterDialog::ApplyCheckBoxes()
{
	if (!m_pVariable || m_pVariable->GetNumVariables() == 0)
		return;

	IVariable* pMaster = m_pVariable->GetVariable(0);
	for (int index = 0; index < NumBoxes && index < pMaster->GetNumVariables(); ++index)
	{
		IVariable* pField = pMaster->GetVariable(index);
		if (m_checkBoxes[index]->isChecked())
			pField->SetFlags(pField->GetFlags() & ~IVariable::UI_DISABLED);
		else
			pField->SetFlags(pField->GetFlags() | IVariable::UI_DISABLED);
	}
	RefreshPropertyTree();
}

void CWheelMasterDialog::OnApplyWheels()
{
	if (!m_pVariable || m_pVariable->GetNumVariables() == 0)
		return;

	IVariable* pEditMaster = m_pVariable->GetVariable(0);
	for (QListWidgetItem* pItem : m_pWheelList->selectedItems())
	{
		CVehiclePart* pWheel = reinterpret_cast<CVehiclePart*>(pItem->data(Qt::UserRole).value<quintptr>());
		if (!pWheel)
			continue;

		IVariable* pPartVariable = IVeedObject::GetVeedObject(pWheel)->GetVariable();
		IVariable* pWheelVariable = GetChildVar(pPartVariable, "SubPartWheel");
		if (!pWheelVariable)
		{
			CryLog("Warning, SubPartWheel not found!");
			continue;
		}

		for (int index = 0; index < pEditMaster->GetNumVariables() && index < NumBoxes; ++index)
		{
			if (!m_checkBoxes[index]->isChecked())
				continue;
			string value;
			IVariable* pMasterField = pEditMaster->GetVariable(index);
			pMasterField->Get(value);
			const char* pVariableName = pMasterField->GetName();
			if (IVariable* pTarget = GetChildVar(pWheelVariable, pVariableName))
			{
				pTarget->Set(value);
				VeedLog("%s: applying %s [%s]", pWheel->GetName(), pVariableName, value.c_str());
			}
			else
			{
				CryLog("%s: Variable %s not found", pWheel->GetName(), pVariableName);
			}
		}
	}
}

void CWheelMasterDialog::OnToggleAll(bool checked)
{
	for (int index = 1; index < NumBoxes; ++index)
	{
		const QSignalBlocker blocker(m_checkBoxes[index]);
		m_checkBoxes[index]->setChecked(checked);
	}
	ApplyCheckBoxes();
}

void CWheelMasterDialog::PopulateWheelList()
{
	m_pWheelList->clear();
	if (!m_pWheels)
		return;

	for (CVehiclePart* pWheel : *m_pWheels)
	{
		auto* pItem = new QListWidgetItem(QString::fromLocal8Bit(pWheel->GetName()), m_pWheelList);
		pItem->setData(Qt::UserRole, QVariant::fromValue(reinterpret_cast<quintptr>(pWheel)));
	}
	m_pWheelList->sortItems();
}

void CWheelMasterDialog::RefreshPropertyTree()
{
	if (!m_pVariable)
	{
		m_pPropertyBlock = nullptr;
		m_pProperties->Clear();
		return;
	}

	m_pPropertyBlock = new CVarBlock();
	m_pPropertyBlock->AddVariable(m_pVariable);
	m_pProperties->SetVarBlock(m_pPropertyBlock);
	m_pProperties->expandAll();
}
