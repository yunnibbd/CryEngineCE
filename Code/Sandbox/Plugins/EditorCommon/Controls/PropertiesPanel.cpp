// Copyright 2004-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "PropertiesPanel.h"

#include "../../EditorQt/QT/Widgets/QVarBlockPropertyTree.h"

#include <QLabel>
#include <QVBoxLayout>

CPropertiesPanel::CPropertiesPanel(QWidget* pParent)
	: QWidget(pParent)
	, m_pTitleLabel(new QLabel(this))
	, m_pPropertyTree(new QVarBlockPropertyTree(this))
{
	auto* pLayout = new QVBoxLayout(this);
	pLayout->setContentsMargins(0, 0, 0, 0);
	pLayout->setSpacing(0);
	pLayout->addWidget(m_pTitleLabel);
	pLayout->addWidget(m_pPropertyTree, 1);
	m_pTitleLabel->hide();
	m_pPropertyTree->SetUpdateCallback([this](IVariable* pVariable) { OnPropertyChanged(pVariable); });
}

void CPropertiesPanel::SetMultiSelect(bool enable)
{
	if (enable == m_multiSelect)
		return;

	m_multiSelect = enable;
	m_pPropertyTree->SetDisplayOnlyModified(enable);
	m_pPropertyTree->ReloadValues();
}

void CPropertiesPanel::ResizeToFitProperties()
{
	const int titleHeight = m_pTitleLabel->isVisible() ? m_pTitleLabel->sizeHint().height() : 0;
	resize(width(), std::min(400, m_pPropertyTree->GetVisibleHeight() + titleHeight + 8));
}

void CPropertiesPanel::DeleteVars()
{
	m_pPropertyTree->Clear();
	m_updateCallbacks.clear();
	m_varBlock = nullptr;
}

void CPropertiesPanel::SetVarBlock(CVarBlock* pVarBlock, const UpdateCallback& callback, bool resizeToFit)
{
	CRY_ASSERT(pVarBlock);
	if (!pVarBlock)
		return;

	m_varBlock = pVarBlock;
	m_pPropertyTree->SetVarBlock(m_varBlock);
	m_pPropertyTree->expandAll();
	if (resizeToFit)
		ResizeToFitProperties();

	m_multiSelect = false;
	m_pPropertyTree->SetDisplayOnlyModified(false);
	m_updateCallbacks.clear();
	if (callback)
		m_updateCallbacks.push_back(callback);
}

void CPropertiesPanel::AddVars(CVarBlock* pVarBlock, const UpdateCallback& callback)
{
	CRY_ASSERT(pVarBlock);
	if (!pVarBlock)
		return;

	const bool newBlock = !m_varBlock;
	if (newBlock)
	{
		m_varBlock = pVarBlock->Clone(true);
		m_pPropertyTree->SetVarBlock(m_varBlock);
		m_pPropertyTree->expandAll();
		ResizeToFitProperties();
		m_multiSelect = false;
		m_pPropertyTree->SetDisplayOnlyModified(false);
		m_updateCallbacks.clear();
	}

	m_varBlock->Wire(pVarBlock);
	if (!newBlock)
	{
		m_multiSelect = true;
		m_pPropertyTree->SetDisplayOnlyModified(true);
		m_pPropertyTree->ReloadValues();
	}

	if (callback && std::find(m_updateCallbacks.begin(), m_updateCallbacks.end(), callback) == m_updateCallbacks.end())
		m_updateCallbacks.push_back(callback);
}

void CPropertiesPanel::ReloadValues()
{
	m_pPropertyTree->ReloadValues();
}

void CPropertiesPanel::OnPropertyChanged(IVariable* pVariable)
{
	for (const UpdateCallback& callback : m_updateCallbacks)
		callback(pVariable);
}

void CPropertiesPanel::UpdateVarBlock(CVarBlock* pVars)
{
	if (pVars)
		m_pPropertyTree->SetVarBlock(pVars);
}

void CPropertiesPanel::SetTitle(const char* title)
{
	const bool hasTitle = title && title[0];
	m_pTitleLabel->setText(hasTitle ? QStringLiteral(" ") + QString::fromUtf8(title) : QString());
	m_pTitleLabel->setVisible(hasTitle);
}
