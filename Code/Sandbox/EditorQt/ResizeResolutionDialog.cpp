// Copyright 2007-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "ResizeResolutionDialog.h"

#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QVBoxLayout>

CResizeResolutionDialog::CResizeResolutionDialog(QWidget* pParent)
	: QDialog(pParent)
	, m_pResolution(new QComboBox(this))
	, m_initialSize(64)
{
	setWindowTitle(tr("Resize Tile Resolution"));

	for (uint32 size = 64; size <= 2048; size <<= 1)
	{
		m_pResolution->addItem(QStringLiteral("%1x%1").arg(size), size);
	}

	auto* pFormLayout = new QFormLayout;
	pFormLayout->addRow(tr("Select resolution:"), m_pResolution);

	auto* pButtons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
	connect(pButtons, &QDialogButtonBox::accepted, this, &QDialog::accept);
	connect(pButtons, &QDialogButtonBox::rejected, this, &QDialog::reject);

	auto* pMainLayout = new QVBoxLayout(this);
	pMainLayout->addLayout(pFormLayout);
	pMainLayout->addWidget(pButtons);

	SelectInitialSize();
}

void CResizeResolutionDialog::SetSize(uint32 size)
{
	m_initialSize = size;
	SelectInitialSize();
}

uint32 CResizeResolutionDialog::GetSize() const
{
	const int index = m_pResolution->currentIndex();
	return index >= 0 ? m_pResolution->itemData(index).toUInt() : m_initialSize;
}

void CResizeResolutionDialog::SelectInitialSize()
{
	const int index = m_pResolution->findData(m_initialSize);
	m_pResolution->setCurrentIndex(index >= 0 ? index : 0);
}
