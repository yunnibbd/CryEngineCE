// Copyright 2005-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"

#include "SmartObjectActionDialog.h"
#include "SmartObjectEditorBridge.h"

#include <CryAISystem/IAIAction.h>
#include <CryAISystem/IAgent.h>
#include <CryAISystem/IAISystem.h>

CSmartObjectActionDialog::CSmartObjectActionDialog(QWidget* pParent)
	: CSmartObjectListDialog(QStringLiteral("SmartObjectActions"), tr("AI Actions"), tr("&Choose AI Action:"), pParent)
{
	SetButtonsEnabled(true, true, false, true);
	OnRefreshBtn();
}

void CSmartObjectActionDialog::OnNewBtn()
{
	if (!CreateAndOpenSmartObjectAction(m_soAction))
		return;

	accept();
}

void CSmartObjectActionDialog::OnEditBtn()
{
	OpenSmartObjectAction(m_soAction.c_str());
}

void CSmartObjectActionDialog::OnRefreshBtn()
{
	const string selectedAction = m_soAction;
	ClearItems();
	AddItem(QString());

	std::vector<string> actions;
	GetSmartObjectActions(actions);
	for (const string& action : actions)
		AddItem(QString::fromLocal8Bit(action.c_str()));

	SelectItem(QString::fromLocal8Bit(selectedAction.c_str()));
}

void CSmartObjectActionDialog::OnSelectionChanged()
{
	MarkSelectionChanged();
	SetOkEnabled(HasSelection());
	if (HasSelection())
		m_soAction = SelectedText().toLocal8Bit().constData();
}

void CSmartObjectActionDialog::GetSmartObjectActions(std::vector<string>& values) const
{
	values.clear();
	if (!gEnv->pAISystem)
		return;

	IAIActionManager* pActionManager = gEnv->pAISystem->GetAIActionManager();
	CRY_ASSERT(pActionManager);
	if (!pActionManager)
		return;

	for (int index = 0; IAIAction* pAction = pActionManager->GetAIAction(index); ++index)
	{
		if (const char* szName = pAction->GetName())
			values.emplace_back(szName);
	}
}
