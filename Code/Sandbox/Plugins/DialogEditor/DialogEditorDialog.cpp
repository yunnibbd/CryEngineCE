// Copyright 2006-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"

#include "DialogEditorDialog.h"
#include "DialogManager.h"

#include "Controls/QuestionDialog.h"

#include <ISourceControl.h>
#include <CryIcon.h>

#include <QBrush>
#include <QFile>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLineEdit>
#include <QMenu>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSettings>
#include <QSignalBlocker>
#include <QSplitter>
#include <QStyle>
#include <QTimer>
#include <QToolBar>
#include <QTreeWidgetItemIterator>
#include <QVBoxLayout>

#define DE_USE_SOURCE_CONTROL

namespace
{
enum EDialogTreeRole
{
	DialogTreeRole_IsGroup = Qt::UserRole,
	DialogTreeRole_GroupName,
	DialogTreeRole_ScriptName,
};

QString ToQString(const string& value)
{
	return QString::fromLocal8Bit(value.c_str());
}

string ToString(const QString& value)
{
	return value.toLocal8Bit().constData();
}

bool PromptText(QWidget* pParent, const QString& title, const QString& label, const QString& initialValue, QString& result)
{
	bool accepted = false;
	const QString value = QInputDialog::getText(pParent, title, label, QLineEdit::Normal, initialValue, &accepted).trimmed();
	if (!accepted || value.isEmpty())
		return false;
	result = value;
	return true;
}
}

CDialogFolderCtrl::CDialogFolderCtrl(QWidget* pParent)
	: QTreeWidget(pParent)
	, m_pDialog(nullptr)
{
	setHeaderHidden(true);
	setSelectionMode(QAbstractItemView::SingleSelection);
	setContextMenuPolicy(Qt::CustomContextMenu);
	setUniformRowHeights(true);
	setSortingEnabled(true);

	connect(this, &QTreeWidget::itemSelectionChanged, this, &CDialogFolderCtrl::OnSelectionChanged);
	connect(this, &QTreeWidget::itemExpanded, this, &CDialogFolderCtrl::UpdateChildren);
	connect(this, &QTreeWidget::customContextMenuRequested, this, &CDialogFolderCtrl::OnContextMenu);
}

CDialogFolderCtrl::~CDialogFolderCtrl() = default;

void CDialogFolderCtrl::UpdateChildren(QTreeWidgetItem* pItem)
{
	if (!pItem)
		return;
	setUpdatesEnabled(false);
	for (int i = 0; i < pItem->childCount(); ++i)
	{
		QTreeWidgetItem* pChild = pItem->child(i);
		if (!pChild->data(0, DialogTreeRole_IsGroup).toBool())
			UpdateSCStatus(pChild, nullptr, true);
	}
	setUpdatesEnabled(true);
}

void CDialogFolderCtrl::Reload()
{
	if (!m_pDialog)
		return;

	std::map<QString, QTreeWidgetItem*> groupMap;
	QSignalBlocker blocker(this);
	setUpdatesEnabled(false);
	clear();

	const TEditorDialogScriptMap& scripts = m_pDialog->GetManager()->GetAllScripts();
	for (const auto& scriptPair : scripts)
	{
		CEditorDialogScript* pScript = scriptPair.second;
		const QString fullName = QString::fromLocal8Bit(pScript->GetID().c_str());
		QString groupPath;
		QTreeWidgetItem* pParent = nullptr;

		int separator = fullName.indexOf('.');
		int start = 0;
		while (separator >= 0)
		{
			const QString groupName = fullName.mid(start, separator - start);
			if (!groupPath.isEmpty())
				groupPath += ".";
			groupPath += groupName;

			auto groupIt = groupMap.find(groupPath);
			QTreeWidgetItem* pGroup = groupIt != groupMap.end() ? groupIt->second : nullptr;
			if (!pGroup)
			{
				pGroup = pParent ? new QTreeWidgetItem(pParent) : new QTreeWidgetItem(this);
				pGroup->setText(0, groupName);
				pGroup->setIcon(0, style()->standardIcon(QStyle::SP_DirIcon));
				pGroup->setData(0, DialogTreeRole_IsGroup, true);
				pGroup->setData(0, DialogTreeRole_GroupName, groupPath);
				groupMap[groupPath] = pGroup;
			}
			pParent = pGroup;
			start = separator + 1;
			separator = fullName.indexOf('.', start);
		}

		const QString shortName = fullName.mid(start);
		auto* pItem = pParent ? new QTreeWidgetItem(pParent) : new QTreeWidgetItem(this);
		pItem->setText(0, shortName);
		pItem->setData(0, DialogTreeRole_IsGroup, false);
		pItem->setData(0, DialogTreeRole_GroupName, groupPath);
		pItem->setData(0, DialogTreeRole_ScriptName, QString::fromLocal8Bit(pScript->GetID().c_str()));
		UpdateSCStatus(pItem, pScript);
	}

	sortItems(0, Qt::AscendingOrder);
	setUpdatesEnabled(true);
}

void CDialogFolderCtrl::UpdateSCStatus(QTreeWidgetItem* pItem, CEditorDialogScript* pScript, bool useCached)
{
	if (!pItem)
		return;
	if (pItem->data(0, DialogTreeRole_IsGroup).toBool())
	{
		pItem->setIcon(0, style()->standardIcon(QStyle::SP_DirIcon));
		return;
	}
	if (!pScript)
	{
		const QByteArray scriptName = pItem->data(0, DialogTreeRole_ScriptName).toString().toLocal8Bit();
		pScript = m_pDialog->GetManager()->GetScript(string(scriptName.constData()), false);
	}

	pItem->setIcon(0, style()->standardIcon(QStyle::SP_FileIcon));
	pItem->setForeground(0, QBrush());
	pItem->setToolTip(0, QString());
	if (!pScript)
		return;

	const uint32 attributes = m_pDialog->GetManager()->GetFileAttrs(pScript, !useCached);
	if (attributes & SCC_FILE_ATTRIBUTE_INPAK)
	{
		pItem->setForeground(0, QBrush(Qt::gray));
		pItem->setToolTip(0, tr("Dialog in pak (read only)"));
	}
	else if (attributes & SCC_FILE_ATTRIBUTE_CHECKEDOUT)
	{
		pItem->setForeground(0, QBrush(QColor(60, 180, 90)));
		pItem->setToolTip(0, tr("Checked out"));
	}
	else if ((attributes & SCC_FILE_ATTRIBUTE_MANAGED) && (attributes & SCC_FILE_ATTRIBUTE_NORMAL) && !(attributes & SCC_FILE_ATTRIBUTE_READONLY))
	{
		pItem->setForeground(0, QBrush(QColor(80, 150, 220)));
		pItem->setToolTip(0, tr("Managed; no checkout required"));
	}
	else if (attributes & SCC_FILE_ATTRIBUTE_MANAGED)
	{
		pItem->setForeground(0, QBrush(QColor(210, 120, 80)));
		pItem->setToolTip(0, tr("Managed and locked"));
	}
	else if (attributes & SCC_FILE_ATTRIBUTE_READONLY)
	{
		pItem->setForeground(0, QBrush(Qt::gray));
		pItem->setToolTip(0, tr("Read only"));
	}
	else
	{
		pItem->setToolTip(0, tr("Local file"));
	}
}

void CDialogFolderCtrl::OnSelectionChanged()
{
	QTreeWidgetItem* pItem = currentItem();
	if (pItem && !pItem->data(0, DialogTreeRole_IsGroup).toBool())
	{
		const QByteArray id = pItem->data(0, DialogTreeRole_ScriptName).toString().toLocal8Bit();
		m_pDialog->SetCurrentScript(string(id.constData()), false);
	}
}

string CDialogFolderCtrl::GetCurrentGroup()
{
	if (QTreeWidgetItem* pItem = currentItem())
		return ToString(pItem->data(0, DialogTreeRole_GroupName).toString());
	return "";
}

static QTreeWidgetItem* FindDialogTreeItem(QTreeWidget* pTree, const string& name)
{
	const QString itemName = ToQString(name);
	for (QTreeWidgetItemIterator it(pTree); *it; ++it)
	{
		if ((*it)->data(0, DialogTreeRole_ScriptName).toString() == itemName)
			return *it;
	}
	return nullptr;
}

void CDialogFolderCtrl::UpdateEntry(const string& entry)
{
	QTreeWidgetItem* pItem = FindDialogTreeItem(this, entry);
	if (pItem)
	{
		UpdateSCStatus(pItem);
		viewport()->update();
	}
}

void CDialogFolderCtrl::GotoEntry(const string& entry)
{
	QTreeWidgetItem* pItem = FindDialogTreeItem(this, entry);
	if (!pItem)
		return;
	for (QTreeWidgetItem* pParent = pItem->parent(); pParent; pParent = pParent->parent())
		pParent->setExpanded(true);
	setCurrentItem(pItem);
	scrollToItem(pItem);
}

void CDialogFolderCtrl::OnContextMenu(const QPoint& position)
{
	QTreeWidgetItem* pItem = itemAt(position);
	if (!pItem || pItem->data(0, DialogTreeRole_IsGroup).toBool())
		return;
	setCurrentItem(pItem);

	const QByteArray scriptId = pItem->data(0, DialogTreeRole_ScriptName).toString().toLocal8Bit();
	CEditorDialogScript* pScript = m_pDialog->GetManager()->GetScript(string(scriptId.constData()), false);
	if (!pScript)
		return;

	QMenu menu(this);
	QAction* pRename = nullptr;
	QAction* pDelete = nullptr;
	QAction* pAdd = nullptr;
	QAction* pCheckOut = nullptr;
	QAction* pCheckIn = nullptr;
	QAction* pUndoCheckOut = nullptr;
	QAction* pGetLatest = nullptr;
	QAction* pLocalEdit = nullptr;

	if (m_pDialog->GetManager()->CanModify(pScript))
	{
		pRename = menu.addAction(tr("Rename"));
		pDelete = menu.addAction(tr("Delete"));
		menu.addSeparator();
	}

	const uint32 attributes = m_pDialog->GetManager()->GetFileAttrs(pScript, false);
	if (attributes & SCC_FILE_ATTRIBUTE_INPAK)
	{
		QAction* pHeading = menu.addAction(tr("Dialog In Pak (Read Only)"));
		pHeading->setEnabled(false);
		if (attributes & SCC_FILE_ATTRIBUTE_MANAGED)
			pGetLatest = menu.addAction(tr("Get Latest Version"));
		else
			pLocalEdit = menu.addAction(tr("Local Edit"));
	}
	else
	{
		QAction* pHeading = menu.addAction(tr("Source Control"));
		pHeading->setEnabled(false);
		if (!(attributes & SCC_FILE_ATTRIBUTE_MANAGED))
			pAdd = menu.addAction(tr("Add To Source Control"));
		else
		{
			if (attributes & SCC_FILE_ATTRIBUTE_READONLY)
				pCheckOut = menu.addAction(tr("Check Out"));
			if (attributes & SCC_FILE_ATTRIBUTE_CHECKEDOUT)
			{
				pCheckIn = menu.addAction(tr("Check In"));
				pUndoCheckOut = menu.addAction(tr("Undo Check Out"));
			}
			if ((attributes & SCC_FILE_ATTRIBUTE_NORMAL) && !(attributes & SCC_FILE_ATTRIBUTE_CHECKEDOUT) && !(attributes & SCC_FILE_ATTRIBUTE_READONLY))
				pCheckIn = menu.addAction(tr("Check In"));
			pGetLatest = menu.addAction(tr("Get Latest Version"));
		}
	}

	QAction* pSelected = menu.exec(viewport()->mapToGlobal(position));
	if (pSelected == pRename)
		m_pDialog->OnRenameDialog();
	else if (pSelected == pDelete)
		m_pDialog->OnDelDialog();
	else if (pSelected == pAdd)
		m_pDialog->DoSourceControlOp(pScript, CDialogEditorDialog::ESCM_IMPORT);
	else if (pSelected == pCheckOut)
		m_pDialog->DoSourceControlOp(pScript, CDialogEditorDialog::ESCM_CHECKOUT);
	else if (pSelected == pCheckIn)
		m_pDialog->DoSourceControlOp(pScript, CDialogEditorDialog::ESCM_CHECKIN);
	else if (pSelected == pUndoCheckOut)
		m_pDialog->DoSourceControlOp(pScript, CDialogEditorDialog::ESCM_UNDO_CHECKOUT);
	else if (pSelected == pGetLatest)
		m_pDialog->DoSourceControlOp(pScript, CDialogEditorDialog::ESCM_GETLATEST);
	else if (pSelected == pLocalEdit)
		m_pDialog->OnLocalEdit();
}

REGISTER_VIEWPANE_FACTORY_AND_MENU(CDialogEditorDialog, DIALOG_EDITOR_NAME, "Game", true, "Deprecated")

CDialogEditorDialog::CDialogEditorDialog(QWidget* pParent)
	: CDockableWidget(pParent)
	, m_pView(nullptr)
	, m_pCtrlBrowser(nullptr)
	, m_pDescription(nullptr)
	, m_pHelp(nullptr)
	, m_pDescriptionGroup(nullptr)
	, m_pAddLineAction(nullptr)
	, m_pDeleteLineAction(nullptr)
	, m_pDeleteDialogButton(nullptr)
	, m_pRenameDialogButton(nullptr)
	, m_pMainSplitter(nullptr)
	, m_pRightSplitter(nullptr)
	, m_pDM(new CDialogManager)
	, m_updatingDescription(false)
{
	setWindowTitle(tr(DIALOG_EDITOR_NAME));
	BuildUi();
	m_pDM->ReloadScripts();
	ReloadDialogBrowser();
	GetIEditor()->RegisterNotifyListener(this);
	UpdateActions();
}

CDialogEditorDialog::~CDialogEditorDialog()
{
	QSettings settings;
	if (m_pMainSplitter)
		settings.setValue(QStringLiteral("DialogEditor/QtLayout2/MainSplitter"), m_pMainSplitter->saveState());
	if (m_pRightSplitter)
		settings.setValue(QStringLiteral("DialogEditor/QtLayout2/RightSplitter"), m_pRightSplitter->saveState());
	SaveCurrent();
	GetIEditor()->UnregisterNotifyListener(this);
	SAFE_DELETE(m_pDM);
}

void CDialogEditorDialog::BuildUi()
{
	auto* pRootLayout = new QVBoxLayout(this);
	pRootLayout->setContentsMargins(0, 0, 0, 0);
	pRootLayout->setSpacing(0);

	auto* pToolbar = new QToolBar(this);
	pToolbar->setMovable(false);
	pToolbar->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
	m_pAddLineAction = pToolbar->addAction(CryIcon("icons:General/File_Add.ico"), tr("Add ScriptLine"));
	m_pDeleteLineAction = pToolbar->addAction(CryIcon("icons:General/Delete.ico"), tr("Delete ScriptLine"));
	pRootLayout->addWidget(pToolbar);

	m_pMainSplitter = new QSplitter(Qt::Horizontal, this);
	auto* pLeft = new QWidget(m_pMainSplitter);
	auto* pLeftLayout = new QVBoxLayout(pLeft);
	pLeftLayout->setContentsMargins(4, 4, 4, 4);
	auto* pDialogButtons = new QHBoxLayout;
	auto* pNewDialog = new QPushButton(tr("New"), pLeft);
	m_pRenameDialogButton = new QPushButton(tr("Rename"), pLeft);
	m_pDeleteDialogButton = new QPushButton(tr("Delete"), pLeft);
	pDialogButtons->addWidget(pNewDialog);
	pDialogButtons->addWidget(m_pRenameDialogButton);
	pDialogButtons->addWidget(m_pDeleteDialogButton);
	pLeftLayout->addLayout(pDialogButtons);
	m_pCtrlBrowser = new CDialogFolderCtrl(pLeft);
	m_pCtrlBrowser->SetDialog(this);
	pLeftLayout->addWidget(m_pCtrlBrowser);

	m_pRightSplitter = new QSplitter(Qt::Vertical, m_pMainSplitter);
	m_pDescriptionGroup = new QGroupBox(tr("Description"), m_pRightSplitter);
	auto* pDescriptionLayout = new QVBoxLayout(m_pDescriptionGroup);
	m_pDescription = new QPlainTextEdit(m_pDescriptionGroup);
	pDescriptionLayout->addWidget(m_pDescription);
	m_pDescriptionGroup->setMinimumHeight(75);

	m_pView = new CDialogScriptView(m_pRightSplitter);
	m_pView->SetDialogEditor(this);

	auto* pHelpGroup = new QGroupBox(tr("Dynamic Help"), m_pRightSplitter);
	auto* pHelpLayout = new QVBoxLayout(pHelpGroup);
	m_pHelp = new QPlainTextEdit(pHelpGroup);
	m_pHelp->setReadOnly(true);
	pHelpLayout->addWidget(m_pHelp);
	pHelpGroup->setMinimumHeight(75);

	m_pRightSplitter->setStretchFactor(0, 0);
	m_pRightSplitter->setStretchFactor(1, 1);
	m_pRightSplitter->setStretchFactor(2, 0);
	m_pMainSplitter->setStretchFactor(0, 0);
	m_pMainSplitter->setStretchFactor(1, 1);
	m_pMainSplitter->setSizes({ 260, 900 });
	pRootLayout->addWidget(m_pMainSplitter);
	QTimer::singleShot(0, this, [this]()
	{
		QSettings settings;
		const QByteArray mainState = settings.value(QStringLiteral("DialogEditor/QtLayout2/MainSplitter")).toByteArray();
		if (!mainState.isEmpty())
			m_pMainSplitter->restoreState(mainState);
		const QByteArray rightState = settings.value(QStringLiteral("DialogEditor/QtLayout2/RightSplitter")).toByteArray();
		if (!rightState.isEmpty())
			m_pRightSplitter->restoreState(rightState);
	});

	connect(m_pAddLineAction, &QAction::triggered, this, [this]() { m_pView->AddLine(false); });
	connect(m_pDeleteLineAction, &QAction::triggered, this, [this]() { m_pView->DeleteSelectedLines(); });
	connect(pNewDialog, &QPushButton::clicked, this, &CDialogEditorDialog::OnAddDialog);
	connect(m_pRenameDialogButton, &QPushButton::clicked, this, &CDialogEditorDialog::OnRenameDialog);
	connect(m_pDeleteDialogButton, &QPushButton::clicked, this, &CDialogEditorDialog::OnDelDialog);
	connect(m_pDescription, &QPlainTextEdit::textChanged, this, &CDialogEditorDialog::OnDescriptionEdit);

}

void CDialogEditorDialog::OnEditorNotifyEvent(EEditorNotifyEvent event)
{
	switch (event)
	{
	case eNotify_OnBeginGameMode:
	case eNotify_OnBeginSimulationMode:
	case eNotify_OnBeginSceneSave:
	case eNotify_OnQuit:
	case eNotify_OnBeginNewScene:
	case eNotify_OnBeginSceneOpen:
	case eNotify_OnClearLevelContents:
		SaveCurrent();
		break;
	default:
		break;
	}
}

void CDialogEditorDialog::ReloadDialogBrowser()
{
	m_pCtrlBrowser->Reload();
}

void CDialogEditorDialog::OnLocalEdit()
{
	CEditorDialogScript* pScript = m_pView->GetScript();
	if (!pScript || m_pDM->CanModify(pScript))
		return;
	m_pDM->SaveScript(pScript, true);
	const string id = pScript->GetID();
	m_pCtrlBrowser->UpdateEntry(id);
	SetCurrentScript(pScript, false, false, true);
	m_pView->SetModified(false);
}

void CDialogEditorDialog::OnAddDialog()
{
	QString initialId = ToQString(m_pCtrlBrowser->GetCurrentGroup());
	if (!initialId.isEmpty())
		initialId += '.';
	while (true)
	{
		QString enteredId;
		if (!PromptText(this, tr("New DialogScript Name"), tr("Dialog ID (use '.' to separate groups):"), initialId, enteredId))
			return;
		if (enteredId.contains(':') || enteredId.contains('/') || enteredId.contains('\\'))
		{
			CQuestionDialog::SWarning(tr("Invalid Name"), tr("Dialog ID may not contain ':', '/' or '\\'."));
			initialId = enteredId;
			continue;
		}

		const string id = ToString(enteredId);
		if (m_pDM->GetScript(id, false))
		{
			CQuestionDialog::SWarning(tr("Duplicate Dialog"), tr("A dialog with this ID already exists."));
			initialId = enteredId;
			continue;
		}

		CEditorDialogScript* pNewScript = m_pDM->GetScript(id, true);
		m_pDM->SaveScript(pNewScript, true);
		ReloadDialogBrowser();
		SetCurrentScript(pNewScript, true);
		return;
	}
}

void CDialogEditorDialog::OnDelDialog()
{
	CEditorDialogScript* pScript = m_pView->GetScript();
	if (!pScript || !m_pDM->CanModify(pScript))
		return;
	const QString question = tr("Remove DialogScript '%1'?\nIts file will also be deleted.").arg(QString::fromLocal8Bit(pScript->GetID().c_str()));
	if (CQuestionDialog::SQuestion(tr("Delete Dialog"), question) != QDialogButtonBox::Yes)
		return;

	if (GetIEditor()->IsSourceControlAvailable() && (m_pDM->GetFileAttrs(pScript) & SCC_FILE_ATTRIBUTE_MANAGED))
	{
#ifdef DE_USE_SOURCE_CONTROL
		QString description;
		if (!PromptText(this, tr("Source Control Description"), tr("Description:"), QString(), description))
			return;
		const string path = m_pDM->ScriptToFilename(pScript->GetID());
		const QByteArray descriptionBytes = description.toLocal8Bit();
		if (!GetIEditor()->GetSourceControl()->Delete(path.c_str(), descriptionBytes.constData()))
		{
			CQuestionDialog::SWarning(tr("Source Control"), tr("Could not delete the file from source control."));
			return;
		}
#endif
	}

	m_pDM->DeleteScript(pScript, true);
	m_pDM->SyncCryActionScripts();
	ReloadDialogBrowser();
	SetCurrentScript(nullptr, false, false);
}

void CDialogEditorDialog::OnRenameDialog()
{
	CEditorDialogScript* pScript = m_pView->GetScript();
	if (!pScript || !m_pDM->CanModify(pScript) || !SaveCurrent())
		return;

	const string currentName = pScript->GetID();
	QString initialId = ToQString(currentName);
	while (true)
	{
		QString enteredId;
		if (!PromptText(this, tr("Change DialogScript Name"), tr("Dialog ID (use '.' to separate groups):"), initialId, enteredId))
			return;
		if (enteredId.contains(':') || enteredId.contains('/') || enteredId.contains('\\'))
		{
			CQuestionDialog::SWarning(tr("Invalid Name"), tr("Dialog ID may not contain ':', '/' or '\\'."));
			initialId = enteredId;
			continue;
		}

		const string newId = ToString(enteredId);
		if (newId == currentName)
			return;

		const string oldPath = m_pDM->ScriptToFilename(currentName);
		const uint32 attributes = m_pDM->GetFileAttrs(pScript);
		string newName = newId;
		if (!m_pDM->RenameScript(pScript, newName, false))
		{
			CQuestionDialog::SWarning(tr("Duplicate Dialog"), tr("A dialog with this ID already exists."));
			continue;
		}

		if (GetIEditor()->IsSourceControlAvailable() && (attributes & SCC_FILE_ATTRIBUTE_MANAGED))
		{
			const string newPath = m_pDM->ScriptToFilename(newName);
#ifdef DE_USE_SOURCE_CONTROL
			if (!GetIEditor()->GetSourceControl()->Rename(oldPath.c_str(), newPath.c_str(), "Rename"))
				CQuestionDialog::SWarning(tr("Source Control"), tr("Could not rename the file in source control."));
#endif
		}
		QFile::remove(ToQString(oldPath));
		m_pDM->SyncCryActionScripts();
		ReloadDialogBrowser();
		SetCurrentScript(pScript, true, false, true);
		m_pView->SetModified(false);
		return;
	}
}

void CDialogEditorDialog::OnDescriptionEdit()
{
	if (!m_updatingDescription && m_pView->GetScript())
		m_pView->SetModified(true);
}

bool CDialogEditorDialog::SaveCurrent()
{
	if (!m_pView)
		return true;
	CEditorDialogScript* pScript = m_pView->GetScript();
	if (pScript)
	{
		QString description = m_pDescription->toPlainText();
		description.remove('\r');
		description.replace("\n", "\\n");
		pScript->SetDescription(ToString(description));
	}
	if (pScript && m_pView->IsModified())
	{
		m_pView->SaveToScript();
		if (!m_pDM->SaveScript(pScript, true, true))
		{
			string id = pScript->GetID();
			pScript = m_pDM->LoadScript(id, true);
			m_pView->SetScript(pScript);
			return false;
		}
		m_pView->SetModified(false);
	}
	return true;
}

bool CDialogEditorDialog::SetCurrentScript(CEditorDialogScript* pScript, bool selectInTree, bool saveModified, bool forceUpdate)
{
	if (!forceUpdate && pScript == m_pView->GetScript())
		return true;
	if (saveModified)
		SaveCurrent();

	m_pView->SetScript(pScript);
	const bool editable = pScript && m_pDM->CanModify(pScript);
	m_pView->AllowEdit(editable);
	m_pDescription->setReadOnly(!editable);
	UpdateWindowText(pScript, m_pView->IsModified(), false);
	if (selectInTree)
		m_pCtrlBrowser->GotoEntry(pScript ? pScript->GetID() : string());
	UpdateActions();
	return true;
}

bool CDialogEditorDialog::SetCurrentScript(const string& script, bool selectInTree, bool saveModified, bool forceUpdate)
{
	CEditorDialogScript* pScript = script.empty() ? nullptr : m_pDM->GetScript(script, false);
	return SetCurrentScript(pScript, selectInTree, saveModified, forceUpdate);
}

static QString GetSCStatusText(uint32 status)
{
	if (status & SCC_FILE_ATTRIBUTE_INPAK)
		return QObject::tr("[In PAK]");
	if (status & SCC_FILE_ATTRIBUTE_CHECKEDOUT)
		return QObject::tr("[Checked Out]");
	if ((status & SCC_FILE_ATTRIBUTE_MANAGED) && (status & SCC_FILE_ATTRIBUTE_NORMAL) && !(status & SCC_FILE_ATTRIBUTE_READONLY))
		return QObject::tr("[Under SourceControl - Not Checked In Yet]");
	if (status & SCC_FILE_ATTRIBUTE_MANAGED)
		return QObject::tr("[Under SourceControl]");
	if (status & SCC_FILE_ATTRIBUTE_READONLY)
		return QObject::tr("[Local File - Read Only]");
	return QObject::tr("[Local File]");
}

void CDialogEditorDialog::UpdateWindowText(CEditorDialogScript* pScript, bool modified, bool titleOnly)
{
	if (!pScript)
	{
		if (!titleOnly)
		{
			m_updatingDescription = true;
			m_pDescription->clear();
			m_updatingDescription = false;
			m_pDescription->setReadOnly(true);
		}
		m_pDescriptionGroup->setTitle(tr("Description"));
		return;
	}

	if (!titleOnly)
	{
		QString description = ToQString(pScript->GetDescription());
		description.replace("\\n", "\n");
		m_updatingDescription = true;
		m_pDescription->setPlainText(description);
		m_updatingDescription = false;
	}
	const QString status = GetSCStatusText(m_pDM->GetFileAttrs(pScript));
	const QString title = tr("Description: %1%2  -  %3")
		.arg(QString::fromLocal8Bit(pScript->GetID().c_str()))
		.arg(modified ? tr("  *Modified*") : QString())
		.arg(status);
	m_pDescriptionGroup->setTitle(title);
}

void CDialogEditorDialog::NotifyChange(CEditorDialogScript* pScript, bool changed)
{
	UpdateWindowText(pScript, changed, true);
	UpdateActions();
}

void CDialogEditorDialog::UpdateHelp(const QString& help)
{
	m_pHelp->setPlainText(help);
}

void CDialogEditorDialog::UpdateActions()
{
	if (!m_pView)
		return;
	m_pAddLineAction->setEnabled(m_pView->CanAddLine());
	m_pDeleteLineAction->setEnabled(m_pView->CanDeleteLine());
	const bool hasScript = m_pView->GetScript() != nullptr;
	const bool canModify = hasScript && m_pDM->CanModify(m_pView->GetScript());
	if (m_pDeleteDialogButton)
		m_pDeleteDialogButton->setEnabled(canModify);
	if (m_pRenameDialogButton)
		m_pRenameDialogButton->setEnabled(canModify);
}

static const char* SCToName(CDialogEditorDialog::ESourceControlOp operation)
{
	switch (operation)
	{
	case CDialogEditorDialog::ESCM_CHECKIN: return "Checkin";
	case CDialogEditorDialog::ESCM_CHECKOUT: return "Checkout";
	case CDialogEditorDialog::ESCM_GETLATEST: return "Get Latest";
	case CDialogEditorDialog::ESCM_UNDO_CHECKOUT: return "Undo checkout";
	case CDialogEditorDialog::ESCM_IMPORT: return "Import";
	default: return "Unknown";
	}
}

bool CDialogEditorDialog::DoSourceControlOp(CEditorDialogScript* pScript, ESourceControlOp operation)
{
	if (!pScript || !GetIEditor()->IsSourceControlAvailable() || m_pView->GetScript() != pScript)
		return false;
	SaveCurrent();

	bool result = true;
	const string scriptId = pScript->GetID();
	const string path = m_pDM->ScriptToFilename(scriptId);
	CryLogAlways("DialogEditor: Doing SC-Op: %s for %s", SCToName(operation), path.c_str());

#ifdef DE_USE_SOURCE_CONTROL
	switch (operation)
	{
	case ESCM_IMPORT:
		{
			QString description;
			if (PromptText(this, tr("Source Control Description"), tr("Description:"), QString(), description))
			{
				const QByteArray bytes = description.toLocal8Bit();
				result = GetIEditor()->GetSourceControl()->Add(path.c_str(), bytes.constData());
			}
		}
		break;
	case ESCM_CHECKIN:
		{
			QString description;
			if (PromptText(this, tr("Source Control Description"), tr("Description:"), QString(), description))
			{
				const QByteArray bytes = description.toLocal8Bit();
				result = GetIEditor()->GetSourceControl()->CheckIn(path.c_str(), bytes.constData());
			}
		}
		break;
	case ESCM_CHECKOUT:
		result = GetIEditor()->GetSourceControl()->CheckOut(path.c_str());
		break;
	case ESCM_UNDO_CHECKOUT:
		result = GetIEditor()->GetSourceControl()->UndoCheckOut(path.c_str());
		if (result)
		{
			string id = scriptId;
			pScript = m_pDM->LoadScript(id, true);
		}
		break;
	case ESCM_GETLATEST:
		result = GetIEditor()->GetSourceControl()->GetLatestVersion(path.c_str());
		if (result)
		{
			string id = scriptId;
			pScript = m_pDM->LoadScript(id, true);
		}
		break;
	}
#endif

	if (result)
	{
		m_pCtrlBrowser->UpdateEntry(scriptId);
		SetCurrentScript(pScript, false, false, true);
	}
	else
	{
		CQuestionDialog::SWarning(tr("Source Control"), tr("Source control operation failed. Check the provider and working directory."));
	}
	return result;
}
