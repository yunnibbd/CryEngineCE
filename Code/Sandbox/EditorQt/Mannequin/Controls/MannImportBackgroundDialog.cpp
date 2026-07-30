// Copyright 2014-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "MannImportBackgroundDialog.h"

#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QVBoxLayout>

CMannImportBackgroundDialog::CMannImportBackgroundDialog(
	const std::vector<std::string>& loadedObjects, QWidget* pParent)
	: QDialog(pParent)
	, m_pRootObject(new QComboBox(this))
	, m_selectedRoot(-1)
{
	setWindowTitle(tr("Import Background"));
	resize(480, 150);

	m_pRootObject->addItem(tr("None"));
	for (const std::string& objectName : loadedObjects)
		m_pRootObject->addItem(QString::fromUtf8(objectName.c_str()));
	m_pRootObject->setCurrentIndex(0);

	auto* pFormLayout = new QFormLayout;
	pFormLayout->addRow(tr("Root Object"), m_pRootObject);

	auto* pButtons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
	auto* pMainLayout = new QVBoxLayout(this);
	pMainLayout->addLayout(pFormLayout);
	pMainLayout->addStretch();
	pMainLayout->addWidget(pButtons);

	connect(pButtons, &QDialogButtonBox::accepted, this,
		[this]()
		{
			m_selectedRoot = m_pRootObject->currentIndex() - 1;
			accept();
		});
	connect(pButtons, &QDialogButtonBox::rejected, this, &QDialog::reject);
}
