// Copyright 2010-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "SourceControlAddDlg.h"

#include <QDialogButtonBox>
#include <QGroupBox>
#include <QLabel>
#include <QPushButton>
#include <QTextEdit>
#include <QVBoxLayout>
#include <qt_windows.h>

CSourceControlAddDlg::CSourceControlAddDlg(const string& filename, QWidget* pParent)
	: CEditorDialog(QStringLiteral("SourceControlAdd"), pParent)
	, m_filename(filename)
	, m_pDescription(new QTextEdit(this))
	, m_result(NO_OP)
{
	setWindowTitle(tr("Source Control Description"));

	auto* pFileLabel = new QLabel(
		tr("Sandbox is trying to save the file:\n%1").arg(QString::fromLocal8Bit(m_filename.c_str())), this);
	pFileLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);

	auto* pSubmitGroup = new QGroupBox(tr("Submit"), this);
	auto* pSubmitLayout = new QVBoxLayout;
	pSubmitLayout->addWidget(new QLabel(tr("Enter Submission Description:"), pSubmitGroup));
	m_pDescription->setAcceptRichText(false);
	m_pDescription->setMinimumHeight(70);
	pSubmitLayout->addWidget(m_pDescription);
	pSubmitGroup->setLayout(pSubmitLayout);

	auto* pButtons = new QDialogButtonBox(this);
	auto* pSubmit = pButtons->addButton(tr("Add and submit with description"), QDialogButtonBox::AcceptRole);
	auto* pAddOnly = pButtons->addButton(tr("Add to default changelist"), QDialogButtonBox::ActionRole);
	auto* pCancel = pButtons->addButton(tr("Only save locally"), QDialogButtonBox::RejectRole);

	auto* pLayout = new QVBoxLayout;
	pLayout->addWidget(pFileLabel);
	pLayout->addWidget(pSubmitGroup);
	pLayout->addWidget(pButtons);
	setLayout(pLayout);

	connect(pSubmit, &QPushButton::clicked, this, &CSourceControlAddDlg::AddAndSubmit);
	connect(pAddOnly, &QPushButton::clicked, this, &CSourceControlAddDlg::AddOnly);
	connect(pCancel, &QPushButton::clicked, this, &QDialog::reject);
	resize(480, 260);
}

int CSourceControlAddDlg::DoModal()
{
	m_result = NO_OP;
	return exec() == QDialog::Accepted ? IDOK : IDCANCEL;
}

void CSourceControlAddDlg::AddAndSubmit()
{
	const QString description = m_pDescription->toPlainText().trimmed();
	if (description.isEmpty())
	{
		m_pDescription->setFocus();
		return;
	}

	m_sDesc = description.toLocal8Bit().constData();
	m_result = ADD_AND_SUBMIT;
	accept();
}

void CSourceControlAddDlg::AddOnly()
{
	m_sDesc.clear();
	m_result = ADD_ONLY;
	accept();
}
