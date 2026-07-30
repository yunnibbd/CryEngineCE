// Copyright 2004-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "CheckOutDialog.h"

#include <IEditor.h>
#include <ISourceControl.h>
#include <PathUtils.h>

#include <QDialogButtonBox>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <qt_windows.h>

CCheckOutDialog::CCheckOutDialog(const char* file, QWidget* pParent)
	: CEditorDialog(QStringLiteral("CheckOutReadOnlyFile"), pParent)
	, m_file(file ? file : "")
	, m_result(CANCEL)
{
	setWindowTitle(QStringLiteral("%1 is read-only").arg(QString::fromLocal8Bit(PathUtil::GetFile(m_file))));

	auto* pMessage = new QLabel(
		tr("%1 is a read-only file and may be under source control.")
			.arg(QString::fromLocal8Bit(m_file.c_str())), this);
	pMessage->setWordWrap(true);
	pMessage->setMinimumWidth(420);

	auto* pButtons = new QDialogButtonBox(this);
	auto* pCheckOut = pButtons->addButton(tr("Check Out"), QDialogButtonBox::AcceptRole);
	auto* pOverwrite = pButtons->addButton(tr("Overwrite"), QDialogButtonBox::AcceptRole);
	auto* pOverwriteAll = pButtons->addButton(tr("Overwrite All"), QDialogButtonBox::AcceptRole);
	pButtons->addButton(QDialogButtonBox::Cancel);

	pCheckOut->setEnabled(GetIEditor()->IsSourceControlAvailable());
	pOverwriteAll->setEnabled(InstanceEnableForAll());

	auto* pLayout = new QVBoxLayout;
	pLayout->addWidget(pMessage);
	pLayout->addWidget(pButtons);
	setLayout(pLayout);

	connect(pCheckOut, &QPushButton::clicked, this, [this]()
	{
		m_result = CHECKOUT;
		accept();
	});
	connect(pOverwrite, &QPushButton::clicked, this, [this]()
	{
		m_result = OVERWRITE;
		accept();
	});
	connect(pOverwriteAll, &QPushButton::clicked, this, [this]()
	{
		m_result = OVERWRITE_ALL;
		InstanceIsForAll() = true;
		accept();
	});
	connect(pButtons, &QDialogButtonBox::rejected, this, &QDialog::reject);

	SetResizable(false);
}

int CCheckOutDialog::DoModal()
{
	m_result = CANCEL;
	return exec();
}

bool& CCheckOutDialog::InstanceEnableForAll()
{
	static bool isEnableForAll = false;
	return isEnableForAll;
}

bool& CCheckOutDialog::InstanceIsForAll()
{
	static bool isForAll = false;
	return isForAll;
}

bool CCheckOutDialog::EnableForAll(bool isEnable)
{
	const bool previousState = InstanceEnableForAll();
	InstanceEnableForAll() = isEnable;
	if (!previousState || !isEnable)
		InstanceIsForAll() = false;
	return previousState;
}

bool PrepareFileForWriting(const char* filename, QWidget* pParent)
{
	if (!filename || !filename[0])
		return false;

	const string adjustedFilename = PathUtil::GamePathToCryPakPath(filename, true);
	const DWORD attributes = GetFileAttributesA(adjustedFilename.c_str());
	if (attributes == INVALID_FILE_ATTRIBUTES)
		return true;
	if ((attributes & FILE_ATTRIBUTE_READONLY) == 0)
		return true;

	if (!CCheckOutDialog::IsForAll())
	{
		CCheckOutDialog dialog(adjustedFilename.c_str(), pParent);
		if (dialog.DoModal() == QDialog::Rejected)
			return false;
		if (dialog.GetResult() == CCheckOutDialog::CHECKOUT)
		{
			ISourceControl* pSourceControl = GetIEditor()->GetSourceControl();
			return pSourceControl && pSourceControl->CheckOut(adjustedFilename.c_str());
		}
	}

	return SetFileAttributesA(adjustedFilename.c_str(), attributes & ~FILE_ATTRIBUTE_READONLY) != FALSE;
}
