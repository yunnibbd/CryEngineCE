// Copyright 2006-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "stdafx.h"
#include "ReportDialog.h"

#include <QCloseEvent>
#include <QHash>
#include <QHeaderView>
#include <QSettings>
#include <QTableWidget>
#include <QVBoxLayout>

CReportDialog::CReportDialog(const char* title, QWidget* pParent)
	: CEditorDialog(QStringLiteral("FacialReport"), pParent)
	, m_pReport(new QTableWidget(this))
	, m_title(title ? title : "")
{
	m_profileTitle = m_title;
	m_profileTitle.replace(' ', '_');
	setWindowTitle(QString::fromLocal8Bit(m_title.c_str()));
	m_pReport->setEditTriggers(QAbstractItemView::NoEditTriggers);
	m_pReport->setSelectionBehavior(QAbstractItemView::SelectRows);
	m_pReport->setSelectionMode(QAbstractItemView::ExtendedSelection);
	m_pReport->setAlternatingRowColors(true);
	m_pReport->verticalHeader()->setVisible(false);
	m_pReport->horizontalHeader()->setSectionsMovable(true);

	auto* pLayout = new QVBoxLayout;
	pLayout->setContentsMargins(0, 0, 0, 0);
	pLayout->addWidget(m_pReport);
	setLayout(pLayout);
	resize(840, 520);
}

void CReportDialog::Open(CReport* report)
{
	Load(report);
	show();
	raise();
	activateWindow();
}

void CReportDialog::Close()
{
	close();
}

void CReportDialog::closeEvent(QCloseEvent* pEvent)
{
	SaveHeaderState();
	CEditorDialog::closeEvent(pEvent);
}

void CReportDialog::RestoreHeaderState()
{
	QSettings settings;
	const QString key = QStringLiteral("FacialEditor/Reports/%1/HeaderState")
		.arg(QString::fromLocal8Bit(m_profileTitle.c_str()));
	const QByteArray state = settings.value(key).toByteArray();
	if (!state.isEmpty())
		m_pReport->horizontalHeader()->restoreState(state);
}

void CReportDialog::SaveHeaderState() const
{
	QSettings settings;
	const QString key = QStringLiteral("FacialEditor/Reports/%1/HeaderState")
		.arg(QString::fromLocal8Bit(m_profileTitle.c_str()));
	settings.setValue(key, m_pReport->horizontalHeader()->saveState());
}

void CReportDialog::Load(CReport* report)
{
	QHash<QString, int> columnMap;
	QStringList columnDescriptions;
	for (int recordIndex = 0; report && recordIndex < report->GetRecordCount(); ++recordIndex)
	{
		IReportRecord* record = report->GetRecord(recordIndex);
		for (int fieldIndex = 0; record && fieldIndex < record->GetFieldCount(); ++fieldIndex)
		{
			const char* szDescription = record->GetFieldDescription(fieldIndex);
			if (!szDescription)
				continue;
			const QString description = QString::fromLocal8Bit(szDescription);
			const QString key = description.toCaseFolded();
			if (!columnMap.contains(key))
			{
				columnMap.insert(key, columnDescriptions.size());
				columnDescriptions.push_back(description);
			}
		}
	}

	m_pReport->clear();
	m_pReport->setColumnCount(columnDescriptions.size());
	m_pReport->setHorizontalHeaderLabels(columnDescriptions);
	m_pReport->setRowCount(report ? report->GetRecordCount() : 0);

	for (int recordIndex = 0; report && recordIndex < report->GetRecordCount(); ++recordIndex)
	{
		IReportRecord* record = report->GetRecord(recordIndex);
		for (int fieldIndex = 0; record && fieldIndex < record->GetFieldCount(); ++fieldIndex)
		{
			const char* szDescription = record->GetFieldDescription(fieldIndex);
			const char* szText = record->GetFieldText(fieldIndex);
			if (!szDescription || !szText)
				continue;
			const int column = columnMap.value(QString::fromLocal8Bit(szDescription).toCaseFolded(), -1);
			if (column >= 0)
				m_pReport->setItem(recordIndex, column, new QTableWidgetItem(QString::fromLocal8Bit(szText)));
		}
	}

	m_pReport->resizeColumnsToContents();
	RestoreHeaderState();
}
