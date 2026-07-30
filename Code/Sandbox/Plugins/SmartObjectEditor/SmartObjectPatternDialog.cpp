// Copyright 2005-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"

#include "SmartObjectPatternDialog.h"

#include "SmartObjectStateDialog.h"

#include <QDialogButtonBox>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QVBoxLayout>

namespace
{
QString PatternToQString(const char* value)
{
	return QString::fromLocal8Bit(value ? value : "");
}

string PatternToString(const QString& value)
{
	const QByteArray bytes = value.toLocal8Bit();
	return string(bytes.constData());
}
}

CSmartObjectPatternDialog::CSmartObjectPatternDialog(QWidget* pParent)
	: CEditorDialog(QStringLiteral("SmartObjectStatePattern"), pParent)
	, m_pList(new QListWidget(this))
	, m_pEditButton(nullptr)
	, m_pDeleteButton(nullptr)
	, m_pOkButton(nullptr)
	, m_modified(false)
{
	setWindowTitle(tr("State Pattern"));

	auto* pEditButtons = new QDialogButtonBox(this);
	auto* pNewButton = pEditButtons->addButton(tr("New..."), QDialogButtonBox::ActionRole);
	m_pEditButton = pEditButtons->addButton(tr("Edit..."), QDialogButtonBox::ActionRole);
	m_pDeleteButton = pEditButtons->addButton(tr("Delete"), QDialogButtonBox::ActionRole);

	auto* pDialogButtons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
	m_pOkButton = pDialogButtons->button(QDialogButtonBox::Ok);

	auto* pLayout = new QVBoxLayout;
	pLayout->addWidget(new QLabel(tr("Pattern matches if at least one of these sub-patterns matches:"), this));
	pLayout->addWidget(m_pList);
	pLayout->addWidget(pEditButtons);
	pLayout->addWidget(pDialogButtons);
	setLayout(pLayout);

	connect(pNewButton, &QPushButton::clicked, this, &CSmartObjectPatternDialog::AddPattern);
	connect(m_pEditButton, &QPushButton::clicked, this, &CSmartObjectPatternDialog::EditPattern);
	connect(m_pDeleteButton, &QPushButton::clicked, this, &CSmartObjectPatternDialog::DeletePattern);
	connect(m_pList, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem*) { EditPattern(); });
	connect(m_pList, &QListWidget::currentRowChanged, this, [this](int) { UpdateButtons(); });
	connect(pDialogButtons, &QDialogButtonBox::accepted, this, [this]()
	{
		StorePattern();
		accept();
	});
	connect(pDialogButtons, &QDialogButtonBox::rejected, this, &QDialog::reject);

	resize(620, 330);
}

int CSmartObjectPatternDialog::DoModal()
{
	ReloadPattern();
	return exec();
}

void CSmartObjectPatternDialog::ReloadPattern()
{
	m_pList->clear();
	for (QString token : PatternToQString(m_pattern.c_str()).split(QLatin1Char('|'), QString::SkipEmptyParts))
	{
		token = token.trimmed();
		if (!token.isEmpty())
			m_pList->addItem(token);
	}
	m_modified = false;
	UpdateButtons();
}

void CSmartObjectPatternDialog::AddPattern()
{
	CSmartObjectStateDialog dialog(this, true);
	if (dialog.DoModal() != QDialog::Accepted)
		return;
	const string item = dialog.GetSOState();
	if (item.empty())
		return;
	m_pList->addItem(PatternToQString(item.c_str()));
	m_pList->setCurrentRow(m_pList->count() - 1);
	MarkModified();
}

void CSmartObjectPatternDialog::EditPattern()
{
	QListWidgetItem* pItem = m_pList->currentItem();
	if (!pItem)
		return;

	CSmartObjectStateDialog dialog(this, true);
	dialog.SetSOState(PatternToString(pItem->text()));
	if (dialog.DoModal() != QDialog::Accepted || dialog.GetSOState().empty())
		return;
	pItem->setText(PatternToQString(dialog.GetSOState().c_str()));
	MarkModified();
}

void CSmartObjectPatternDialog::DeletePattern()
{
	delete m_pList->takeItem(m_pList->currentRow());
	MarkModified();
}

void CSmartObjectPatternDialog::StorePattern()
{
	m_pattern.clear();
	for (int i = 0; i < m_pList->count(); ++i)
	{
		if (i)
			m_pattern += " | ";
		m_pattern += PatternToString(m_pList->item(i)->text());
	}
}

void CSmartObjectPatternDialog::UpdateButtons()
{
	const bool hasSelection = m_pList->currentItem() != nullptr;
	m_pEditButton->setEnabled(hasSelection);
	m_pDeleteButton->setEnabled(hasSelection);
	m_pOkButton->setEnabled(m_modified);
}

void CSmartObjectPatternDialog::MarkModified()
{
	m_modified = true;
	UpdateButtons();
}
