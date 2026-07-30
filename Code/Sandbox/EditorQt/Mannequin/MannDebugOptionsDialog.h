// Copyright 2012-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include <Controls/EditorDialog.h>

class CMannequinModelViewport;
class CPropertiesPanel;

class CMannequinDebugOptionsDialog : public CEditorDialog
{
public:
	CMannequinDebugOptionsDialog(CMannequinModelViewport* pModelViewport, QWidget* pParent = nullptr);
	~CMannequinDebugOptionsDialog() override;
	int DoModal() { return exec() == QDialog::Accepted ? IDOK : IDCANCEL; }

private:
	CPropertiesPanel* m_pPanel;
};
