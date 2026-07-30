// Copyright 2006-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "stdafx.h"
#include "OverwriteConfirmDialog.h"

#include <QDialogButtonBox>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

COverwriteConfirmDialog::COverwriteConfirmDialog(QWidget* pParent, const char* szMessage, const char* szCaption)
	: CEditorDialog(QStringLiteral("FacialOverwriteConfirm"), pParent)
{
	setWindowTitle(QString::fromLocal8Bit(szCaption ? szCaption : ""));

	auto* pMessage = new QLabel(QString::fromLocal8Bit(szMessage ? szMessage : ""), this);
	pMessage->setWordWrap(true);
	pMessage->setTextInteractionFlags(Qt::TextSelectableByMouse);

	auto* pButtons = new QDialogButtonBox(this);
	auto* pNoButton = pButtons->addButton(tr("&No"), QDialogButtonBox::RejectRole);
	auto* pYesButton = pButtons->addButton(tr("&Yes"), QDialogButtonBox::AcceptRole);
	auto* pNoAllButton = pButtons->addButton(tr("No to A&ll"), QDialogButtonBox::DestructiveRole);
	auto* pYesAllButton = pButtons->addButton(tr("Yes to &All"), QDialogButtonBox::ActionRole);
	pNoButton->setDefault(true);

	auto* pLayout = new QVBoxLayout;
	pLayout->addWidget(pMessage, 1);
	pLayout->addWidget(pButtons);
	setLayout(pLayout);

	connect(pNoButton, &QPushButton::clicked, this, [this]() { done(IDNO); });
	connect(pYesButton, &QPushButton::clicked, this, [this]() { done(IDYES); });
	connect(pNoAllButton, &QPushButton::clicked, this, [this]() { done(ID_NO_ALL); });
	connect(pYesAllButton, &QPushButton::clicked, this, [this]() { done(ID_YES_ALL); });

	resize(460, 140);
}

int COverwriteConfirmDialog::DoModal()
{
	return exec();
}
