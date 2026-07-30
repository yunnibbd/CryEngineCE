// Copyright 2004-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "QtLibraryDialog.h"

#include "BaseLibraryManager.h"
#include "Controls/QuestionDialog.h"
#include "Dialogs/QGroupDialog.h"
#include "Dialogs/QStringDialog.h"
#include "IUndoManager.h"
#include "Util/Clipboard.h"

#include <PathUtils.h>

#include <QComboBox>
#include <QDialogButtonBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSplitter>
#include <QTreeWidget>
#include <QVBoxLayout>

namespace
{
QString ToQString(const string& value)
{
	return QString::fromLocal8Bit(value.c_str());
}

string ToCryString(const QString& value)
{
	return value.toLocal8Bit().constData();
}

QPushButton* AddButton(QHBoxLayout* pLayout, const QString& text, QWidget* pParent, const std::function<void()>& callback)
{
	auto* pButton = new QPushButton(text, pParent);
	QObject::connect(pButton, &QPushButton::clicked, pButton, [callback]() { callback(); });
	pLayout->addWidget(pButton);
	return pButton;
}
}

CQtLibraryDialog::CQtLibraryDialog(CBaseLibraryManager* pManager, QWidget* pParent, QTreeWidget* pTreeWidget)
	: QWidget(pParent)
	, m_pItemManager(pManager)
{
	auto* pRootLayout = new QVBoxLayout(this);
	pRootLayout->setContentsMargins(4, 4, 4, 4);
	pRootLayout->setSpacing(4);

	m_pToolBarLayout = new QHBoxLayout;
	m_pToolBarLayout->setContentsMargins(0, 0, 0, 0);
	m_pLibraryCombo = new QComboBox(this);
	m_pLibraryCombo->setSizeAdjustPolicy(QComboBox::AdjustToContents);
	m_pToolBarLayout->addWidget(m_pLibraryCombo, 1);
	AddButton(m_pToolBarLayout, tr("New Library"), this, [this]() { OnAddLibrary(); });
	AddButton(m_pToolBarLayout, tr("Remove Library"), this, [this]() { OnRemoveLibrary(); });
	AddButton(m_pToolBarLayout, tr("Load"), this, [this]() { OnLoadLibrary(); });
	AddButton(m_pToolBarLayout, tr("Save All"), this, [this]() { OnSave(); });
	m_pToolBarLayout->addSpacing(8);
	AddButton(m_pToolBarLayout, tr("Add"), this, [this]() { OnAddItem(); });
	AddButton(m_pToolBarLayout, tr("Delete"), this, [this]() { OnRemoveItem(); });
	AddButton(m_pToolBarLayout, tr("Rename"), this, [this]() { OnRenameItem(); });
	AddButton(m_pToolBarLayout, tr("Copy"), this, [this]() { OnCopy(); });
	AddButton(m_pToolBarLayout, tr("Paste"), this, [this]() { OnPaste(); });
	AddButton(m_pToolBarLayout, tr("Clone"), this, [this]() { OnClone(); });
	pRootLayout->addLayout(m_pToolBarLayout);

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

CQtLibraryDialog::~CQtLibraryDialog()
{
	GetIEditorImpl()->UnregisterNotifyListener(this);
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
