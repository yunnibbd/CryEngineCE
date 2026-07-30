// Copyright 2013-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "MannTransitionPicker.h"
#include "MannequinDialog.h"

#include <Controls/QuestionDialog.h>

#include <ICryMannequin.h>
#include <CryGame/IGameFramework.h>
#include <ICryMannequinEditor.h>

#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QVBoxLayout>

CMannTransitionPickerDlg::CMannTransitionPickerDlg(FragmentID& fromFragID, FragmentID& toFragID,
	SFragTagState& fromFragTag, SFragTagState& toFragTag, QWidget* pParent)
	: CEditorDialog(QStringLiteral("MannequinTransitionPicker"), pParent)
	, m_IDFrom(fromFragID)
	, m_IDTo(toFragID)
	, m_TagsFrom(fromFragTag)
	, m_TagsTo(toFragTag)
	, m_pFromComboBox(new QComboBox(this))
	, m_pToComboBox(new QComboBox(this))
{
	setWindowTitle(tr("Transition Picker"));

	auto* pForm = new QFormLayout;
	pForm->addRow(tr("From:"), m_pFromComboBox);
	pForm->addRow(tr("To:"), m_pToComboBox);
	auto* pButtons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
	auto* pLayout = new QVBoxLayout;
	pLayout->addLayout(pForm);
	pLayout->addWidget(pButtons);
	setLayout(pLayout);

	connect(pButtons, &QDialogButtonBox::accepted, this, &CMannTransitionPickerDlg::AcceptSelection);
	connect(pButtons, &QDialogButtonBox::rejected, this, &QDialog::reject);
	resize(760, 150);
}

int CMannTransitionPickerDlg::DoModal()
{
	PopulateComboBoxes();
	return exec() == QDialog::Accepted ? IDOK : IDCANCEL;
}

void CMannTransitionPickerDlg::PopulateComboBoxes()
{
	CMannequinDialog* pMannequinDialog = CMannequinDialog::GetCurrentInstance();
	SMannequinContexts* pContexts = pMannequinDialog->Contexts();
	const SControllerDef* pControllerDef = pContexts->m_controllerDef;

	// figure out what scopes we've got available
	ActionScopes scopesFrom = ACTION_SCOPES_NONE;
	ActionScopes scopesTo = ACTION_SCOPES_NONE;
	if (TAG_ID_INVALID != m_IDFrom)
		scopesFrom = pControllerDef->GetScopeMask(m_IDFrom, m_TagsFrom);
	if (TAG_ID_INVALID != m_IDTo)
		scopesTo = pControllerDef->GetScopeMask(m_IDTo, m_TagsTo);

	const ActionScopes scopes = ((scopesFrom | scopesTo) == ACTION_SCOPES_NONE) ? ACTION_SCOPES_ALL : (scopesFrom | scopesTo);

	m_pFromComboBox->clear();
	m_pToComboBox->clear();
	m_pFromComboBox->addItem(QString());
	m_pToComboBox->addItem(QString());

	// populate the combo boxes filtered by the scopes
	const TagID numTags = pControllerDef->m_fragmentIDs.GetNum();
	for (TagID itag = 0; itag < numTags; itag++)
	{
		const bool bValidFromScope = (pControllerDef->GetScopeMask(itag, m_TagsFrom) & scopes) != ACTION_SCOPES_NONE;
		const bool bValidToScope = (pControllerDef->GetScopeMask(itag, m_TagsTo) & scopes) != ACTION_SCOPES_NONE;
		const char* pName = pControllerDef->m_fragmentIDs.GetTagName(itag);

		if (bValidFromScope)
			m_pFromComboBox->addItem(QString::fromLocal8Bit(pName));
		if (bValidToScope)
			m_pToComboBox->addItem(QString::fromLocal8Bit(pName));
	}
	m_pFromComboBox->model()->sort(0);
	m_pToComboBox->model()->sort(0);

	if (TAG_ID_INVALID != m_IDFrom)
	{
		m_pFromComboBox->setCurrentText(QString::fromLocal8Bit(pControllerDef->m_fragmentIDs.GetTagName(m_IDFrom)));
		m_pFromComboBox->setEnabled(false);
	}

	if (TAG_ID_INVALID != m_IDTo)
	{
		m_pToComboBox->setCurrentText(QString::fromLocal8Bit(pControllerDef->m_fragmentIDs.GetTagName(m_IDTo)));
		m_pToComboBox->setEnabled(false);
	}
}

FragmentID CMannTransitionPickerDlg::SelectedFragmentId(const QComboBox* pComboBox) const
{
	CMannequinDialog* pMannequinDialog = CMannequinDialog::GetCurrentInstance();
	const SControllerDef* pControllerDef = pMannequinDialog->Contexts()->m_controllerDef;
	return pControllerDef->m_fragmentIDs.Find(pComboBox->currentText().toLocal8Bit().constData());
}

void CMannTransitionPickerDlg::AcceptSelection()
{
	const FragmentID selectedFrom = SelectedFragmentId(m_pFromComboBox);
	const FragmentID selectedTo = SelectedFragmentId(m_pToComboBox);

	if (selectedTo == TAG_ID_INVALID && selectedFrom == TAG_ID_INVALID)
	{
		CQuestionDialog::SWarning(tr("Validation"), tr("Please choose fragment IDs to preview the transition to and from."));
	}
	else if (selectedFrom == TAG_ID_INVALID)
	{
		CQuestionDialog::SWarning(tr("Validation"), tr("Please choose a fragment ID to preview the transition from."));
	}
	else if (selectedTo == TAG_ID_INVALID)
	{
		CQuestionDialog::SWarning(tr("Validation"), tr("Please choose a fragment ID to preview the transition to."));
	}
	else
	{
		m_IDFrom = selectedFrom;
		m_IDTo = selectedTo;
		accept();
	}
}
