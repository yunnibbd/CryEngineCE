// Copyright 2012-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "MannDebugOptionsDialog.h"

#include "Controls/PropertiesPanel.h"
#include "MannequinModelViewport.h"
#include <QVBoxLayout>

CMannequinDebugOptionsDialog::CMannequinDebugOptionsDialog(CMannequinModelViewport* pModelViewport, QWidget* pParent)
	: CEditorDialog(QStringLiteral("MannequinDebugOptions"), pParent)
	, m_pPanel(new CPropertiesPanel)
{
	setWindowTitle(tr("Debug Options"));

	m_pPanel->AddVars(pModelViewport->GetVarObject());

	auto* pLayout = new QVBoxLayout(this);
	pLayout->setContentsMargins(8, 8, 8, 8);
	pLayout->addWidget(m_pPanel);

	resize(520, 360);
}

CMannequinDebugOptionsDialog::~CMannequinDebugOptionsDialog()
{
	delete m_pPanel;
}
