// Copyright 2016-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "stdafx.h"
#include "MultiLineStringDlg.h"

#include <QDialogButtonBox>
#include <QPlainTextEdit>
#include <QVBoxLayout>

CMultiLineStringDlg::CMultiLineStringDlg(const char* title, QWidget* pParent)
	: CEditorDialog(QStringLiteral("FacialMultiLineString"), pParent)
	, m_title(title ? title : "")
	, m_pTextEdit(new QPlainTextEdit(this))
{
	setWindowTitle(QString::fromLocal8Bit(m_title.c_str()));
	m_pTextEdit->setLineWrapMode(QPlainTextEdit::NoWrap);

	auto* pButtons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
	auto* pLayout = new QVBoxLayout;
	pLayout->addWidget(m_pTextEdit, 1);
	pLayout->addWidget(pButtons);
	setLayout(pLayout);

	connect(pButtons, &QDialogButtonBox::accepted, this, [this]()
	{
		m_string = m_pTextEdit->toPlainText().toLocal8Bit().constData();
		accept();
	});
	connect(pButtons, &QDialogButtonBox::rejected, this, &QDialog::reject);

	resize(520, 260);
}

int CMultiLineStringDlg::DoModal()
{
	m_pTextEdit->setPlainText(QString::fromLocal8Bit(m_string.c_str()));
	m_pTextEdit->setFocus();
	return exec() == QDialog::Accepted ? IDOK : IDCANCEL;
}
