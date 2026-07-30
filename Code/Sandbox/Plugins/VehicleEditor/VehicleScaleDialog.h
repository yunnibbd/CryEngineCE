// Copyright 2006-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include <Controls/EditorDialog.h>

class QDoubleSpinBox;

class CVehicleScaleDialog final : public CEditorDialog
{
public:
	explicit CVehicleScaleDialog(QWidget* pParent = nullptr);

	int   DoModal();
	float GetScale() const;

private:
	QDoubleSpinBox* m_pScale;
};
