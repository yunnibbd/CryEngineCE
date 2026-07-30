// Copyright 2004-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "TerrainFormulaDlg.h"

#include <QDialogButtonBox>
#include <QDoubleValidator>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QMessageBox>
#include <QShowEvent>
#include <QVBoxLayout>

namespace
{
QDoubleValidator* CreateValidator(double minimum, double maximum, QObject* pParent)
{
	auto* pValidator = new QDoubleValidator(minimum, maximum, 12, pParent);
	pValidator->setLocale(QLocale::c());
	pValidator->setNotation(QDoubleValidator::StandardNotation);
	return pValidator;
}
}

CTerrainFormulaDlg::CTerrainFormulaDlg(QWidget* pParent)
	: QDialog(pParent)
	, m_dParam1(0.0)
	, m_dParam2(0.0)
	, m_dParam3(0.0)
	, m_pParam1(new QLineEdit(this))
	, m_pParam2(new QLineEdit(this))
	, m_pParam3(new QLineEdit(this))
{
	setWindowTitle(tr("Terrain Formula Modifier"));
	m_pParam1->setValidator(CreateValidator(0.0, 10.0, m_pParam1));
	m_pParam2->setValidator(CreateValidator(1.0, 5000.0, m_pParam2));
	m_pParam3->setValidator(CreateValidator(0.0, 128.0, m_pParam3));

	auto* pFormulaLayout = new QHBoxLayout;
	pFormulaLayout->addWidget(new QLabel(tr("fCurHeight = fCurHeight * (1.0 + fabs(fCurHeight) *"), this));
	pFormulaLayout->addWidget(m_pParam1);
	pFormulaLayout->addWidget(new QLabel(QStringLiteral(") /"), this));
	pFormulaLayout->addWidget(m_pParam2);
	pFormulaLayout->addWidget(new QLabel(QStringLiteral("+"), this));
	pFormulaLayout->addWidget(m_pParam3);

	auto* pButtons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
	connect(pButtons, &QDialogButtonBox::accepted, this, &CTerrainFormulaDlg::ApplyAndAccept);
	connect(pButtons, &QDialogButtonBox::rejected, this, &QDialog::reject);

	auto* pMainLayout = new QVBoxLayout(this);
	pMainLayout->addWidget(new QLabel(tr("fCurHeight -= fWaterLevel"), this));
	pMainLayout->addLayout(pFormulaLayout);
	pMainLayout->addWidget(new QLabel(tr("fCurHeight += fWaterLevel"), this));
	pMainLayout->addWidget(pButtons);
}

void CTerrainFormulaDlg::showEvent(QShowEvent* pEvent)
{
	QDialog::showEvent(pEvent);
	m_pParam1->setText(QString::number(m_dParam1, 'g', 12));
	m_pParam2->setText(QString::number(m_dParam2, 'g', 12));
	m_pParam3->setText(QString::number(m_dParam3, 'g', 12));
}

void CTerrainFormulaDlg::ApplyAndAccept()
{
	if (!m_pParam1->hasAcceptableInput() || !m_pParam2->hasAcceptableInput() || !m_pParam3->hasAcceptableInput())
	{
		QMessageBox::warning(this, tr("Invalid Parameters"),
			tr("Parameters must be within 0-10, 1-5000, and 0-128 respectively."));
		return;
	}

	m_dParam1 = QLocale::c().toDouble(m_pParam1->text());
	m_dParam2 = QLocale::c().toDouble(m_pParam2->text());
	m_dParam3 = QLocale::c().toDouble(m_pParam3->text());
	accept();
}
