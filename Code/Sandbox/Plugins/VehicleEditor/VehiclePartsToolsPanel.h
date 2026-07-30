// Copyright 2005-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include <QWidget>

class QCheckBox;
class CVehiclePartsPanel;

class CPartsToolsPanel final : public QWidget
{
public:
	explicit CPartsToolsPanel(CVehiclePartsPanel* pPartsPanel, QWidget* pParent = nullptr);

	bool ShowsAssetHelpers() const;
	bool ShowsComponents() const;
	bool ShowsVehicleHelpers() const;
	bool ShowsWheels() const;

private:
	CVehiclePartsPanel* m_pPartsPanel;
	QCheckBox*          m_pAssetHelpers;
	QCheckBox*          m_pComponents;
	QCheckBox*          m_pVehicleHelpers;
	QCheckBox*          m_pWheels;
};
