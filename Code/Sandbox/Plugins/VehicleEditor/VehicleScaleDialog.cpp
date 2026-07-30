// Copyright 2006-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "VehicleScaleDialog.h"

#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QLabel>
#include <QVBoxLayout>

CVehicleScaleDialog::CVehicleScaleDialog(QWidget* pParent)
	: CEditorDialog(QStringLiteral("VehicleScaleHelpers"), pParent)
	, m_pScale(new QDoubleSpinBox(this))
{
	setWindowTitle(tr("Update Vehicle Scale"));
	m_pScale->setDecimals(6);
	m_pScale->setRange(-1000000.0, 1000000.0);
	m_pScale->setValue(1.0);
	m_pScale->selectAll();

	auto* pForm = new QFormLayout;
	pForm->addRow(tr("Scale"), m_pScale);
	auto* pNote = new QLabel(tr("Note: This affects all vehicle helpers, parts and components. "
	                              "It is normally only needed when adapting them to a rescaled model."), this);
	pNote->setWordWrap(true);
	auto* pButtons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
	auto* pLayout = new QVBoxLayout(this);
	pLayout->addLayout(pForm);
	pLayout->addWidget(pNote);
	pLayout->addWidget(pButtons);

	connect(pButtons, &QDialogButtonBox::accepted, this, &QDialog::accept);
	connect(pButtons, &QDialogButtonBox::rejected, this, &QDialog::reject);
	setMinimumWidth(420);
}

int CVehicleScaleDialog::DoModal()
{
	m_pScale->setFocus();
	m_pScale->selectAll();
	return exec() == QDialog::Accepted ? IDOK : IDCANCEL;
}

float CVehicleScaleDialog::GetScale() const
{
	return static_cast<float>(m_pScale->value());
}
