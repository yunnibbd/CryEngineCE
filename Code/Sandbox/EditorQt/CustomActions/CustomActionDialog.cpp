// Copyright 2011-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "CustomActionDialog.h"
#include "CustomActionDialogBridge.h"

#include <QDialogButtonBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QVBoxLayout>

CCustomActionDialog::CCustomActionDialog(QWidget* pParent)
	: QDialog(pParent)
	, m_pActionList(new QListWidget(this))
	, m_pOkButton(nullptr)
{
	setWindowTitle(tr("Custom Actions"));
	resize(450, 360);
	m_pActionList->setSortingEnabled(true);

	auto* pNewButton = new QPushButton(tr("&New..."), this);
	auto* pEditButton = new QPushButton(tr("&Edit..."), this);
	auto* pDeleteButton = new QPushButton(tr("&Delete..."), this);
	auto* pRefreshButton = new QPushButton(tr("Re&fresh"), this);
	pDeleteButton->setEnabled(false);

	auto* pSideLayout = new QVBoxLayout;
	pSideLayout->addWidget(pNewButton);
	pSideLayout->addWidget(pEditButton);
	pSideLayout->addWidget(pDeleteButton);
	pSideLayout->addWidget(pRefreshButton);
	pSideLayout->addStretch();

	auto* pContentLayout = new QHBoxLayout;
	pContentLayout->addWidget(m_pActionList, 1);
	pContentLayout->addLayout(pSideLayout);

	auto* pButtons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
	m_pOkButton = pButtons->button(QDialogButtonBox::Ok);
	pButtons->button(QDialogButtonBox::Cancel)->setText(tr("Close"));
	m_pOkButton->setEnabled(false);

	auto* pMainLayout = new QVBoxLayout(this);
	pMainLayout->addWidget(new QLabel(tr("&Choose Custom Action:"), this));
	pMainLayout->addLayout(pContentLayout);
	pMainLayout->addWidget(pButtons);

	connect(pNewButton, &QPushButton::clicked, this, &CCustomActionDialog::CreateAction);
	connect(pEditButton, &QPushButton::clicked, this, &CCustomActionDialog::EditAction);
	connect(pRefreshButton, &QPushButton::clicked, this, &CCustomActionDialog::RefreshActions);
	connect(m_pActionList, &QListWidget::currentItemChanged, this,
		[this](QListWidgetItem*, QListWidgetItem*) { OnSelectionChanged(); });
	connect(m_pActionList, &QListWidget::itemDoubleClicked, this,
		[this](QListWidgetItem*)
		{
			OnSelectionChanged();
			if (m_pActionList->currentItem())
				accept();
		});
	connect(pButtons, &QDialogButtonBox::accepted, this, &QDialog::accept);
	connect(pButtons, &QDialogButtonBox::rejected, this, &QDialog::reject);

	RefreshActions();
}

void CCustomActionDialog::SetCustomAction(const std::string& customAction)
{
	m_customAction = customAction;
	SelectCurrentAction();
}

void CCustomActionDialog::CreateAction()
{
	if (!CustomActionDialogBridge::CreateAction(m_customAction))
		return;

	if (CustomActionDialogBridge::OpenAction(m_customAction))
		accept();
}

void CCustomActionDialog::EditAction()
{
	OnSelectionChanged();
	CustomActionDialogBridge::OpenAction(m_customAction);
}

void CCustomActionDialog::RefreshActions()
{
	std::vector<std::string> actionNames;
	CustomActionDialogBridge::GetActions(actionNames);

	m_pActionList->clear();
	m_pActionList->addItem(QString());
	for (const std::string& actionName : actionNames)
		m_pActionList->addItem(QString::fromUtf8(actionName.c_str()));

	SelectCurrentAction();
}

void CCustomActionDialog::SelectCurrentAction()
{
	const QString currentAction = QString::fromUtf8(m_customAction.c_str());
	const QList<QListWidgetItem*> matches = m_pActionList->findItems(currentAction, Qt::MatchExactly);
	if (!matches.isEmpty())
		m_pActionList->setCurrentItem(matches.front());
	else if (m_pActionList->count() > 0)
		m_pActionList->setCurrentRow(0);

	OnSelectionChanged();
}

void CCustomActionDialog::OnSelectionChanged()
{
	QListWidgetItem* pCurrent = m_pActionList->currentItem();
	m_pOkButton->setEnabled(pCurrent != nullptr);
	if (pCurrent)
		m_customAction = pCurrent->text().toUtf8().constData();
}
