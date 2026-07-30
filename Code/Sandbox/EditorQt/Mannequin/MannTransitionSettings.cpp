// Copyright 2013-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "MannTransitionSettings.h"
#include "MannequinDialog.h"

#include <ICryMannequin.h>
#include <CryGame/IGameFramework.h>
#include <ICryMannequinEditor.h>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QVBoxLayout>

CMannTransitionSettingsDlg::CMannTransitionSettingsDlg(const string& windowCaption, FragmentID& fromFragID, FragmentID& toFragID,
	SFragTagState& fromFragTag, SFragTagState& toFragTag, QWidget* pParent)
	: CEditorDialog(QStringLiteral("MannequinTransitionSettings"), pParent)
	, m_IDFrom(fromFragID)
	, m_IDTo(toFragID)
	, m_TagsFrom(fromFragTag)
	, m_TagsTo(toFragTag)
	, m_pFromComboBox(new QComboBox(this))
	, m_pToComboBox(new QComboBox(this))
	, m_tagFromVars(new CVarBlock())
	, m_tagToVars(new CVarBlock())
{
	setWindowTitle(QString::fromLocal8Bit(windowCaption.c_str()));
	m_pFromComboBox->setEditable(false);
	m_pToComboBox->setEditable(false);
	m_pFromComboBox->setInsertPolicy(QComboBox::InsertAlphabetically);
	m_pToComboBox->setInsertPolicy(QComboBox::InsertAlphabetically);

	auto* pFromGroup = new QGroupBox(tr("From"), this);
	auto* pFromLayout = new QVBoxLayout(pFromGroup);
	pFromLayout->addWidget(m_pFromComboBox);
	pFromLayout->addWidget(&m_tagsFromPanel, 1);

	auto* pToGroup = new QGroupBox(tr("To"), this);
	auto* pToLayout = new QVBoxLayout(pToGroup);
	pToLayout->addWidget(m_pToComboBox);
	pToLayout->addWidget(&m_tagsToPanel, 1);

	auto* pPanels = new QHBoxLayout;
	pPanels->addWidget(pFromGroup, 1);
	pPanels->addWidget(pToGroup, 1);
	auto* pButtons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
	auto* pLayout = new QVBoxLayout(this);
	pLayout->addLayout(pPanels, 1);
	pLayout->addWidget(pButtons);

	connect(m_pFromComboBox, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int) { PopulateTagPanels(); });
	connect(m_pToComboBox, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int) { PopulateTagPanels(); });
	connect(pButtons, &QDialogButtonBox::accepted, this, &CMannTransitionSettingsDlg::Accept);
	connect(pButtons, &QDialogButtonBox::rejected, this, &QDialog::reject);

	PopulateControls();
	resize(900, 620);
}

int CMannTransitionSettingsDlg::DoModal()
{
	return exec() == QDialog::Accepted ? IDOK : IDCANCEL;
}

void CMannTransitionSettingsDlg::UpdateFragmentIDs()
{
	CMannequinDialog* pDialog = CMannequinDialog::GetCurrentInstance();
	const SControllerDef* pControllerDef = pDialog->Contexts()->m_controllerDef;
	m_IDFrom = pControllerDef->m_fragmentIDs.Find(m_pFromComboBox->currentText().toLocal8Bit().constData());
	m_IDTo = pControllerDef->m_fragmentIDs.Find(m_pToComboBox->currentText().toLocal8Bit().constData());
}

void CMannTransitionSettingsDlg::PopulateComboBoxes()
{
	CMannequinDialog* pDialog = CMannequinDialog::GetCurrentInstance();
	const SControllerDef* pControllerDef = pDialog->Contexts()->m_controllerDef;
	const ActionScopes scopesFrom = TAG_ID_INVALID != m_IDFrom ? pControllerDef->GetScopeMask(m_IDFrom, m_TagsFrom) : ACTION_SCOPES_NONE;
	const ActionScopes scopesTo = TAG_ID_INVALID != m_IDTo ? pControllerDef->GetScopeMask(m_IDTo, m_TagsTo) : ACTION_SCOPES_NONE;
	const ActionScopes scopes = ((scopesFrom | scopesTo) == ACTION_SCOPES_NONE) ? ACTION_SCOPES_ALL : (scopesFrom | scopesTo);

	m_pFromComboBox->blockSignals(true);
	m_pToComboBox->blockSignals(true);
	m_pFromComboBox->clear();
	m_pToComboBox->clear();
	m_pFromComboBox->addItem(QString());
	m_pToComboBox->addItem(QString());
	for (TagID tag = 0; tag < pControllerDef->m_fragmentIDs.GetNum(); ++tag)
	{
		const QString name = QString::fromLocal8Bit(pControllerDef->m_fragmentIDs.GetTagName(tag));
		if ((pControllerDef->GetScopeMask(tag, m_TagsFrom) & scopes) != ACTION_SCOPES_NONE)
			m_pFromComboBox->addItem(name);
		if ((pControllerDef->GetScopeMask(tag, m_TagsTo) & scopes) != ACTION_SCOPES_NONE)
			m_pToComboBox->addItem(name);
	}
	m_pFromComboBox->model()->sort(0);
	m_pToComboBox->model()->sort(0);
	if (TAG_ID_INVALID != m_IDFrom)
		m_pFromComboBox->setCurrentText(QString::fromLocal8Bit(pControllerDef->m_fragmentIDs.GetTagName(m_IDFrom)));
	if (TAG_ID_INVALID != m_IDTo)
		m_pToComboBox->setCurrentText(QString::fromLocal8Bit(pControllerDef->m_fragmentIDs.GetTagName(m_IDTo)));
	m_pFromComboBox->blockSignals(false);
	m_pToComboBox->blockSignals(false);
}

void CMannTransitionSettingsDlg::PopulateTagPanels()
{
	CMannequinDialog* pDialog = CMannequinDialog::GetCurrentInstance();
	const SControllerDef* pControllerDef = pDialog->Contexts()->m_controllerDef;
	UpdateFragmentIDs();

	m_tagFromVars->DeleteAllVariables();
	m_tagFromControls.Init(m_tagFromVars, pControllerDef->m_tags);
	m_tagFromControls.Set(m_TagsFrom.globalTags);
	if (const CTagDefinition* pTags = m_IDFrom == FRAGMENT_ID_INVALID ? nullptr : pControllerDef->GetFragmentTagDef(m_IDFrom))
	{
		m_tagFromFragControls.Init(m_tagFromVars, *pTags);
		m_tagFromFragControls.Set(m_TagsFrom.fragmentTags);
	}
	m_tagsFromPanel.DeleteVars();
	m_tagsFromPanel.SetVarBlock(m_tagFromVars.get(), nullptr, false);

	m_tagToVars->DeleteAllVariables();
	m_tagToControls.Init(m_tagToVars, pControllerDef->m_tags);
	m_tagToControls.Set(m_TagsTo.globalTags);
	if (const CTagDefinition* pTags = m_IDTo == FRAGMENT_ID_INVALID ? nullptr : pControllerDef->GetFragmentTagDef(m_IDTo))
	{
		m_tagToFragControls.Init(m_tagToVars, *pTags);
		m_tagToFragControls.Set(m_TagsTo.fragmentTags);
	}
	m_tagsToPanel.DeleteVars();
	m_tagsToPanel.SetVarBlock(m_tagToVars.get(), nullptr, false);
}

void CMannTransitionSettingsDlg::PopulateControls()
{
	PopulateComboBoxes();
	PopulateTagPanels();
}

void CMannTransitionSettingsDlg::Accept()
{
	UpdateFragmentIDs();
	m_TagsFrom.globalTags = m_tagFromControls.Get();
	m_TagsFrom.fragmentTags = m_tagFromFragControls.Get();
	m_TagsTo.globalTags = m_tagToControls.Get();
	m_TagsTo.fragmentTags = m_tagToFragControls.Get();
	accept();
}
