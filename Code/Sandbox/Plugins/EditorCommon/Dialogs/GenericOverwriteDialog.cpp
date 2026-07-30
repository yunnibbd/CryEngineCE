// Copyright 2009-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "GenericOverwriteDialog.h"

#include <QCheckBox>
#include <QDialogButtonBox>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <qt_windows.h>

CGenericOverwriteDialog::CGenericOverwriteDialog(const char* szTitle, const char* szText, bool multipleFiles, QWidget* pParent)
	: CEditorDialog(QStringLiteral("GenericOverwrite"), pParent)
	, m_pToAll(new QCheckBox(tr("Do the same to all other items."), this))
{
	setWindowTitle(QString::fromLocal8Bit(szTitle ? szTitle : ""));
	auto* pMessage = new QLabel(QString::fromLocal8Bit(szText ? szText : ""), this);
	pMessage->setWordWrap(true);
	pMessage->setMinimumWidth(420);
	m_pToAll->setVisible(multipleFiles);

	auto* pButtons = new QDialogButtonBox(this);
	auto* pYes = pButtons->addButton(QDialogButtonBox::Yes);
	auto* pNo = pButtons->addButton(QDialogButtonBox::No);
	pButtons->addButton(QDialogButtonBox::Cancel);

	auto* pLayout = new QVBoxLayout;
	pLayout->addWidget(pMessage);
	pLayout->addWidget(m_pToAll);
	pLayout->addWidget(pButtons);
	setLayout(pLayout);

	connect(pYes, &QPushButton::clicked, this, [this]() { done(IDYES); });
	connect(pNo, &QPushButton::clicked, this, [this]() { done(IDNO); });
	connect(pButtons, &QDialogButtonBox::rejected, this, [this]() { done(IDCANCEL); });
	SetResizable(false);
}

int CGenericOverwriteDialog::DoModal()
{
	const int result = exec();
	return result == IDYES || result == IDNO ? result : IDCANCEL;
}

bool CGenericOverwriteDialog::IsToAllToggled() const
{
	return m_pToAll->isChecked();
}
