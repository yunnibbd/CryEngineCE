// Copyright 2005-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "VehiclePartsToolsPanel.h"

#include "VehiclePartsPanel.h"

#include <QCheckBox>
#include <QGroupBox>
#include <QVBoxLayout>

CPartsToolsPanel::CPartsToolsPanel(CVehiclePartsPanel* pPartsPanel, QWidget* pParent)
	: QWidget(pParent)
	, m_pPartsPanel(pPartsPanel)
	, m_pAssetHelpers(new QCheckBox(tr("Asset Helpers"), this))
	, m_pComponents(new QCheckBox(tr("Components"), this))
	, m_pVehicleHelpers(new QCheckBox(tr("Vehicle Helpers"), this))
	, m_pWheels(new QCheckBox(tr("Wheels"), this))
{
	auto* pSeats = new QCheckBox(tr("Seats"), this);
	pSeats->setChecked(true);
	pSeats->setEnabled(false);

	auto* pGroupLayout = new QVBoxLayout;
	pGroupLayout->addWidget(pSeats);
	pGroupLayout->addWidget(m_pComponents);
	pGroupLayout->addWidget(m_pWheels);
	pGroupLayout->addWidget(m_pVehicleHelpers);
	pGroupLayout->addWidget(m_pAssetHelpers);
	pGroupLayout->addStretch(1);
	auto* pDisplayGroup = new QGroupBox(tr("Display"), this);
	pDisplayGroup->setLayout(pGroupLayout);
	auto* pLayout = new QVBoxLayout(this);
	pLayout->addWidget(pDisplayGroup);

	connect(m_pComponents, &QCheckBox::toggled, this, [this](bool checked) { m_pPartsPanel->ShowComps(checked); });
	connect(m_pWheels, &QCheckBox::toggled, this, [this](bool checked) { m_pPartsPanel->ShowWheels(checked); });
	connect(m_pVehicleHelpers, &QCheckBox::toggled, this, [this](bool checked) { m_pPartsPanel->ShowVeedHelpers(checked); });
	connect(m_pAssetHelpers, &QCheckBox::toggled, this, [this](bool checked) { m_pPartsPanel->ShowAssetHelpers(checked); });
}

bool CPartsToolsPanel::ShowsAssetHelpers() const
{
	return m_pAssetHelpers->isChecked();
}

bool CPartsToolsPanel::ShowsComponents() const
{
	return m_pComponents->isChecked();
}

bool CPartsToolsPanel::ShowsVehicleHelpers() const
{
	return m_pVehicleHelpers->isChecked();
}

bool CPartsToolsPanel::ShowsWheels() const
{
	return m_pWheels->isChecked();
}
