// Copyright 2004-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "MissionSelectDialog.h"

#include <QDialogButtonBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QSignalBlocker>
#include <QTextEdit>
#include <QVBoxLayout>

#include <utility>

CMissionSelectDialog::CMissionSelectDialog(std::vector<SMissionData> missions, QWidget* pParent)
	: QDialog(pParent)
	, m_pMissionList(new QListWidget(this))
	, m_pDescription(new QTextEdit(this))
	, m_missions(std::move(missions))
{
	setWindowTitle(tr("Select Mission"));
	resize(630, 320);

	for (int i = 0; i < static_cast<int>(m_missions.size()); ++i)
	{
		auto* pItem = new QListWidgetItem(QString::fromUtf8(m_missions[i].name.c_str()), m_pMissionList);
		pItem->setData(Qt::UserRole, i);
	}
	m_pMissionList->sortItems();

	auto* pListLayout = new QVBoxLayout;
	pListLayout->addWidget(new QLabel(tr("Missions:"), this));
	pListLayout->addWidget(m_pMissionList);

	auto* pDescriptionLayout = new QVBoxLayout;
	pDescriptionLayout->addWidget(new QLabel(tr("Mission Description"), this));
	pDescriptionLayout->addWidget(m_pDescription);

	auto* pContentLayout = new QHBoxLayout;
	pContentLayout->addLayout(pListLayout, 1);
	pContentLayout->addLayout(pDescriptionLayout, 2);

	auto* pButtons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
	pButtons->button(QDialogButtonBox::Ok)->setText(tr("Select"));

	auto* pMainLayout = new QVBoxLayout(this);
	pMainLayout->addLayout(pContentLayout);
	pMainLayout->addWidget(pButtons);

	connect(m_pMissionList, &QListWidget::currentItemChanged, this,
		[this](QListWidgetItem* pCurrent, QListWidgetItem*) { OnMissionSelected(pCurrent); });
	connect(m_pMissionList, &QListWidget::itemDoubleClicked, this,
		[this](QListWidgetItem*) { ApplyAndAccept(); });
	connect(m_pDescription, &QTextEdit::textChanged, this, &CMissionSelectDialog::OnDescriptionChanged);
	connect(pButtons, &QDialogButtonBox::accepted, this, &CMissionSelectDialog::ApplyAndAccept);
	connect(pButtons, &QDialogButtonBox::rejected, this, &QDialog::reject);

	if (m_pMissionList->count() > 0)
		m_pMissionList->setCurrentRow(0);
}

void CMissionSelectDialog::OnMissionSelected(QListWidgetItem* pCurrent)
{
	const QSignalBlocker blocker(m_pDescription);
	if (!pCurrent)
	{
		m_pDescription->clear();
		return;
	}

	const int missionIndex = pCurrent->data(Qt::UserRole).toInt();
	m_pDescription->setPlainText(QString::fromUtf8(m_missions[missionIndex].description.c_str()));
}

void CMissionSelectDialog::OnDescriptionChanged()
{
	QListWidgetItem* pCurrent = m_pMissionList->currentItem();
	if (!pCurrent)
		return;

	const int missionIndex = pCurrent->data(Qt::UserRole).toInt();
	m_missions[missionIndex].description = m_pDescription->toPlainText().toUtf8().constData();
}

void CMissionSelectDialog::ApplyAndAccept()
{
	QListWidgetItem* pCurrent = m_pMissionList->currentItem();
	if (!pCurrent)
		return;

	const int missionIndex = pCurrent->data(Qt::UserRole).toInt();
	m_selected = m_missions[missionIndex].name;
	accept();
}
