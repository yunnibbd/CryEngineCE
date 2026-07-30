// Copyright 2004-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "DataBaseDialog.h"

#include "BaseLibraryItem.h"
#include "EntityProtLibDialog.h"
#include "GameTokens/GameTokenDialog.h"
#include "IEditorImpl.h"
#include "Particles/ParticleDialog.h"

#include <QTabBar>
#include <QTabWidget>
#include <QVBoxLayout>

REGISTER_VIEWPANE_FACTORY(CDataBaseDialog, DATABASE_VIEW_NAME, "Editor", true)

CDataBaseDialog::CDataBaseDialog(QWidget* pParent)
	: CDockableEditor(pParent)
{
	auto* pLayout = new QVBoxLayout;
	pLayout->setContentsMargins(0, 0, 0, 0);
	pLayout->setSpacing(0);

	m_pTabWidget = new QTabWidget(this);
	m_pTabWidget->setDocumentMode(true);
	m_pTabWidget->tabBar()->setExpanding(false);
	m_pTabWidget->tabBar()->setDrawBase(false);
	pLayout->addWidget(m_pTabWidget);
	SetContent(pLayout);

	AddTab(tr("Entity Library").toUtf8().constData(), new CEntityProtLibDialog(nullptr));
	AddTab(tr("Particles").toUtf8().constData(), new CParticleDialog(nullptr));
	AddTab(tr("GameTokens").toUtf8().constData(), new CGameTokenDialog(nullptr));

	connect(m_pTabWidget, &QTabWidget::currentChanged, this, [this](int index)
	{
		Select(index);
	});

	Select(0);
}

CDataBaseDialog::~CDataBaseDialog()
{
	if (CDataBaseDialogPage* pCurrent = GetCurrent())
		pCurrent->SetActive(false);

	m_windows.clear();
}

CDataBaseDialog* CDataBaseDialog::Open()
{
	IPane* pPane = GetIEditorImpl()->FindDockable(DATABASE_VIEW_NAME);
	if (!pPane)
		pPane = GetIEditorImpl()->CreateDockable(DATABASE_VIEW_NAME);

	if (!pPane)
		return nullptr;

	GetIEditorImpl()->RaiseDockable(pPane);
	return qobject_cast<CDataBaseDialog*>(pPane->GetWidget());
}

void CDataBaseDialog::Activate(CDataBaseDialogPage* pPage, bool bActive)
{
	if (!pPage)
		return;

	if (QWidget* pWidget = pPage->GetWidget())
		pWidget->setVisible(bActive);
	pPage->SetActive(bActive);
}

CDataBaseDialogPage* CDataBaseDialog::SelectDialog(EDataBaseItemType type, IDataBaseItem* pItem)
{
	switch (type)
	{
	case EDB_TYPE_ENTITY_ARCHETYPE:
		Select(0);
		break;
	case EDB_TYPE_PARTICLE:
		Select(1);
		break;
	case EDB_TYPE_GAMETOKEN:
		Select(2);
		break;
	case EDB_TYPE_MATERIAL:
	default:
		return nullptr;
	}

	CDataBaseDialogPage* pPage = GetCurrent();
	if (pItem && pPage)
		pPage->TrySelectItem(pItem);
	return pPage;
}

void CDataBaseDialog::Select(int num)
{
	if (num < 0 || num >= static_cast<int>(m_windows.size()) || num == m_selectedCtrl)
		return;

	if (m_selectedCtrl >= 0 && m_selectedCtrl < static_cast<int>(m_windows.size()))
		Activate(m_windows[m_selectedCtrl], false);

	m_selectedCtrl = num;
	if (m_pTabWidget->currentIndex() != num)
		m_pTabWidget->setCurrentIndex(num);
	Activate(m_windows[num], true);
}

CDataBaseDialogPage* CDataBaseDialog::GetPage(int num)
{
	CRY_ASSERT(num >= 0 && num < static_cast<int>(m_windows.size()));
	return num >= 0 && num < static_cast<int>(m_windows.size()) ? m_windows[num] : nullptr;
}

void CDataBaseDialog::AddTab(const char* szTitle, CDataBaseDialogPage* pPage)
{
	CRY_ASSERT(pPage && pPage->GetWidget());
	if (!pPage)
		return;

	QWidget* pPageWidget = pPage->GetWidget();
	if (!pPageWidget)
		return;

	m_windows.push_back(pPage);
	m_pTabWidget->addTab(pPageWidget, QString::fromUtf8(szTitle));
	pPage->SetActive(false);
}

CDataBaseDialogPage* CDataBaseDialog::GetCurrent() const
{
	return m_selectedCtrl >= 0 && m_selectedCtrl < static_cast<int>(m_windows.size())
	  ? m_windows[m_selectedCtrl]
	  : nullptr;
}

void CDataBaseDialog::Update()
{
	if (CDataBaseDialogPage* pCurrent = GetCurrent())
		pCurrent->Update();
}
