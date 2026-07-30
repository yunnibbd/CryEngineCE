// Copyright 2008-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "stdafx.h"
#include "PerforcePlugin.h"
#include "PasswordDlg.h"

#include <Controls/EditorDialog.h>

#include <QApplication>
#include <QCheckBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLineEdit>
#include <QVBoxLayout>

namespace PerforceConnection
{
bool OpenPasswordDlg(string& port, string& user, string& client, string& passwd, bool& bIsWorkOffline)
{
	CEditorDialog dialog(QStringLiteral("PerforceConnection"), QApplication::activeWindow());
	dialog.setWindowTitle(QObject::tr("Open Perforce Connection"));

	auto* pPort = new QLineEdit(QString::fromLocal8Bit(port.c_str()), &dialog);
	auto* pUser = new QLineEdit(QString::fromLocal8Bit(user.c_str()), &dialog);
	auto* pClient = new QLineEdit(QString::fromLocal8Bit(client.c_str()), &dialog);
	auto* pPassword = new QLineEdit(QString::fromLocal8Bit(passwd.c_str()), &dialog);
	pPassword->setEchoMode(QLineEdit::Password);
	auto* pWorkOnline = new QCheckBox(QObject::tr("Work Online"), &dialog);
	pWorkOnline->setChecked(!bIsWorkOffline);

	auto* pForm = new QFormLayout;
	pForm->addRow(QObject::tr("Server:"), pPort);
	pForm->addRow(QObject::tr("User:"), pUser);
	pForm->addRow(QObject::tr("Workspace:"), pClient);
	pForm->addRow(QObject::tr("Password:"), pPassword);
	pForm->addRow(QString(), pWorkOnline);

	auto* pButtons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
	QObject::connect(pButtons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
	QObject::connect(pButtons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

	auto* pLayout = new QVBoxLayout;
	pLayout->addLayout(pForm);
	pLayout->addWidget(pButtons);
	dialog.setLayout(pLayout);
	dialog.resize(420, 230);

	if (dialog.exec() == QDialog::Accepted)
	{
		bIsWorkOffline = !pWorkOnline->isChecked();
		if (!bIsWorkOffline)
		{
			port = pPort->text().toLocal8Bit().constData();
			user = pUser->text().toLocal8Bit().constData();
			client = pClient->text().toLocal8Bit().constData();
			passwd = pPassword->text().toLocal8Bit().constData();
		}
		return true;
	}
	return false;
}
}
