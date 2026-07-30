// Copyright 2011-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "stdafx.h"
#include "MannErrorReportDialog.h"
#include "Mannequin/MannequinDialog.h"
#include "Util/Mailer.h"
#include "GameEngine.h"
#include "LogFile.h"

#include <CryGame/IGameFramework.h>
#include <ICryMannequinEditor.h>

#include <QApplication>
#include <QClipboard>
#include <QBrush>
#include <QColor>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QMenu>
#include <QMessageBox>
#include <QPushButton>
#include <QTreeWidget>
#include <QVBoxLayout>

string CMannErrorRecord::GetErrorText()
{
	string text;
	text.Format("[%2d]\t%s", count, error.c_str());
	text.TrimRight();
	text += file.empty() ? string("\t ") : string("\t") + file;
	return text;
}

CMannErrorReportDialog::CMannErrorReportDialog(QWidget* pParent)
	: QWidget(pParent)
	, m_pReport(new QTreeWidget(this))
	, m_contexts(CMannequinDialog::GetCurrentInstance() ? CMannequinDialog::GetCurrentInstance()->Contexts() : nullptr)
{
	auto* pSelectAll = new QPushButton(tr("Select All"), this);
	auto* pClearSelection = new QPushButton(tr("Clear Selection"), this);
	auto* pCheck = new QPushButton(tr("Check"), this);
	auto* pDelete = new QPushButton(tr("Delete Fragments"), this);
	auto* pButtons = new QHBoxLayout;
	pButtons->addWidget(pSelectAll);
	pButtons->addWidget(pClearSelection);
	pButtons->addStretch(1);
	pButtons->addWidget(pCheck);
	pButtons->addWidget(pDelete);

	m_pReport->setColumnCount(9);
	m_pReport->setHeaderLabels({ tr("Sel"), tr("Severity"), tr("Frag"), tr("Tags"), tr("FragTo"), tr("TagsTo"), tr("Type"), tr("Text"), tr("File") });
	m_pReport->setSelectionMode(QAbstractItemView::ExtendedSelection);
	m_pReport->setSortingEnabled(true);
	m_pReport->setContextMenuPolicy(Qt::CustomContextMenu);
	m_pReport->installEventFilter(this);
	m_pReport->header()->setSectionResizeMode(QHeaderView::ResizeToContents);
	m_pReport->header()->setSectionResizeMode(7, QHeaderView::Stretch);

	auto* pLayout = new QVBoxLayout(this);
	pLayout->setContentsMargins(4, 4, 4, 4);
	pLayout->addLayout(pButtons);
	pLayout->addWidget(m_pReport, 1);

	connect(pSelectAll, &QPushButton::clicked, this, [this]() { SelectAllErrors(true); });
	connect(pClearSelection, &QPushButton::clicked, this, [this]() { SelectAllErrors(false); });
	connect(pCheck, &QPushButton::clicked, this, []() { CMannequinDialog::GetCurrentInstance()->Validate(); });
	connect(pDelete, &QPushButton::clicked, this, &CMannErrorReportDialog::DeleteSelectedFragments);
	connect(m_pReport, &QTreeWidget::itemDoubleClicked, this, [this](QTreeWidgetItem* pItem, int) { OpenSelectedError(pItem); });
	connect(m_pReport, &QWidget::customContextMenuRequested, this, &CMannErrorReportDialog::ShowContextMenu);
}

CMannErrorReportDialog::~CMannErrorReportDialog() = default;

void CMannErrorReportDialog::AddError(const CMannErrorRecord& error)
{
	m_errorRecords.push_back(error);
}

void CMannErrorReportDialog::Clear()
{
	m_errorRecords.clear();
	m_pReport->clear();
}

void CMannErrorReportDialog::Refresh()
{
	ReloadErrors();
}

void CMannErrorReportDialog::ReloadErrors()
{
	m_contexts = CMannequinDialog::GetCurrentInstance() ? CMannequinDialog::GetCurrentInstance()->Contexts() : nullptr;
	m_pReport->setSortingEnabled(false);
	m_pReport->clear();
	const char* errorTypes[] = { "None", "Fragment", "Transition" };
	for (int index = 0; index < m_errorRecords.size(); ++index)
	{
		const CMannErrorRecord& error = m_errorRecords[index];
		const char* fragmentName = "None";
		const char* fragmentNameTo = "";
		char tags[512] = "";
		char tagsTo[512] = "";
		if (m_contexts && m_contexts->m_controllerDef)
		{
			fragmentName = error.fragmentID == FRAGMENT_ID_INVALID
				? (error.type == SMannequinErrorReport::Blend ? "Any" : "None")
				: m_contexts->m_controllerDef->m_fragmentIDs.GetTagName(error.fragmentID);
			MannUtils::FlagsToTagList(tags, sizeof(tags), error.tagState, error.fragmentID, *m_contexts->m_controllerDef, "");
			if (error.type == SMannequinErrorReport::Blend)
			{
				fragmentNameTo = error.fragmentIDTo == FRAGMENT_ID_INVALID ? "Any" : m_contexts->m_controllerDef->m_fragmentIDs.GetTagName(error.fragmentIDTo);
				MannUtils::FlagsToTagList(tagsTo, sizeof(tagsTo), error.tagStateTo, error.fragmentIDTo, *m_contexts->m_controllerDef, "");
			}
		}

		const char* severity = error.severity == CMannErrorRecord::ESEVERITY_ERROR ? "Error"
			: error.severity == CMannErrorRecord::ESEVERITY_WARNING ? "Warning" : "Info";
		auto* pItem = new QTreeWidgetItem(m_pReport, {
			QString(), QString::fromLatin1(severity), QString::fromUtf8(fragmentName), QString::fromUtf8(tags),
			QString::fromUtf8(fragmentNameTo), QString::fromUtf8(tagsTo), QString::fromLatin1(errorTypes[error.type]),
			QString::fromUtf8(error.error.c_str()), QString::fromUtf8(error.file.c_str()) });
		pItem->setCheckState(0, Qt::Unchecked);
		pItem->setData(0, Qt::UserRole, index);
		if (error.severity == CMannErrorRecord::ESEVERITY_ERROR)
			pItem->setForeground(1, QBrush(Qt::red));
		else if (error.severity == CMannErrorRecord::ESEVERITY_WARNING)
			pItem->setForeground(1, QBrush(QColor(220, 170, 0)));
	}
	m_pReport->setSortingEnabled(true);
}

void CMannErrorReportDialog::SelectAllErrors(bool selected)
{
	for (int i = 0; i < m_pReport->topLevelItemCount(); ++i)
		m_pReport->topLevelItem(i)->setCheckState(0, selected ? Qt::Checked : Qt::Unchecked);
}

void CMannErrorReportDialog::DeleteSelectedFragments()
{
	std::vector<CMannErrorRecord*> records;
	for (int i = 0; i < m_pReport->topLevelItemCount(); ++i)
	{
		QTreeWidgetItem* pItem = m_pReport->topLevelItem(i);
		if (pItem->checkState(0) == Qt::Checked)
		{
			const int index = pItem->data(0, Qt::UserRole).toInt();
			if (index >= 0 && index < m_errorRecords.size())
				records.push_back(&m_errorRecords[index]);
		}
	}
	if (records.empty())
		return;
	if (!m_contexts)
		return;
	if (QMessageBox::question(this, tr("Delete Fragments?"), tr("Delete all %1 selected fragments?").arg(records.size())) != QMessageBox::Yes)
		return;

	std::sort(records.begin(), records.end(), [](const CMannErrorRecord* a, const CMannErrorRecord* b) { return a->fragOptionID > b->fragOptionID; });
	for (CMannErrorRecord* pError : records)
	{
		for (const SScopeContextData& context : m_contexts->m_contextData)
		{
			IAnimationDatabase* pDatabase = context.database;
			if (pDatabase && pError->file == pDatabase->GetFilename())
			{
				gEnv->pGameFramework->GetMannequinInterface().GetMannequinEditorManager()->DeleteFragmentEntry(
					pDatabase, pError->fragmentID, pError->tagState, pError->fragOptionID);
				break;
			}
		}
	}
	CMannequinDialog::GetCurrentInstance()->Validate();
}

void CMannErrorReportDialog::OpenSelectedError(QTreeWidgetItem* pItem)
{
	if (!pItem)
		return;
	const int index = pItem->data(0, Qt::UserRole).toInt();
	if (index < 0 || index >= m_errorRecords.size())
		return;
	CMannErrorRecord& error = m_errorRecords[index];
	if (error.fragmentID != FRAGMENT_ID_INVALID && error.contextDef)
		CMannequinDialog::GetCurrentInstance()->EditFragment(error.fragmentID, error.tagState, error.contextDef->contextID);
}

bool CMannErrorReportDialog::eventFilter(QObject* pObject, QEvent* pEvent)
{
	if (pObject == m_pReport && pEvent->type() == QEvent::KeyPress)
	{
		auto* pKeyEvent = static_cast<QKeyEvent*>(pEvent);
		if (pKeyEvent->matches(QKeySequence::Copy))
		{
			CopyToClipboard();
			return true;
		}
		if (pKeyEvent->key() == Qt::Key_Space)
		{
			const QList<QTreeWidgetItem*> selected = m_pReport->selectedItems();
			if (!selected.empty())
			{
				const Qt::CheckState state = selected.front()->checkState(0) == Qt::Checked ? Qt::Unchecked : Qt::Checked;
				for (QTreeWidgetItem* pItem : selected)
					pItem->setCheckState(0, state);
			}
			return true;
		}
	}
	return QWidget::eventFilter(pObject, pEvent);
}

void CMannErrorReportDialog::CopyToClipboard()
{
	QStringList lines;
	for (QTreeWidgetItem* pItem : m_pReport->selectedItems())
	{
		const int index = pItem->data(0, Qt::UserRole).toInt();
		if (index >= 0 && index < m_errorRecords.size())
			lines.push_back(QString::fromUtf8(m_errorRecords[index].GetErrorText().c_str()));
	}
	if (!lines.empty())
		QApplication::clipboard()->setText(lines.join(QStringLiteral("\r\n")));
}

void CMannErrorReportDialog::ShowContextMenu(const QPoint& point)
{
	QMenu menu(this);
	menu.addAction(tr("Copy Warning(s) To Clipboard"), this, &CMannErrorReportDialog::CopyToClipboard);
	menu.addAction(tr("E-mail Error Report"), this, &CMannErrorReportDialog::SendInMail);
	menu.addAction(tr("Open in Excel"), this, &CMannErrorReportDialog::OpenInExcel);
	menu.exec(m_pReport->viewport()->mapToGlobal(point));
}

void CMannErrorReportDialog::SendInMail()
{
	string message;
	for (CMannErrorRecord& error : m_errorRecords)
		message += error.GetErrorText() + "\n";
	std::vector<const char*> recipients;
	string subject;
	subject.Format("Level %s Error Report", GetIEditorImpl()->GetGameEngine()->GetLevelName());
	CMailer::SendMail(subject.c_str(), message.c_str(), recipients, recipients, true);
}

void CMannErrorReportDialog::OpenInExcel()
{
	const string levelName = PathUtil::GetFileName(GetIEditorImpl()->GetGameEngine()->GetLevelName());
	string filename;
	filename.Format("ErrorList_%s.csv", levelName.c_str());
	FILE* pFile = fopen(filename.c_str(), "wt");
	if (!pFile)
	{
		Warning("Failed to save %s", filename.c_str());
		return;
	}
	for (CMannErrorRecord& error : m_errorRecords)
	{
		string text = error.GetErrorText();
		text.Replace(',', '.');
		text.Replace('\t', ',');
		fprintf(pFile, "%s\n", text.c_str());
	}
	fclose(pFile);
	ShellExecute(nullptr, "open", filename.c_str(), nullptr, nullptr, SW_SHOW);
}
