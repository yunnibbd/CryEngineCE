// Copyright 2011-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "SequencerKeyPropertiesDlg.h"

#include "IEditorImpl.h"
#include "QT/Widgets/QVarBlockPropertyTree.h"

#include <QDoubleSpinBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QVBoxLayout>

void CSequencerKeyUIControls::OnInternalVariableChange(IVariable* pVar)
{
	SelectedKeys keys;
	CSequencerUtils::GetSelectedKeys(m_pKeyPropertiesDlg->GetSequence(), keys);
	OnUIChange(pVar, keys);
}

void CSequencerKeyUIControls::RefreshSequencerKeys()
{
	GetIEditorImpl()->Notify(eNotify_OnUpdateSequencerKeys);
}

CSequencerTrackPropsDlg::CSequencerTrackPropsDlg(QWidget* pParent)
	: QWidget(pParent)
{
	auto* pLayout = new QHBoxLayout(this);
	pLayout->setContentsMargins(4, 4, 4, 4);
	pLayout->addWidget(new QLabel(tr("Key"), this));
	m_pKeyNumber = new QSpinBox(this);
	m_pKeyNumber->setWrapping(true);
	m_pKeyNumber->setEnabled(false);
	pLayout->addWidget(m_pKeyNumber);
	pLayout->addWidget(new QLabel(tr("Time"), this));
	m_pTime = new QDoubleSpinBox(this);
	m_pTime->setDecimals(4);
	m_pTime->setSingleStep(0.01);
	m_pTime->setEnabled(false);
	pLayout->addWidget(m_pTime, 1);
	connect(m_pKeyNumber, qOverload<int>(&QSpinBox::valueChanged), this, &CSequencerTrackPropsDlg::OnKeyNumberChanged);
	connect(m_pTime, qOverload<double>(&QDoubleSpinBox::valueChanged), this, &CSequencerTrackPropsDlg::OnTimeChanged);
}

void CSequencerTrackPropsDlg::SetSequence(CSequencerSequence* pSequence)
{
	if (pSequence)
	{
		const Range range = pSequence->GetTimeRange();
		m_pTime->setRange(range.start, range.end);
	}
}

bool CSequencerTrackPropsDlg::OnKeySelectionChange(CSequencerUtils::SelectedKeys& selectedKeys)
{
	m_track = nullptr;
	m_key = -1;
	if (selectedKeys.keys.size() == 1)
	{
		m_track = selectedKeys.keys[0].pTrack;
		m_key = selectedKeys.keys[0].nKey;
	}

	const QSignalBlocker keyBlocker(m_pKeyNumber);
	const QSignalBlocker timeBlocker(m_pTime);
	const bool enabled = m_track != nullptr;
	m_pKeyNumber->setEnabled(enabled);
	m_pTime->setEnabled(enabled);
	if (enabled)
	{
		m_pTime->setValue(m_track->GetKeyTime(m_key));
		m_pKeyNumber->setRange(1, m_track->GetNumKeys());
		m_pKeyNumber->setValue(m_key + 1);
	}
	return true;
}

void CSequencerTrackPropsDlg::OnKeyNumberChanged(int keyNumber)
{
	if (m_track)
		SetCurrKey(keyNumber - 1);
}

void CSequencerTrackPropsDlg::OnTimeChanged(double time)
{
	if (!m_track || m_key < 0 || m_key >= m_track->GetNumKeys())
		return;
	m_track->SetKeyTime(m_key, static_cast<float>(time));
	m_track->SortKeys();
	const int sortedKey = m_track->FindKey(static_cast<float>(time));
	if (sortedKey != m_key)
		SetCurrKey(sortedKey);
}

void CSequencerTrackPropsDlg::SetCurrKey(int key)
{
	if (!m_track)
		return;
	if (m_key >= 0 && m_key < m_track->GetNumKeys())
		m_track->SelectKey(m_key, false);
	if (key >= 0 && key < m_track->GetNumKeys())
		m_track->SelectKey(key, true);
	GetIEditorImpl()->Notify(eNotify_OnUpdateSequencerKeySelection);
}

CSequencerKeyPropertiesDlg::CSequencerKeyPropertiesDlg(bool overrideConstruct, QWidget* pParent)
	: QWidget(pParent)
	, m_wndTrackProps(this)
{
	m_pVarBlock = new CVarBlock;
	auto* pLayout = new QVBoxLayout(this);
	pLayout->setContentsMargins(0, 0, 0, 0);
	pLayout->setSpacing(2);
	pLayout->addWidget(&m_wndTrackProps);
	m_pPropertyTree = new QVarBlockPropertyTree(this);
	pLayout->addWidget(m_pPropertyTree, 1);
	if (!overrideConstruct)
		CreateAllVars();
}

CSequencerKeyPropertiesDlg::~CSequencerKeyPropertiesDlg() = default;

void CSequencerKeyPropertiesDlg::SetPropertyHeaderHidden(bool hidden)
{
	m_pPropertyTree->setHeaderHidden(hidden);
}

void CSequencerKeyPropertiesDlg::CreateAllVars()
{
	for (auto& pControl : m_keyControls)
	{
		pControl->SetKeyPropertiesDlg(this);
		pControl->CreateVars();
	}
}

void CSequencerKeyPropertiesDlg::PopulateVariables()
{
	m_pPropertyTree->SetVarBlock(m_pVarBlock);
	ReloadValues();
}

void CSequencerKeyPropertiesDlg::PopulateVariables(QVarBlockPropertyTree& propertyTree)
{
	propertyTree.ClearSelection();
	propertyTree.SetVarBlock(m_pVarBlock);
	propertyTree.ReloadValues();
}

void CSequencerKeyPropertiesDlg::OnKeySelectionChange()
{
	CSequencerUtils::SelectedKeys selectedKeys;
	CSequencerUtils::GetSelectedKeys(GetSequence(), selectedKeys);
	m_wndTrackProps.OnKeySelectionChange(selectedKeys);

	const bool sameTrack = m_pLastTrackSelected && selectedKeys.keys.size() == 1 && selectedKeys.keys[0].pTrack == m_pLastTrackSelected;
	m_pLastTrackSelected = selectedKeys.keys.size() == 1 ? selectedKeys.keys[0].pTrack : nullptr;
	if (!sameTrack)
		m_pVarBlock->DeleteAllVariables();

	bool assigned = false;
	if (!selectedKeys.keys.empty())
	{
		for (auto& pControl : m_keyControls)
		{
			if (pControl->SupportTrackType(selectedKeys.keys[0].pTrack->GetParameterType()))
			{
				if (!sameTrack)
					AddVars(pControl);
				assigned = pControl->OnKeySelectionChange(selectedKeys);
				break;
			}
		}
		SetPropertiesEnabled(true);
	}
	else
		SetPropertiesEnabled(false);

	if (sameTrack)
	{
		ClearPropertySelection();
		ReloadValues();
	}
	else
		PopulateVariables();
	SetDisplayOnlyModified(selectedKeys.keys.size() > 1 || !assigned);
}

void CSequencerKeyPropertiesDlg::AddVars(CSequencerKeyUIControls* pUI)
{
	CVarBlock* pBlock = pUI->GetVarBlock();
	for (int i = 0; i < pBlock->GetNumVariables(); ++i)
		m_pVarBlock->AddVariable(pBlock->GetVariable(i));
}

void CSequencerKeyPropertiesDlg::ReloadValues()
{
	m_pPropertyTree->ReloadValues();
}

void CSequencerKeyPropertiesDlg::RedrawProperties()
{
	m_pPropertyTree->viewport()->update();
}

void CSequencerKeyPropertiesDlg::ClearPropertySelection()
{
	m_pPropertyTree->ClearSelection();
}

void CSequencerKeyPropertiesDlg::SetPropertiesEnabled(bool enabled)
{
	m_pPropertyTree->setEnabled(enabled);
}

void CSequencerKeyPropertiesDlg::SetPropertiesReadOnly(bool readOnly)
{
	m_pPropertyTree->SetReadOnly(readOnly);
}

void CSequencerKeyPropertiesDlg::SetDisplayOnlyModified(bool displayOnlyModified)
{
	m_pPropertyTree->SetDisplayOnlyModified(displayOnlyModified);
}

void CSequencerKeyPropertiesDlg::SetSequence(CSequencerSequence* pSequence)
{
	m_pSequence = pSequence;
	m_wndTrackProps.SetSequence(pSequence);
}

void CSequencerKeyPropertiesDlg::SetVarValue(const char* varName, const char* varValue)
{
	if (!varName || !varName[0] || !varValue || !varValue[0] || !m_pVarBlock)
		return;
	IVariable* pVariable = nullptr;
	string path = varName;
	int start = 0;
	string token = path.Tokenize(".", start);
	while (!token.empty())
	{
		pVariable = pVariable ? pVariable->FindVariable(token.c_str(), false)
		                      : m_pVarBlock->FindVariable(token.c_str(), true);
		if (!pVariable)
			return;
		token = path.Tokenize(".", start);
	}
	pVariable->Set(varValue);
	ReloadValues();
}
