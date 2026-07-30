// Copyright 2004-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "QtLibraryDialog.h"

#include "BaseLibraryManager.h"
#include "Controls/QuestionDialog.h"
#include "Dialogs/QGroupDialog.h"
#include "Dialogs/QStringDialog.h"
#include "IUndoManager.h"
#include "Util/Clipboard.h"

#include <CryIcon.h>
#include <PathUtils.h>

#include <QAction>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QMenu>
#include <QSettings>
#include <QShowEvent>
#include <QSignalBlocker>
#include <QSplitter>
#include <QTimer>
#include <QToolBar>
#include <QTreeWidget>
#include <QVBoxLayout>

namespace
{
class CLibraryComboBox final : public QComboBox
{
public:
	using QComboBox::QComboBox;

protected:
	void showPopup() override
	{
		QMenu menu(this);
		menu.setFixedWidth(width());
		menu.setStyleSheet(QStringLiteral(
			"QMenu { padding: 0px; }"
			"QMenu::item { min-height: 20px; padding: 1px 6px 1px 24px; }"
			"QMenu::item:selected { background-color: rgb(97, 172, 236); color: rgb(0, 0, 0); }"));

		QAction* pCurrentAction = nullptr;
		for (int index = 0; index < count(); ++index)
		{
			QAction* pAction = menu.addAction(itemText(index));
			pAction->setCheckable(true);
			pAction->setChecked(index == currentIndex());
			pAction->setData(index);
			if (pAction->isChecked())
				pCurrentAction = pAction;
		}

		if (pCurrentAction)
			menu.setActiveAction(pCurrentAction);

		// The original editor's menu covered the combo while it was open. Apart
		// from matching its placement, this keeps the selected check mark aligned
		// with the closed control instead of adding a second row below it.
		if (QAction* pSelectedAction = menu.exec(mapToGlobal(QPoint(0, 0))))
			setCurrentIndex(pSelectedAction->data().toInt());
	}
};

QString ToQString(const string& value)
{
	return QString::fromLocal8Bit(value.c_str());
}

string ToCryString(const QString& value)
{
	return value.toLocal8Bit().constData();
}

QAction* AddToolBarAction(QToolBar* pToolBar, const char* szIcon, const QString& text, const std::function<void()>& callback)
{
	QAction* pAction = pToolBar->addAction(CryIcon(szIcon), text);
	QObject::connect(pAction, &QAction::triggered, pAction, [callback]() { callback(); });
	return pAction;
}

void ConfigureToolBar(QToolBar* pToolBar)
{
	pToolBar->setMovable(false);
	pToolBar->setFloatable(false);
	pToolBar->setIconSize(QSize(32, 32));
	pToolBar->setToolButtonStyle(Qt::ToolButtonIconOnly);
}
}

CQtLibraryDialog::CQtLibraryDialog(CBaseLibraryManager* pManager, QWidget* pParent, QTreeWidget* pTreeWidget)
	: QWidget(pParent)
	, m_pItemManager(pManager)
{
	auto* pRootLayout = new QVBoxLayout(this);
	pRootLayout->setContentsMargins(4, 4, 4, 4);
	pRootLayout->setSpacing(2);

	// Preserve the original three adjacent toolbars rather than flattening all
	// commands into one long row of text buttons.
	auto* pToolBarContainer = new QWidget(this);
	auto* pToolBarLayout = new QHBoxLayout(pToolBarContainer);
	pToolBarLayout->setContentsMargins(0, 0, 0, 0);
	pToolBarLayout->setSpacing(2);
	auto* pLibraryToolBar = new QToolBar(pToolBarContainer);
	m_pToolBar = new QToolBar(pToolBarContainer);
	auto* pStandardToolBar = new QToolBar(pToolBarContainer);
	pLibraryToolBar->setObjectName(QStringLiteral("DataBaseLibraryToolBar"));
	m_pToolBar->setObjectName(QStringLiteral("DataBaseItemToolBar"));
	pStandardToolBar->setObjectName(QStringLiteral("DataBaseStandardToolBar"));
	ConfigureToolBar(pLibraryToolBar);
	ConfigureToolBar(m_pToolBar);
	ConfigureToolBar(pStandardToolBar);
	pToolBarLayout->addWidget(pLibraryToolBar);
	pToolBarLayout->addWidget(m_pToolBar);
	pToolBarLayout->addWidget(pStandardToolBar);
	pToolBarLayout->addStretch(1);

	AddToolBarAction(pLibraryToolBar, "icons:General/Folder_Open.ico", tr("Load Library"), [this]() { OnLoadLibrary(); });
	AddToolBarAction(pLibraryToolBar, "icons:General/File_Save.ico", tr("Save All Libraries"), [this]() { OnSave(); });
	AddToolBarAction(pLibraryToolBar, "icons:General/Folder_Add.ico", tr("New Library"), [this]() { OnAddLibrary(); });
	AddToolBarAction(pLibraryToolBar, "icons:General/Folder_Remove.ico", tr("Remove Library"), [this]() { OnRemoveLibrary(); });
	m_pLibraryCombo = new CLibraryComboBox(pLibraryToolBar);
	m_pLibraryCombo->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
	m_pLibraryCombo->setMinimumContentsLength(12);
	m_pLibraryCombo->setFixedWidth(150);
	m_pLibraryCombo->setStyleSheet(QStringLiteral("QComboBox { padding: 2px 24px 2px 8px; }"));
	pLibraryToolBar->addWidget(m_pLibraryCombo);
	AddToolBarAction(pLibraryToolBar, "icons:General/Reload.ico", tr("Reload Libraries"), [this]() { Reload(); });

	AddToolBarAction(m_pToolBar, "icons:General/File_Add.ico", tr("Add Item"), [this]() { OnAddItem(); });
	AddToolBarAction(m_pToolBar, "icons:General/Duplicate.ico", tr("Clone Item"), [this]() { OnClone(); });
	AddToolBarAction(m_pToolBar, "icons:General/Delete.ico", tr("Delete Item"), [this]() { OnRemoveItem(); });
	m_pToolBar->addSeparator();

	AddToolBarAction(pStandardToolBar, "icons:General/History_Undo.ico", tr("Undo"), []() { GetIEditorImpl()->GetIUndoManager()->Undo(); });
	AddToolBarAction(pStandardToolBar, "icons:General/History_Redo.ico", tr("Redo"), []() { GetIEditorImpl()->GetIUndoManager()->Redo(); });
	pStandardToolBar->addSeparator();
	AddToolBarAction(pStandardToolBar, "icons:General/Copy.ico", tr("Copy"), [this]() { OnCopy(); });
	AddToolBarAction(pStandardToolBar, "icons:General/Paste.ico", tr("Paste"), [this]() { OnPaste(); });
	pRootLayout->addWidget(pToolBarContainer);

	m_pContentSplitter = new QSplitter(Qt::Horizontal, this);
	m_pTreeWidget = pTreeWidget ? pTreeWidget : new QTreeWidget;
	m_pTreeWidget->setParent(m_pContentSplitter);
	m_pTreeWidget->setHeaderHidden(true);
	m_pTreeWidget->setSelectionMode(QAbstractItemView::ExtendedSelection);
	m_pTreeWidget->setUniformRowHeights(true);
	m_pTreeWidget->setSortingEnabled(true);
	m_pContentSplitter->addWidget(m_pTreeWidget);
	pRootLayout->addWidget(m_pContentSplitter, 1);

	connect(m_pLibraryCombo, &QComboBox::currentTextChanged, this, [this](const QString& library)
	{
		if (!m_bIgnoreSelectionChange)
			SelectLibrary(ToCryString(library));
	});
	connect(m_pTreeWidget, &QTreeWidget::itemSelectionChanged, this, [this]() { OnSelectionChanged(); });

	GetIEditorImpl()->RegisterNotifyListener(this);
}

QAction* CQtLibraryDialog::AddPageToolBarAction(const char* szIcon, const QString& text, const std::function<void()>& callback)
{
	QAction* pAction = new QAction(CryIcon(szIcon), text, m_pToolBar);
	connect(pAction, &QAction::triggered, pAction, [callback]() { callback(); });
	m_pToolBar->addAction(pAction);
	return pAction;
}

CQtLibraryDialog::~CQtLibraryDialog()
{
	if (m_bInitialLayoutApplied && !m_layoutSettingsKey.isEmpty() && m_pContentSplitter)
	{
		QSettings settings;
		settings.setValue(m_layoutSettingsKey + QStringLiteral("/ContentSplitter"), m_pContentSplitter->saveState());
	}
	GetIEditorImpl()->UnregisterNotifyListener(this);
}

void CQtLibraryDialog::showEvent(QShowEvent* pEvent)
{
	QWidget::showEvent(pEvent);
	if (m_bInitialLayoutApplied)
		return;
	m_bInitialLayoutApplied = true;

	// Splitter sizes set during construction are interpreted against the small
	// pre-layout widget size. Apply the requested library pane width after the
	// page receives its final geometry, without resetting later user resizing.
	QTimer::singleShot(0, this, [this]()
	{
		if (m_pContentSplitter->count() < 2)
			return;

		if (!m_layoutSettingsKey.isEmpty())
		{
			QSettings settings;
			const QByteArray state = settings.value(m_layoutSettingsKey + QStringLiteral("/ContentSplitter")).toByteArray();
			if (!state.isEmpty() && m_pContentSplitter->restoreState(state))
				return;
		}

		const int availableWidth = m_pContentSplitter->width() - m_pContentSplitter->handleWidth();
		if (availableWidth > 1)
		{
			const int treeWidth = qMin(m_initialTreeWidth, availableWidth - 1);
			m_pContentSplitter->setSizes({ treeWidth, availableWidth - treeWidth });
		}
	});
}

void CQtLibraryDialog::SetActive(bool bActive)
{
	if (bActive && !m_bLibsLoaded)
		ReloadLibs();
}

bool CQtLibraryDialog::TrySelectItem(IDataBaseItem* pItem)
{
	auto* pLibraryItem = static_cast<CBaseLibraryItem*>(pItem);
	if (!pLibraryItem || !CanSelectItem(pLibraryItem))
		return false;
	SelectItem(pLibraryItem);
	return true;
}

void CQtLibraryDialog::Reload()
{
	ReloadLibs();
}

void CQtLibraryDialog::ReloadLibs()
{
	if (!m_pItemManager)
		return;

	SelectItem(nullptr);
	string selectedLibrary;
	if (m_pItemManager->GetLibraryCount() > 0)
		selectedLibrary = m_pItemManager->GetLibrary(0)->GetName();
	m_selectedLib = "";
	SelectLibrary(selectedLibrary);
	SyncLibraryCombo();
	m_bLibsLoaded = true;
}

void CQtLibraryDialog::SyncLibraryCombo()
{
	const QSignalBlocker blocker(m_pLibraryCombo);
	m_pLibraryCombo->clear();
	for (int index = 0; index < m_pItemManager->GetLibraryCount(); ++index)
		m_pLibraryCombo->addItem(ToQString(m_pItemManager->GetLibrary(index)->GetName()));
	m_pLibraryCombo->setCurrentText(ToQString(m_selectedLib));
}

QTreeWidgetItem* CQtLibraryDialog::CreateGroupItem(const string& name, const string& path, QTreeWidgetItem* pParent)
{
	auto* pItem = pParent ? new QTreeWidgetItem(pParent) : new QTreeWidgetItem(m_pTreeWidget);
	pItem->setText(0, ToQString(name));
	pItem->setData(0, GroupPathRole, ToQString(path));
	pItem->setIcon(0, style()->standardIcon(QStyle::SP_DirIcon));
	pItem->setFlags(pItem->flags() & ~Qt::ItemIsDragEnabled);
	return pItem;
}

QTreeWidgetItem* CQtLibraryDialog::InsertItemToTree(CBaseLibraryItem* pItem, QTreeWidgetItem* pParent)
{
	auto* pTreeItem = pParent ? new QTreeWidgetItem(pParent) : new QTreeWidgetItem(m_pTreeWidget);
	pTreeItem->setText(0, ToQString(pItem->GetShortName()));
	pTreeItem->setData(0, ItemPointerRole, QVariant::fromValue<quintptr>(reinterpret_cast<quintptr>(pItem)));
	m_itemsToTree[pItem] = pTreeItem;
	return pTreeItem;
}

CBaseLibraryItem* CQtLibraryDialog::ItemFromTree(QTreeWidgetItem* pTreeItem) const
{
	return pTreeItem
	  ? reinterpret_cast<CBaseLibraryItem*>(pTreeItem->data(0, ItemPointerRole).value<quintptr>())
	  : nullptr;
}

void CQtLibraryDialog::ReloadItems()
{
	m_bIgnoreSelectionChange = true;
	m_pTreeWidget->setUpdatesEnabled(false);
	m_pTreeWidget->clear();
	m_itemsToTree.clear();
	m_selectedItems.clear();
	m_selectedGroup = "";
	m_pCurrentItem = nullptr;
	if (m_pItemManager)
		m_pItemManager->SetSelectedItem(nullptr);

	std::map<string, QTreeWidgetItem*, stl::less_stricmp<string>> groups;
	if (m_pLibrary)
	{
		for (int index = 0; index < m_pLibrary->GetItemCount(); ++index)
		{
			auto* pItem = static_cast<CBaseLibraryItem*>(m_pLibrary->GetItem(index));
			const string itemName = pItem->GetName();
			const int parentSeparator = itemName.ReverseFind('.');
			if (parentSeparator > 0 && m_pLibrary->FindItem(itemName.Left(parentSeparator)))
				continue;

			QTreeWidgetItem* pParent = nullptr;
			string path;
			int tokenStart = 0;
			while (true)
			{
				const int separator = itemName.find('.', tokenStart);
				if (separator < 0)
					break;
				const string token = itemName.substr(tokenStart, separator - tokenStart);
				path = path.empty() ? token : path + "." + token;
				auto groupIt = groups.find(path);
				if (groupIt == groups.end())
				{
					pParent = CreateGroupItem(token, path, pParent);
					groups[path] = pParent;
				}
				else
				{
					pParent = groupIt->second;
				}
				tokenStart = separator + 1;
			}
			InsertItemToTree(pItem, pParent);
		}
	}

	m_pTreeWidget->sortItems(0, Qt::AscendingOrder);
	m_pTreeWidget->setUpdatesEnabled(true);
	m_bIgnoreSelectionChange = false;
}

void CQtLibraryDialog::SelectLibrary(const string& library, bool bForceSelect)
{
	if (m_selectedLib != library || bForceSelect)
	{
		SelectItem(nullptr);
		m_pLibrary = static_cast<CBaseLibrary*>(m_pItemManager->FindLibrary(library));
		m_selectedLib = m_pLibrary ? library : string();
		ReloadItems();
	}

	const QSignalBlocker blocker(m_pLibraryCombo);
	m_pLibraryCombo->setCurrentText(ToQString(m_selectedLib));
}

void CQtLibraryDialog::SelectItem(CBaseLibraryItem* pItem, bool bForceReload)
{
	if (pItem == m_pCurrentItem && !bForceReload)
		return;
	if (pItem && pItem->GetLibrary() && pItem->GetLibrary() != m_pLibrary)
		SelectLibrary(pItem->GetLibrary()->GetName());

	m_pCurrentItem = pItem;
	m_selectedGroup = pItem ? pItem->GetGroupName() : string();
	m_pItemManager->SetSelectedItem(pItem);

	auto itemIt = m_itemsToTree.find(pItem);
	if (itemIt != m_itemsToTree.end())
	{
		m_bIgnoreSelectionChange = true;
		m_pTreeWidget->clearSelection();
		m_pTreeWidget->setCurrentItem(itemIt->second);
		itemIt->second->setSelected(true);
		m_pTreeWidget->scrollToItem(itemIt->second);
		m_bIgnoreSelectionChange = false;
	}
}

bool CQtLibraryDialog::CanSelectItem(CBaseLibraryItem* pItem) const
{
	if (!pItem || !m_pItemManager)
		return false;
	if (m_pItemManager->HasUidMap() && m_pItemManager->FindItem(pItem->GetGUID()) == pItem)
		return true;
	return m_pItemManager->HasNameMap() && m_pItemManager->FindItemByName(pItem->GetFullName()) == pItem;
}

void CQtLibraryDialog::OnSelectionChanged()
{
	if (m_bIgnoreSelectionChange)
		return;

	m_selectedItems.clear();
	CBaseLibraryItem* pCurrentItem = nullptr;
	for (QTreeWidgetItem* pTreeItem : m_pTreeWidget->selectedItems())
	{
		if (CBaseLibraryItem* pItem = ItemFromTree(pTreeItem))
		{
			m_selectedItems.insert(pItem);
			pCurrentItem = pItem;
		}
	}

	QTreeWidgetItem* pTreeCurrent = m_pTreeWidget->currentItem();
	if (!pCurrentItem && pTreeCurrent)
		m_selectedGroup = ToCryString(pTreeCurrent->data(0, GroupPathRole).toString());
	SelectItem(pCurrentItem);
}

void CQtLibraryDialog::DeleteItem(CBaseLibraryItem* pItem)
{
	m_pItemManager->DeleteItem(pItem);
}

bool CQtLibraryDialog::SetItemName(CBaseLibraryItem* pItem, const string& groupName, const string& itemName)
{
	string name = groupName;
	if (!name.empty())
		name += ".";
	name += itemName;
	string fullName = pItem->GetLibrary() ? pItem->GetLibrary()->GetName() + "." + name : name;
	IDataBaseItem* pOtherItem = m_pItemManager->FindItemByName(fullName);
	if (pOtherItem && pOtherItem != pItem)
	{
		Warning("Duplicate Item Name %s", name.c_str());
		return false;
	}
	pItem->SetName(name);
	return true;
}

void CQtLibraryDialog::OnAddLibrary()
{
	QStringDialog dialog(tr("New Library Name"), this, false, true);
	dialog.SetCheckCallback([this](const string& library)
	{
		return !QFileInfo::exists(QString::fromLocal8Bit(m_pItemManager->MakeFilename(library).GetString()));
	});
	if (dialog.exec() != QDialog::Accepted || dialog.GetString().IsEmpty())
		return;

	const string library = dialog.GetString();
	m_pItemManager->AddLibrary(library, true);
	ReloadLibs();
	SelectLibrary(library);
	GetIEditorImpl()->SetModifiedFlag();
}

void CQtLibraryDialog::OnRemoveLibrary()
{
	if (!m_pLibrary)
		return;
	const QString question = tr("Removing library %1 deletes all items in it. The file remains on disk. Continue?").arg(ToQString(m_selectedLib));
	if (CQuestionDialog::SQuestion(tr("Remove Library"), question) != QDialogButtonBox::Yes)
		return;

	SelectItem(nullptr);
	m_pItemManager->DeleteLibrary(m_pLibrary->GetName());
	m_pLibrary = nullptr;
	m_selectedLib = "";
	ReloadLibs();
	GetIEditorImpl()->SetModifiedFlag();
}

void CQtLibraryDialog::OnLoadLibrary()
{
	const QString initialDirectory = QString::fromLocal8Bit(PathUtil::GamePathToCryPakPath(m_pItemManager->GetLibsPath().GetString()).c_str());
	const QStringList files = QFileDialog::getOpenFileNames(this, tr("Load Libraries"), initialDirectory, tr("XML Files (*.xml)"));
	if (files.empty())
		return;

	GetIEditorImpl()->GetIUndoManager()->Suspend();
	IDataBaseLibrary* pLastLibrary = nullptr;
	for (const QString& file : files)
		pLastLibrary = m_pItemManager->LoadLibrary(ToCryString(file));
	GetIEditorImpl()->GetIUndoManager()->Resume();
	ReloadLibs();
	if (pLastLibrary)
		SelectLibrary(pLastLibrary->GetName());
}

void CQtLibraryDialog::OnSave()
{
	m_pItemManager->SaveAllLibs();
}

void CQtLibraryDialog::OnRemoveItem()
{
	std::vector<CBaseLibraryItem*> items(m_selectedItems.begin(), m_selectedItems.end());
	if (items.empty() && m_pCurrentItem)
		items.push_back(m_pCurrentItem);
	if (items.empty())
		return;

	if (CQuestionDialog::SQuestion(tr("Delete Confirmation"), tr("Delete %1 selected item(s)?").arg(items.size())) != QDialogButtonBox::Yes)
		return;
	CUndo undo("Remove library items");
	for (CBaseLibraryItem* pItem : items)
		DeleteItem(pItem);
	m_selectedItems.clear();
	SelectItem(nullptr);
	ReloadItems();
	GetIEditorImpl()->SetModifiedFlag();
}

void CQtLibraryDialog::OnRenameItem()
{
	if (!m_pCurrentItem)
		return;
	QGroupDialog dialog;
	dialog.SetGroup(m_pCurrentItem->GetGroupName());
	dialog.SetString(m_pCurrentItem->GetShortName());
	if (dialog.exec() != QDialog::Accepted)
		return;

	CUndo undo("Rename library item");
	_smart_ptr<CBaseLibraryItem> pItem = m_pCurrentItem;
	if (SetItemName(pItem, dialog.GetGroup().GetString(), dialog.GetString().GetString()))
	{
		pItem->SetModified();
		ReloadItems();
		SelectItem(pItem, true);
		GetIEditorImpl()->SetModifiedFlag();
	}
}

void CQtLibraryDialog::OnClone()
{
	OnCopy();
	OnPaste();
}

void CQtLibraryDialog::OnCut()
{
	OnCopy();
	OnRemoveItem();
}

void CQtLibraryDialog::DoesItemExist(const string& itemName, bool& exists) const
{
	exists = m_pLibrary && m_pLibrary->FindItem(itemName) != nullptr;
}

void CQtLibraryDialog::DoesGroupExist(const string& groupName, bool& exists) const
{
	exists = false;
	if (!m_pLibrary)
		return;

	const string prefix = groupName + ".";
	for (int index = 0; index < m_pLibrary->GetItemCount(); ++index)
	{
		const string name = m_pLibrary->GetItem(index)->GetName();
		if (name == groupName || name.Left(prefix.length()).CompareNoCase(prefix) == 0)
		{
			exists = true;
			return;
		}
	}
}

string CQtLibraryDialog::MakeValidName(const string& candidateName, const std::function<void(const string&, bool&)>& exists) const
{
	bool alreadyExists = false;
	exists(candidateName, alreadyExists);
	if (!alreadyExists)
		return candidateName;

	for (int suffix = 1; suffix < 100000; ++suffix)
	{
		string name;
		name.Format("%s%d", candidateName.c_str(), suffix);
		exists(name, alreadyExists);
		if (!alreadyExists)
			return name;
	}
	return candidateName;
}

void CQtLibraryDialog::OnEditorNotifyEvent(EEditorNotifyEvent event)
{
	switch (event)
	{
	case eNotify_OnBeginNewScene:
		m_bLibsLoaded = false;
		m_pLibrary = nullptr;
		m_selectedLib = "";
		SelectItem(nullptr);
		m_pTreeWidget->clear();
		break;
	case eNotify_OnEndSceneOpen:
		m_bLibsLoaded = false;
		ReloadLibs();
		break;
	case eNotify_OnClearLevelContents:
		m_bLibsLoaded = false;
		SelectLibrary("");
		break;
	case eNotify_OnDataBaseUpdate:
		if (m_pLibrary && m_pLibrary->IsModified())
			ReloadItems();
		break;
	default:
		break;
	}
}
