// Copyright 2006-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "stdafx.h"
#include "SelectAnimationDialog.h"

#include <CryAnimation/ICryAnimation.h>

#include <QDialogButtonBox>
#include <QHash>
#include <QTreeWidget>
#include <QVBoxLayout>

CSelectAnimationDialog::CSelectAnimationDialog(QWidget* pParent)
	: QDialog(pParent)
	, m_pTree(new QTreeWidget(this))
{
	setWindowTitle(tr("Select Animation"));
	resize(460, 520);

	m_pTree->setHeaderHidden(true);
	m_pTree->setSortingEnabled(true);

	auto* pButtons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
	auto* pLayout = new QVBoxLayout(this);
	pLayout->addWidget(m_pTree, 1);
	pLayout->addWidget(pButtons);

	connect(m_pTree, &QTreeWidget::itemSelectionChanged, this, &CSelectAnimationDialog::UpdateSelection);
	connect(m_pTree, &QTreeWidget::itemDoubleClicked, this, [this](QTreeWidgetItem*, int)
	{
		if (!m_selectedItem.empty())
			accept();
	});
	connect(pButtons, &QDialogButtonBox::accepted, this, [this]()
	{
		if (!m_selectedItem.empty())
			accept();
	});
	connect(pButtons, &QDialogButtonBox::rejected, this, &QDialog::reject);
}

void CSelectAnimationDialog::SetCharacterInstance(ICharacterInstance* pCharacterInstance)
{
	m_pCharacterInstance = pCharacterInstance;
}

void CSelectAnimationDialog::PreSelectItem(const string& name)
{
	m_preselectedItem = name;
}

int CSelectAnimationDialog::DoModal()
{
	Populate();
	return exec();
}

string CSelectAnimationDialog::GetSelectedItem() const
{
	return m_selectedItem;
}

void CSelectAnimationDialog::Populate()
{
	m_pTree->clear();
	m_selectedItem.clear();

	QHash<QString, QTreeWidgetItem*> categories;
	QTreeWidgetItem* pSelectedItem = nullptr;
	IAnimationSet* pAnimationSet = m_pCharacterInstance ? m_pCharacterInstance->GetIAnimationSet() : nullptr;
	const int animationCount = pAnimationSet ? pAnimationSet->GetAnimationCount() : 0;
	for (int animationIndex = 0; animationIndex < animationCount; ++animationIndex)
	{
		const char* pAnimationName = pAnimationSet->GetNameByAnimID(animationIndex);
		if (!pAnimationName || !*pAnimationName)
			continue;

		const string animationName = pAnimationName;
		string::size_type separatorPosition = animationName.find('_');
		if (separatorPosition == 0)
			separatorPosition = animationName.find('_', 1);
		const QString category = separatorPosition != string::npos
			? QString::fromUtf8(animationName.substr(0, separatorPosition).c_str())
			: QString();

		QTreeWidgetItem* pParent = nullptr;
		if (!category.isEmpty())
		{
			pParent = categories.value(category, nullptr);
			if (!pParent)
			{
				pParent = new QTreeWidgetItem(m_pTree);
				pParent->setText(0, category);
				categories.insert(category, pParent);
			}
		}

		auto* pItem = pParent ? new QTreeWidgetItem(pParent) : new QTreeWidgetItem(m_pTree);
		pItem->setText(0, QString::fromUtf8(pAnimationName));
		pItem->setData(0, Qt::UserRole, QString::fromUtf8(pAnimationName));
		if (stricmp(m_preselectedItem.c_str(), pAnimationName) == 0)
			pSelectedItem = pItem;
	}

	m_pTree->sortItems(0, Qt::AscendingOrder);
	m_pTree->expandToDepth(0);
	if (pSelectedItem)
	{
		m_pTree->setCurrentItem(pSelectedItem);
		m_pTree->scrollToItem(pSelectedItem);
	}
	m_pTree->setFocus();
}

void CSelectAnimationDialog::UpdateSelection()
{
	const QTreeWidgetItem* pItem = m_pTree->currentItem();
	const QString animationName = pItem ? pItem->data(0, Qt::UserRole).toString() : QString();
	m_selectedItem = animationName.toUtf8().constData();
}
