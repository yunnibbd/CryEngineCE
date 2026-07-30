// Copyright 2012-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "DuplicatedObjectsHandlerDlg.h"

#include <QHBoxLayout>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QVBoxLayout>

CDuplicatedObjectsHandlerDlg::CDuplicatedObjectsHandlerDlg(const char* message, QWidget* pParent)
	: QDialog(pParent)
	, m_result(eResult_None)
{
	setWindowTitle(tr("Duplicated Objects Dialog"));
	resize(630, 300);

	auto* pInformation = new QPlainTextEdit(QString::fromUtf8(message ? message : ""), this);
	pInformation->setReadOnly(true);

	auto* pCancelButton = new QPushButton(tr("Cancel"), this);
	auto* pOverrideButton = new QPushButton(tr("Override"), this);
	auto* pCreateCopiesButton = new QPushButton(tr("Create Copies"), this);
	pCreateCopiesButton->setDefault(true);

	auto* pButtonLayout = new QHBoxLayout;
	pButtonLayout->addStretch();
	pButtonLayout->addWidget(pCancelButton);
	pButtonLayout->addWidget(pOverrideButton);
	pButtonLayout->addWidget(pCreateCopiesButton);

	auto* pMainLayout = new QVBoxLayout(this);
	pMainLayout->addWidget(pInformation);
	pMainLayout->addLayout(pButtonLayout);

	connect(pCancelButton, &QPushButton::clicked, this, &QDialog::reject);
	connect(pOverrideButton, &QPushButton::clicked, this,
		[this]()
		{
			m_result = eResult_Override;
			accept();
		});
	connect(pCreateCopiesButton, &QPushButton::clicked, this,
		[this]()
		{
			m_result = eResult_CreateCopies;
			accept();
		});
}
