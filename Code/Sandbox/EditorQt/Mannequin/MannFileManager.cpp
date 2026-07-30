// Copyright 2011-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "stdafx.h"
#include "MannFileManager.h"

#include "Helper/MannequinFileChangeWriter.h"
#include "MannequinDialog.h"

#include <Controls/QuestionDialog.h>
#include <CryGame/IGameFramework.h>
#include <ISourceControl.h>
#include <PathUtils.h>
#include <Util/FileUtil.h>

#include <QApplication>
#include <QClipboard>
#include <QDialogButtonBox>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QMenu>
#include <QPushButton>
#include <QTreeWidget>
#include <QVBoxLayout>

namespace
{
enum EFileReportColumn
{
	FileColumn_Status,
	FileColumn_File,
	FileColumn_Type,
};

struct SFileState
{
	bool checkedOut = false;
	bool inPak = false;
	bool readOnly = false;
};

string GetFullFileName(const SFileEntry& fileEntry)
{
	return PathUtil::GamePathToCryPakPath(fileEntry.filename.c_str(), true);
}

SFileState GetFileState(const SFileEntry& fileEntry)
{
	const string fullFileName = GetFullFileName(fileEntry);
	const uint32 attributes = CFileUtil::GetAttributes(fullFileName.c_str());
	SFileState state;
	state.checkedOut = (attributes & SCC_FILE_ATTRIBUTE_MANAGED) && (attributes & SCC_FILE_ATTRIBUTE_CHECKEDOUT);
	state.inPak = !state.checkedOut && (attributes & SCC_FILE_ATTRIBUTE_INPAK);
	state.readOnly = !state.checkedOut && !state.inPak && (attributes & SCC_FILE_ATTRIBUTE_READONLY);
	return state;
}

QString GetStatusText(const SFileState& state)
{
	if (state.checkedOut)
		return QObject::tr("Checked Out");
	if (state.inPak)
		return QObject::tr("In PAK File");
	if (state.readOnly)
		return QObject::tr("Read-Only");
	return QObject::tr("Writeable");
}
}

CMannFileManager::CMannFileManager(CMannequinFileChangeWriter& fileChangeWriter, bool bChangedFilesMode)
	: CEditorDialog(QStringLiteral("MannequinFileManager"))
	, m_fileChangeWriter(fileChangeWriter)
	, m_pFileTree(new QTreeWidget(this))
	, m_pAddButton(new QPushButton(tr("Add To Source Control"), this))
	, m_pCheckOutButton(new QPushButton(tr("Check Out Selected Files"), this))
	, m_pUndoButton(nullptr)
	, m_pSaveButton(new QPushButton(bChangedFilesMode ? tr("Overwrite Local Files") : tr("Save"), this))
	, m_bSourceControlAvailable(GetIEditorImpl()->IsSourceControlAvailable())
	, m_bInChangedFileMode(bChangedFilesMode)
{
	setWindowTitle(m_bInChangedFileMode ? tr("Local Mannequin files have changed") : tr("Mannequin File Manager"));
	resize(760, 420);

	auto* pRefreshButton = new QPushButton(tr("Refresh"), this);
	auto* pTopButtons = new QHBoxLayout;
	pTopButtons->addWidget(pRefreshButton);
	pTopButtons->addStretch(1);
	pTopButtons->addWidget(m_pAddButton);
	pTopButtons->addWidget(m_pCheckOutButton);
	if (!m_bInChangedFileMode)
	{
		m_pUndoButton = new QPushButton(tr("Undo Changes to Selected Files"), this);
		pTopButtons->addWidget(m_pUndoButton);
	}

	m_pFileTree->setColumnCount(3);
	m_pFileTree->setHeaderLabels({ tr("Status"), tr("File"), tr("Type") });
	m_pFileTree->setSelectionMode(QAbstractItemView::ExtendedSelection);
	m_pFileTree->setSelectionBehavior(QAbstractItemView::SelectRows);
	m_pFileTree->setRootIsDecorated(false);
	m_pFileTree->setAlternatingRowColors(true);
	m_pFileTree->setSortingEnabled(true);
	m_pFileTree->setContextMenuPolicy(Qt::CustomContextMenu);
	m_pFileTree->header()->setSectionResizeMode(FileColumn_Status, QHeaderView::ResizeToContents);
	m_pFileTree->header()->setSectionResizeMode(FileColumn_File, QHeaderView::Stretch);
	m_pFileTree->header()->setSectionResizeMode(FileColumn_Type, QHeaderView::ResizeToContents);

	auto* pCancelButton = new QPushButton(tr("Cancel"), this);
	auto* pBottomButtons = new QHBoxLayout;
	if (m_bInChangedFileMode)
	{
		auto* pReloadAllButton = new QPushButton(tr("Reload All Files"), this);
		pBottomButtons->addWidget(pReloadAllButton);
		connect(pReloadAllButton, &QPushButton::clicked, this, &CMannFileManager::OnReloadAllFiles);
	}
	pBottomButtons->addStretch(1);
	pBottomButtons->addWidget(m_pSaveButton);
	pBottomButtons->addWidget(pCancelButton);

	auto* pLayout = new QVBoxLayout(this);
	pLayout->addLayout(pTopButtons);
	pLayout->addWidget(m_pFileTree, 1);
	pLayout->addLayout(pBottomButtons);

	m_pAddButton->setVisible(m_bSourceControlAvailable);
	m_pCheckOutButton->setVisible(m_bSourceControlAvailable);

	connect(pRefreshButton, &QPushButton::clicked, this, &CMannFileManager::OnRefresh);
	connect(m_pAddButton, &QPushButton::clicked, this, &CMannFileManager::OnAddToSourceControl);
	connect(m_pCheckOutButton, &QPushButton::clicked, this, &CMannFileManager::OnCheckOutSelection);
	if (m_pUndoButton)
		connect(m_pUndoButton, &QPushButton::clicked, this, &CMannFileManager::OnUndoSelection);
	connect(m_pSaveButton, &QPushButton::clicked, this, &CMannFileManager::OnSaveFiles);
	connect(pCancelButton, &QPushButton::clicked, this, &QDialog::reject);
	connect(m_pFileTree, &QTreeWidget::itemSelectionChanged, this, &CMannFileManager::SetButtonStates);
	connect(m_pFileTree, &QWidget::customContextMenuRequested, this, &CMannFileManager::ShowContextMenu);
}

int CMannFileManager::DoModal()
{
	UpdateFileRecords();
	return exec() == QDialog::Accepted ? IDOK : IDCANCEL;
}

std::vector<size_t> CMannFileManager::GetSelectedFileIndices() const
{
	std::vector<size_t> indices;
	for (QTreeWidgetItem* pItem : m_pFileTree->selectedItems())
		indices.push_back(static_cast<size_t>(pItem->data(FileColumn_Status, Qt::UserRole).toULongLong()));
	return indices;
}

void CMannFileManager::SetButtonStates()
{
	const std::vector<size_t> selectedIndices = GetSelectedFileIndices();
	bool partlyReadOnly = false;
	bool selectionPartlyInPak = false;

	const size_t fileCount = m_fileChangeWriter.GetModifiedFilesCount();
	for (size_t index = 0; index < fileCount; ++index)
	{
		const SFileState state = GetFileState(m_fileChangeWriter.GetModifiedFileEntry(index));
		partlyReadOnly |= state.readOnly;
	}
	for (size_t index : selectedIndices)
	{
		if (index < fileCount)
			selectionPartlyInPak |= GetFileState(m_fileChangeWriter.GetModifiedFileEntry(index)).inPak;
	}

	const bool hasSelection = !selectedIndices.empty();
	if (m_pUndoButton)
		m_pUndoButton->setEnabled(hasSelection);
	m_pAddButton->setEnabled(hasSelection && !selectionPartlyInPak && m_bSourceControlAvailable);
	m_pCheckOutButton->setEnabled(hasSelection && !selectionPartlyInPak && m_bSourceControlAvailable);
	m_pSaveButton->setEnabled(!partlyReadOnly);
}

void CMannFileManager::UpdateFileRecords()
{
	ReloadFileRecords();
	SetButtonStates();
}

void CMannFileManager::ReloadFileRecords()
{
	m_pFileTree->setSortingEnabled(false);
	m_pFileTree->clear();

	const size_t fileCount = m_fileChangeWriter.GetModifiedFilesCount();
	for (size_t index = 0; index < fileCount; ++index)
	{
		const SFileEntry& fileEntry = m_fileChangeWriter.GetModifiedFileEntry(index);
		const SFileState state = GetFileState(fileEntry);
		auto* pItem = new QTreeWidgetItem(m_pFileTree, {
			GetStatusText(state),
			QString::fromLocal8Bit(fileEntry.filename.c_str()),
			QString::fromLocal8Bit(fileEntry.typeDesc.c_str()) });
		pItem->setData(FileColumn_Status, Qt::UserRole, QVariant::fromValue<qulonglong>(index));
		if (state.readOnly || state.inPak)
			pItem->setForeground(FileColumn_Status, palette().brush(QPalette::Disabled, QPalette::Text));
	}

	m_pFileTree->setSortingEnabled(true);
	m_pFileTree->sortItems(FileColumn_Type, Qt::AscendingOrder);
}

void CMannFileManager::OnAddToSourceControl()
{
	if (!m_bSourceControlAvailable)
		return;

	const size_t fileCount = m_fileChangeWriter.GetModifiedFilesCount();
	for (size_t index : GetSelectedFileIndices())
	{
		if (index >= fileCount)
			continue;
		const SFileEntry& fileEntry = m_fileChangeWriter.GetModifiedFileEntry(index);
		const string fullFileName = GetFullFileName(fileEntry);
		if (GetFileState(fileEntry).inPak)
			continue;
		if (!CFileUtil::FileExists(fullFileName))
			m_fileChangeWriter.WriteNewFile(fileEntry.filename);
		if (!CFileUtil::AddFileToSourceControl(fullFileName.c_str()))
			CryWarning(VALIDATOR_MODULE_EDITOR, VALIDATOR_ERROR, "Failed to add the file \"%s\" to Source Control", fileEntry.filename.c_str());
	}
	UpdateFileRecords();
}

void CMannFileManager::OnCheckOutSelection()
{
	if (!m_bSourceControlAvailable)
		return;

	const size_t fileCount = m_fileChangeWriter.GetModifiedFilesCount();
	for (size_t index : GetSelectedFileIndices())
	{
		if (index >= fileCount)
			continue;
		const SFileEntry& fileEntry = m_fileChangeWriter.GetModifiedFileEntry(index);
		const SFileState state = GetFileState(fileEntry);
		const string fullFileName = GetFullFileName(fileEntry);
		if (!state.checkedOut && !state.inPak && !CFileUtil::CheckoutFile(fullFileName.c_str()))
			CryWarning(VALIDATOR_MODULE_EDITOR, VALIDATOR_ERROR, "Failed to checkout file \"%s\"", fileEntry.filename.c_str());
	}
	UpdateFileRecords();
}

void CMannFileManager::OnUndoSelection()
{
	std::vector<string> filenames;
	const size_t fileCount = m_fileChangeWriter.GetModifiedFilesCount();
	for (size_t index : GetSelectedFileIndices())
	{
		if (index < fileCount)
			filenames.push_back(m_fileChangeWriter.GetModifiedFileEntry(index).filename);
	}
	for (const string& filename : filenames)
		m_fileChangeWriter.UndoModifiedFile(filename);

	UpdateFileRecords();
	if (m_fileChangeWriter.GetModifiedFilesCount() == 0)
		accept();
}

void CMannFileManager::OnReloadAllFiles()
{
	IAnimationDatabaseManager& manager = gEnv->pGameFramework->GetMannequinInterface().GetAnimationDatabaseManager();
	manager.ReloadAll();

	if (CMannequinDialog* pMannequinDialog = CMannequinDialog::GetCurrentInstance())
	{
		pMannequinDialog->LoadNewPreviewFile(nullptr);
		pMannequinDialog->StopEditingFragment();
	}
	accept();
}

void CMannFileManager::OnRefresh()
{
	UpdateFileRecords();
	if (m_fileChangeWriter.GetModifiedFilesCount() == 0)
		accept();
}

void CMannFileManager::OnSaveFiles()
{
	QStringList filesInPaks;
	const size_t fileCount = m_fileChangeWriter.GetModifiedFilesCount();
	for (size_t index = 0; index < fileCount; ++index)
	{
		const SFileEntry& fileEntry = m_fileChangeWriter.GetModifiedFileEntry(index);
		if (GetFileState(fileEntry).inPak)
			filesInPaks.push_back(QString::fromLocal8Bit(fileEntry.filename.GetString()));
	}

	if (!filesInPaks.empty())
	{
		const QString message = tr("The following files are being edited directly from the PAK files\n"
		                           "and will need to be manually merged in Perforce:\n\n%1\n\n"
		                           "Would you like to continue?").arg(filesInPaks.join(QLatin1Char('\n')));
		if (CQuestionDialog::SQuestion(tr("CryMannequin"), message, QDialogButtonBox::Yes | QDialogButtonBox::No,
		                               QDialogButtonBox::No, this) != QDialogButtonBox::Yes)
			return;
	}

	m_fileChangeWriter.WriteModifiedFiles();
	accept();
}

void CMannFileManager::ShowContextMenu(const QPoint& point)
{
	QMenu menu(this);
	QAction* pAdd = menu.addAction(tr("Add To Source Control"));
	QAction* pCheckOut = menu.addAction(tr("Check Out Selected Files"));
	QAction* pUndo = m_pUndoButton ? menu.addAction(tr("Undo Changes to Selected Files")) : nullptr;
	menu.addSeparator();
	QAction* pCopy = menu.addAction(tr("Copy File Names"));

	pAdd->setEnabled(m_pAddButton->isEnabled());
	pCheckOut->setEnabled(m_pCheckOutButton->isEnabled());
	if (pUndo)
		pUndo->setEnabled(m_pUndoButton->isEnabled());
	pCopy->setEnabled(!GetSelectedFileIndices().empty());

	QAction* pSelected = menu.exec(m_pFileTree->viewport()->mapToGlobal(point));
	if (pSelected == pAdd)
		OnAddToSourceControl();
	else if (pSelected == pCheckOut)
		OnCheckOutSelection();
	else if (pSelected == pUndo)
		OnUndoSelection();
	else if (pSelected == pCopy)
	{
		QStringList filenames;
		const size_t fileCount = m_fileChangeWriter.GetModifiedFilesCount();
		for (size_t index : GetSelectedFileIndices())
		{
			if (index < fileCount)
				filenames.push_back(QString::fromLocal8Bit(m_fileChangeWriter.GetModifiedFileEntry(index).filename.GetString()));
		}
		QApplication::clipboard()->setText(filenames.join(QLatin1Char('\n')));
	}
}
