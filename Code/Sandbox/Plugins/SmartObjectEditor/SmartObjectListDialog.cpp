// Copyright 2005-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"

#include "SmartObjectListDialog.h"

#include <QDialogButtonBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QSignalBlocker>
#include <QVBoxLayout>

CSmartObjectListDialog::CSmartObjectListDialog(const QString& dialogNameId, const QString& title, const QString& caption, QWidget* pParent)
	: CEditorDialog(dialogNameId, pParent)
	, m_pList(new QListWidget(this))
	, m_pDescription(new QLabel(this))
	, m_pNewButton(new QPushButton(tr("&New..."), this))
	, m_pEditButton(new QPushButton(tr("&Edit..."), this))
	, m_pDeleteButton(new QPushButton(tr("&Delete..."), this))
	, m_pRefreshButton(new QPushButton(tr("Re&fresh"), this))
	, m_pOkButton(nullptr)
	, m_pCancelButton(nullptr)
{
	setWindowTitle(title);
	resize(460, 420);

	m_pList->setSelectionMode(QAbstractItemView::SingleSelection);
	m_pList->setSortingEnabled(true);
	m_pDescription->setAlignment(Qt::AlignLeft | Qt::AlignTop);
	m_pDescription->setFrameShape(QFrame::StyledPanel);
	m_pDescription->setMinimumHeight(72);
	m_pDescription->setWordWrap(true);
	m_pDescription->setTextInteractionFlags(Qt::TextSelectableByMouse);

	auto* pCommandLayout = new QVBoxLayout;
	pCommandLayout->addWidget(m_pNewButton);
	pCommandLayout->addWidget(m_pEditButton);
	pCommandLayout->addWidget(m_pDeleteButton);
	pCommandLayout->addWidget(m_pRefreshButton);
	pCommandLayout->addStretch();

	auto* pListLayout = new QHBoxLayout;
	pListLayout->addWidget(m_pList, 1);
	pListLayout->addLayout(pCommandLayout);

	auto* pButtons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
	m_pOkButton = pButtons->button(QDialogButtonBox::Ok);
	m_pCancelButton = pButtons->button(QDialogButtonBox::Cancel);
	m_pOkButton->setEnabled(false);
	m_pCancelButton->setText(tr("Close"));

	auto* pLayout = new QVBoxLayout;
	pLayout->addWidget(new QLabel(caption, this));
	pLayout->addLayout(pListLayout, 1);
	pLayout->addWidget(new QLabel(tr("Description:"), this));
	pLayout->addWidget(m_pDescription);
	pLayout->addWidget(pButtons);
	setLayout(pLayout);

	connect(m_pList, &QListWidget::currentItemChanged, this,
		[this](QListWidgetItem*, QListWidgetItem*) { OnSelectionChanged(); });
	connect(m_pList, &QListWidget::itemDoubleClicked, this,
		[this](QListWidgetItem*)
		{
			if (m_pOkButton->isEnabled())
				accept();
		});
	connect(m_pNewButton, &QPushButton::clicked, this, [this]() { OnNewBtn(); });
	connect(m_pEditButton, &QPushButton::clicked, this, [this]() { OnEditBtn(); });
	connect(m_pDeleteButton, &QPushButton::clicked, this, [this]() { OnDeleteBtn(); });
	connect(m_pRefreshButton, &QPushButton::clicked, this, [this]() { OnRefreshBtn(); });
	connect(pButtons, &QDialogButtonBox::accepted, this, &QDialog::accept);
	connect(pButtons, &QDialogButtonBox::rejected, this, &QDialog::reject);
}

int CSmartObjectListDialog::DoModal()
{
	return exec();
}

void CSmartObjectListDialog::ClearItems()
{
	const QSignalBlocker blocker(m_pList);
	m_pList->clear();
}

QListWidgetItem* CSmartObjectListDialog::AddItem(const QString& text, const QVariant& data)
{
	auto* pItem = new QListWidgetItem(text, m_pList);
	if (data.isValid())
		pItem->setData(Qt::UserRole, data);
	return pItem;
}

bool CSmartObjectListDialog::SelectItem(const QString& text)
{
	const QList<QListWidgetItem*> matches = m_pList->findItems(text, Qt::MatchFixedString);
	if (matches.isEmpty())
		return false;

	m_pList->setCurrentItem(matches.front());
	return true;
}

bool CSmartObjectListDialog::ContainsItem(const QString& text) const
{
	return !m_pList->findItems(text, Qt::MatchFixedString).isEmpty();
}

bool CSmartObjectListDialog::HasSelection() const
{
	return m_pList->currentItem() != nullptr;
}

QString CSmartObjectListDialog::SelectedText() const
{
	const QListWidgetItem* pItem = m_pList->currentItem();
	return pItem ? pItem->text() : QString();
}

QVariant CSmartObjectListDialog::SelectedData() const
{
	const QListWidgetItem* pItem = m_pList->currentItem();
	return pItem ? pItem->data(Qt::UserRole) : QVariant();
}

void CSmartObjectListDialog::SetDescription(const QString& description)
{
	m_pDescription->setText(description);
}

void CSmartObjectListDialog::SetButtonsEnabled(bool enableNew, bool enableEdit, bool enableDelete, bool enableRefresh)
{
	m_pNewButton->setEnabled(enableNew);
	m_pEditButton->setEnabled(enableEdit);
	m_pDeleteButton->setEnabled(enableDelete);
	m_pRefreshButton->setEnabled(enableRefresh);
}

void CSmartObjectListDialog::SetEditEnabled(bool enabled)
{
	m_pEditButton->setEnabled(enabled);
}

void CSmartObjectListDialog::SetOkEnabled(bool enabled)
{
	m_pOkButton->setEnabled(enabled);
}

void CSmartObjectListDialog::MarkSelectionChanged()
{
	m_pCancelButton->setText(tr("Cancel"));
}
