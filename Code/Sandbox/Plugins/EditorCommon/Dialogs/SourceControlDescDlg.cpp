// Copyright 2006-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "SourceControlDescDlg.h"

#include <QDialogButtonBox>
#include <QLabel>
#include <QLineEdit>
#include <QVBoxLayout>
#include <qt_windows.h>

CSourceControlDescDlg::CSourceControlDescDlg(QWidget* pParent)
	: CEditorDialog(QStringLiteral("SourceControlDescription"), pParent)
	, m_pDescription(new QLineEdit(this))
{
	setWindowTitle(tr("Source Control Description"));
	auto* pButtons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
	auto* pLayout = new QVBoxLayout;
	pLayout->addWidget(new QLabel(tr("Enter Description:"), this));
	pLayout->addWidget(m_pDescription);
	pLayout->addWidget(pButtons);
	setLayout(pLayout);

	connect(pButtons, &QDialogButtonBox::accepted, this, &CSourceControlDescDlg::AcceptDescription);
	connect(pButtons, &QDialogButtonBox::rejected, this, &QDialog::reject);
	connect(m_pDescription, &QLineEdit::returnPressed, this, &CSourceControlDescDlg::AcceptDescription);
	resize(460, sizeHint().height());
	SetResizable(false);
}

int CSourceControlDescDlg::DoModal()
{
	return exec() == QDialog::Accepted ? IDOK : IDCANCEL;
}

void CSourceControlDescDlg::AcceptDescription()
{
	const QString description = m_pDescription->text().trimmed();
	if (description.isEmpty())
	{
		m_pDescription->setFocus();
		return;
	}
	m_sDesc = description.toLocal8Bit().constData();
	accept();
}
