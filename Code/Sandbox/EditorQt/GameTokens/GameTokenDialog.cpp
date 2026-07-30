// Copyright 2005-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "GameTokenDialog.h"

#include "Controls/QuestionDialog.h"
#include "Dialogs/QGroupDialog.h"
#include "Dialogs/QStringDialog.h"
#include "GameTokenItem.h"
#include "GameTokenLibrary.h"
#include "GameTokenManager.h"
#include "IEditorImpl.h"
#include "Util/Clipboard.h"

#include <PathUtils.h>

#include <QCheckBox>
#include <QComboBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSettings>
#include <QShowEvent>
#include <QSignalBlocker>
#include <QSplitter>
#include <QStyledItemDelegate>
#include <QTextEdit>
#include <QTimer>
#include <QTreeWidget>
#include <QVBoxLayout>

namespace
{
enum ETokenColumn
{
	TokenColumnName = 0,
	TokenColumnGroup,
	TokenColumnValue,
	TokenColumnType,
	TokenColumnDescription,
	TokenColumnCount
};

enum
{
	GameTokenItemType = QTreeWidgetItem::UserType + 30
};

QString GameTokenToQString(const char* value)
{
	return QString::fromLocal8Bit(value ? value : "");
}

QString GameTokenToQString(const string& value)
{
	return GameTokenToQString(value.c_str());
}

string GameTokenToString(const QString& value)
{
	return value.toLocal8Bit().constData();
}

class CGameTokenTreeItem final : public QTreeWidgetItem
{
public:
	explicit CGameTokenTreeItem(CGameTokenItem* pToken)
		: QTreeWidgetItem(GameTokenItemType)
		, m_pToken(pToken)
	{
		setFlags(flags() | Qt::ItemIsEditable);
		Update();
	}

	void Update()
	{
		if (!m_pToken)
			return;
		setText(TokenColumnName, GameTokenToQString(m_pToken->GetName()));
		setText(TokenColumnGroup, GameTokenToQString(m_pToken->GetGroupName()));
		setText(TokenColumnValue, GameTokenToQString(m_pToken->GetValueString()));
		setText(TokenColumnType, GameTokenToQString(m_pToken->GetTypeName()));
		setText(TokenColumnDescription, GameTokenToQString(m_pToken->GetDescription()));
		QFont nameFont = font(TokenColumnName);
		nameFont.setBold(true);
		setFont(TokenColumnName, nameFont);
	}

	CGameTokenItem* m_pToken = nullptr;
};

CGameTokenTreeItem* GameTokenTreeItem(QTreeWidgetItem* pItem)
{
	return pItem && pItem->type() == GameTokenItemType ? static_cast<CGameTokenTreeItem*>(pItem) : nullptr;
}

class CGameTokenItemDelegate final : public QStyledItemDelegate
{
public:
	using QStyledItemDelegate::QStyledItemDelegate;

	QWidget* createEditor(QWidget* pParent, const QStyleOptionViewItem& option, const QModelIndex& index) const override
	{
		if (index.column() == TokenColumnType)
		{
			auto* pCombo = new QComboBox(pParent);
			pCombo->addItems({ "Bool", "Int", "Float", "String", "Vec3" });
			return pCombo;
		}
		if (index.column() == TokenColumnValue || index.column() == TokenColumnDescription)
			return QStyledItemDelegate::createEditor(pParent, option, index);
		return nullptr;
	}

	void setEditorData(QWidget* pEditor, const QModelIndex& index) const override
	{
		if (auto* pCombo = qobject_cast<QComboBox*>(pEditor))
		{
			pCombo->setCurrentText(index.data(Qt::EditRole).toString());
			return;
		}
		QStyledItemDelegate::setEditorData(pEditor, index);
	}

	void setModelData(QWidget* pEditor, QAbstractItemModel* pModel, const QModelIndex& index) const override
	{
		if (auto* pCombo = qobject_cast<QComboBox*>(pEditor))
		{
			pModel->setData(index, pCombo->currentText(), Qt::EditRole);
			return;
		}
		QStyledItemDelegate::setModelData(pEditor, pModel, index);
	}
};

QPushButton* AddTaskButton(QVBoxLayout* pLayout, const QString& text, const std::function<void()>& callback)
{
	auto* pButton = new QPushButton(text);
	QObject::connect(pButton, &QPushButton::clicked, pButton, [callback]() { callback(); });
	pLayout->addWidget(pButton);
	return pButton;
}
}

CGameTokenDialog::CGameTokenDialog(QWidget* pParent)
	: QWidget(pParent)
	, m_pGameTokenManager(GetIEditorImpl()->GetGameTokenManager())
	, m_pItemManager(m_pGameTokenManager)
{
	BuildUi();
	GetIEditorImpl()->RegisterNotifyListener(this);
	ReloadLibs();
}

CGameTokenDialog::~CGameTokenDialog()
{
	if (m_bLayoutInitialized && m_pMainSplitter)
		QSettings().setValue(QStringLiteral("DataBaseView/GameTokens/QtLayout2/MainSplitter"), m_pMainSplitter->saveState());
	GetIEditorImpl()->UnregisterNotifyListener(this);
}

void CGameTokenDialog::showEvent(QShowEvent* pEvent)
{
	QWidget::showEvent(pEvent);
	m_bLayoutInitialized = true;
}

void CGameTokenDialog::BuildUi()
{
	auto* pRootLayout = new QVBoxLayout(this);
	pRootLayout->setContentsMargins(6, 6, 6, 6);

	auto* pLibraryRow = new QHBoxLayout();
	pLibraryRow->addWidget(new QLabel(QObject::tr("Library:"), this));
	m_pLibraryCombo = new QComboBox(this);
	pLibraryRow->addWidget(m_pLibraryCombo, 1);
	auto* pNewLibrary = new QPushButton(QObject::tr("New"), this);
	auto* pRemoveLibrary = new QPushButton(QObject::tr("Remove"), this);
	auto* pLoadLibrary = new QPushButton(QObject::tr("Load"), this);
	auto* pSaveLibraries = new QPushButton(QObject::tr("Save All"), this);
	pLibraryRow->addWidget(pNewLibrary);
	pLibraryRow->addWidget(pRemoveLibrary);
	pLibraryRow->addWidget(pLoadLibrary);
	pLibraryRow->addWidget(pSaveLibraries);
	pRootLayout->addLayout(pLibraryRow);

	m_pMainSplitter = new QSplitter(Qt::Horizontal, this);
	auto* pTasks = new QWidget(m_pMainSplitter);
	auto* pTasksLayout = new QVBoxLayout(pTasks);
	pTasksLayout->setContentsMargins(0, 0, 0, 0);

	auto* pTokenTasks = new QGroupBox(QObject::tr("Game Token Tasks"), pTasks);
	auto* pTokenTasksLayout = new QVBoxLayout(pTokenTasks);
	AddTaskButton(pTokenTasksLayout, QObject::tr("Add"), [this]() { OnAddItem(); });
	AddTaskButton(pTokenTasksLayout, QObject::tr("Clone"), [this]() { OnClone(); });
	AddTaskButton(pTokenTasksLayout, QObject::tr("Delete"), [this]() { RemoveSelectedItems(); });
	AddTaskButton(pTokenTasksLayout, QObject::tr("Rename"), [this]() { OnRenameItem(); });
	AddTaskButton(pTokenTasksLayout, QObject::tr("Copy"), [this]() { OnCopy(); });
	AddTaskButton(pTokenTasksLayout, QObject::tr("Paste"), [this]() { OnPaste(); });
	pTasksLayout->addWidget(pTokenTasks);

	auto* pSelectedToken = new QGroupBox(QObject::tr("Selected Token"), pTasks);
	auto* pDetailsLayout = new QFormLayout(pSelectedToken);
	m_pTokenName = new QLabel(pSelectedToken);
	m_pTokenName->setTextInteractionFlags(Qt::TextSelectableByMouse);
	pDetailsLayout->addRow(QObject::tr("Name:"), m_pTokenName);
	m_pTokenType = new QComboBox(pSelectedToken);
	m_pTokenType->addItems({ "Bool", "Int", "Float", "String", "Vec3" });
	pDetailsLayout->addRow(QObject::tr("Type:"), m_pTokenType);
	m_pTokenValue = new QLineEdit(pSelectedToken);
	pDetailsLayout->addRow(QObject::tr("Value:"), m_pTokenValue);
	m_pTokenLocalOnly = new QCheckBox(QObject::tr("Local Only"), pSelectedToken);
	pDetailsLayout->addRow(QString(), m_pTokenLocalOnly);
	m_pTokenDescription = new QTextEdit(pSelectedToken);
	m_pTokenDescription->setMinimumHeight(80);
	pDetailsLayout->addRow(QObject::tr("Description:"), m_pTokenDescription);
	pTasksLayout->addWidget(pSelectedToken);
	pTasksLayout->addStretch();

	m_pTokenTree = new QTreeWidget(m_pMainSplitter);
	m_pTokenTree->setColumnCount(TokenColumnCount);
	m_pTokenTree->setHeaderLabels({ QObject::tr("Name"), QObject::tr("Group"), QObject::tr("Value"),
	                               QObject::tr("Type"), QObject::tr("Description") });
	m_pTokenTree->setSelectionMode(QAbstractItemView::ExtendedSelection);
	m_pTokenTree->setSelectionBehavior(QAbstractItemView::SelectRows);
	m_pTokenTree->setRootIsDecorated(false);
	m_pTokenTree->setUniformRowHeights(true);
	m_pTokenTree->setSortingEnabled(true);
	m_pTokenTree->setItemDelegate(new CGameTokenItemDelegate(m_pTokenTree));
	m_pTokenTree->header()->setSectionsMovable(true);
	m_pTokenTree->header()->setSectionResizeMode(QHeaderView::Interactive);
	m_pTokenTree->header()->resizeSection(TokenColumnName, 160);
	m_pTokenTree->header()->resizeSection(TokenColumnGroup, 100);
	m_pTokenTree->header()->resizeSection(TokenColumnValue, 120);
	m_pTokenTree->header()->resizeSection(TokenColumnType, 80);
	m_pTokenTree->header()->setStretchLastSection(true);

	m_pMainSplitter->addWidget(pTasks);
	m_pMainSplitter->addWidget(m_pTokenTree);
	m_pMainSplitter->setStretchFactor(0, 0);
	m_pMainSplitter->setStretchFactor(1, 1);
	m_pMainSplitter->setSizes({ 230, 700 });
	pRootLayout->addWidget(m_pMainSplitter, 1);
	QTimer::singleShot(0, this, [this]()
	{
		const QByteArray state = QSettings().value(QStringLiteral("DataBaseView/GameTokens/QtLayout2/MainSplitter")).toByteArray();
		if (!state.isEmpty())
			m_pMainSplitter->restoreState(state);
	});

	QObject::connect(m_pLibraryCombo, &QComboBox::currentTextChanged, this,
	                 [this](const QString& library)
	                 {
		                 if (!m_bSkipUpdateItems)
			                 SelectLibrary(library.toLocal8Bit().constData());
	                 });
	QObject::connect(pNewLibrary, &QPushButton::clicked, this, [this]() { OnAddLibrary(); });
	QObject::connect(pRemoveLibrary, &QPushButton::clicked, this, [this]() { OnRemoveLibrary(); });
	QObject::connect(pLoadLibrary, &QPushButton::clicked, this, [this]() { OnLoadLibrary(); });
	QObject::connect(pSaveLibraries, &QPushButton::clicked, this, [this]() { OnSave(); });
	QObject::connect(m_pTokenTree, &QTreeWidget::itemSelectionChanged, this,
	                 [this]() { OnTreeSelectionChanged(); });
	QObject::connect(m_pTokenTree, &QTreeWidget::itemChanged, this,
	                 [this](QTreeWidgetItem* pItem, int column) { OnTreeItemChanged(pItem, column); });
	QObject::connect(m_pTokenType, qOverload<int>(&QComboBox::currentIndexChanged), this,
	                 [this](int) { if (!m_bSkipUpdateItems) UpdateField(ETokenField::Type, GameTokenToString(m_pTokenType->currentText())); });
	QObject::connect(m_pTokenValue, &QLineEdit::textEdited, this,
	                 [this](const QString& value) { UpdateField(ETokenField::Value, GameTokenToString(value)); });
	QObject::connect(m_pTokenDescription, &QTextEdit::textChanged, this,
	                 [this]()
	                 {
		                 if (!m_bSkipUpdateItems)
		                 {
			                 QString description = m_pTokenDescription->toPlainText();
			                 description.replace("\n", "\\n");
			                 UpdateField(ETokenField::Description, GameTokenToString(description));
		                 }
	                 });
	QObject::connect(m_pTokenLocalOnly, &QCheckBox::toggled, this,
	                 [this](bool checked) { if (!m_bSkipUpdateItems) UpdateField(ETokenField::LocalOnly, "", checked); });
}

void CGameTokenDialog::ReloadLibs()
{
	if (!m_pItemManager)
		return;

	SelectItem(nullptr);
	string firstLibrary;
	if (m_pItemManager->GetLibraryCount() > 0)
		firstLibrary = m_pItemManager->GetLibrary(0)->GetName();

	m_selectedLib.clear();
	SelectLibrary(firstLibrary);
	m_bLibsLoaded = true;
	SyncLibraryCombo();
}

void CGameTokenDialog::SyncLibraryCombo()
{
	if (!m_pLibraryCombo || !m_pGameTokenManager)
		return;

	m_bSkipUpdateItems = true;
	m_pLibraryCombo->clear();
	for (int index = 0; index < m_pGameTokenManager->GetLibraryCount(); ++index)
		m_pLibraryCombo->addItem(GameTokenToQString(m_pGameTokenManager->GetLibrary(index)->GetName().GetString()));
	m_pLibraryCombo->setCurrentText(GameTokenToQString(m_selectedLib.c_str()));
	m_bSkipUpdateItems = false;
}

void CGameTokenDialog::SelectLibrary(const string& library, bool bForceSelect)
{
	if (m_selectedLib != library || bForceSelect)
	{
		SelectItem(nullptr);
		m_pLibrary = static_cast<CBaseLibrary*>(m_pItemManager->FindLibrary(library));
		m_selectedLib = m_pLibrary ? library : string();
		ReloadItems();
	}
	if (m_pLibraryCombo)
	{
		const QSignalBlocker blocker(m_pLibraryCombo);
		m_pLibraryCombo->setCurrentText(GameTokenToQString(m_selectedLib.c_str()));
	}
}

void CGameTokenDialog::ReloadItems()
{
	if (!m_pTokenTree)
		return;

	CGameTokenItem* pSelected = GetSelectedGameToken();
	m_bSkipUpdateItems = true;
	m_pTokenTree->setUpdatesEnabled(false);
	m_pTokenTree->setSortingEnabled(false);
	m_pTokenTree->clear();
	m_selectedItems.clear();

	QTreeWidgetItem* pSelectedItem = nullptr;
	if (m_pLibrary)
	{
		for (int index = 0; index < m_pLibrary->GetItemCount(); ++index)
		{
			auto* pToken = static_cast<CGameTokenItem*>(m_pLibrary->GetItem(index));
			auto* pItem = new CGameTokenTreeItem(pToken);
			m_pTokenTree->addTopLevelItem(pItem);
			if (pToken == pSelected)
				pSelectedItem = pItem;
		}
	}

	m_pTokenTree->setSortingEnabled(true);
	m_pTokenTree->sortItems(TokenColumnGroup, Qt::AscendingOrder);
	m_pTokenTree->setUpdatesEnabled(true);
	if (pSelectedItem)
	{
		pSelectedItem->setSelected(true);
		m_pTokenTree->setCurrentItem(pSelectedItem);
		m_pTokenTree->scrollToItem(pSelectedItem);
	}
	m_bSkipUpdateItems = false;
	UpdateDetails();
}

void CGameTokenDialog::SelectItem(CBaseLibraryItem* pItem, bool bForceReload)
{
	const bool changed = pItem != m_pCurrentItem || bForceReload;
	if (!changed)
		return;

	if (pItem && pItem->GetLibrary() && pItem->GetLibrary() != m_pLibrary)
		SelectLibrary(pItem->GetLibrary()->GetName());

	m_pCurrentItem = pItem;
	m_selectedGroup = pItem ? pItem->GetGroupName() : string();
	m_pGameTokenManager->SetSelectedItem(pItem);
	if (!m_pTokenTree)
		return;

	m_bSkipUpdateItems = true;
	for (int index = 0; index < m_pTokenTree->topLevelItemCount(); ++index)
	{
		CGameTokenTreeItem* pTreeItem = GameTokenTreeItem(m_pTokenTree->topLevelItem(index));
		if (pTreeItem && pTreeItem->m_pToken == pItem)
		{
			m_pTokenTree->clearSelection();
			pTreeItem->setSelected(true);
			m_pTokenTree->setCurrentItem(pTreeItem);
			m_pTokenTree->scrollToItem(pTreeItem);
			break;
		}
	}
	m_bSkipUpdateItems = false;
	UpdateDetails();
}

void CGameTokenDialog::OnTreeSelectionChanged()
{
	if (m_bSkipUpdateItems)
		return;

	m_selectedItems.clear();
	CGameTokenItem* pCurrent = nullptr;
	for (QTreeWidgetItem* pItem : m_pTokenTree->selectedItems())
	{
		if (CGameTokenTreeItem* pTokenItem = GameTokenTreeItem(pItem))
		{
			m_selectedItems.insert(pTokenItem->m_pToken);
			pCurrent = pTokenItem->m_pToken;
		}
	}
	SelectItem(pCurrent);
	UpdateDetails();
}

void CGameTokenDialog::OnTreeItemChanged(QTreeWidgetItem* pItem, int column)
{
	if (m_bSkipUpdateItems)
		return;
	CGameTokenTreeItem* pTokenItem = GameTokenTreeItem(pItem);
	if (!pTokenItem || !pTokenItem->m_pToken)
		return;

	bool recreateToken = false;
	switch (column)
	{
	case TokenColumnValue:
		pTokenItem->m_pToken->SetValueString(GameTokenToString(pItem->text(column)));
		break;
	case TokenColumnType:
		pTokenItem->m_pToken->SetTypeName(GameTokenToString(pItem->text(column)));
		recreateToken = true;
		break;
	case TokenColumnDescription:
		pTokenItem->m_pToken->SetDescription(GameTokenToString(pItem->text(column)));
		break;
	default:
		return;
	}
	pTokenItem->m_pToken->Update(recreateToken);
	UpdateSelectedItemInReport();
	UpdateDetails();
}

void CGameTokenDialog::UpdateDetails()
{
	if (!m_pTokenName)
		return;

	CGameTokenItem* pToken = GetSelectedGameToken();
	m_bSkipUpdateItems = true;
	const bool enabled = pToken != nullptr;
	m_pTokenName->setText(enabled ? GameTokenToQString(pToken->GetFullName()) : QString());
	m_pTokenType->setCurrentText(enabled ? GameTokenToQString(pToken->GetTypeName()) : QString());
	m_pTokenValue->setText(enabled ? GameTokenToQString(pToken->GetValueString()) : QString());
	m_pTokenLocalOnly->setChecked(enabled && pToken->GetLocalOnly());
	QString description = enabled ? GameTokenToQString(pToken->GetDescription()) : QString();
	description.replace("\\n", "\n");
	m_pTokenDescription->setPlainText(description);
	m_pTokenType->setEnabled(enabled);
	m_pTokenValue->setEnabled(enabled);
	m_pTokenLocalOnly->setEnabled(enabled);
	m_pTokenDescription->setEnabled(enabled);
	m_bSkipUpdateItems = false;
}

std::vector<CGameTokenItem*> CGameTokenDialog::GetSelectedItems() const
{
	std::vector<CGameTokenItem*> items;
	if (!m_pTokenTree)
		return items;
	for (QTreeWidgetItem* pItem : m_pTokenTree->selectedItems())
	{
		if (CGameTokenTreeItem* pTokenItem = GameTokenTreeItem(pItem))
			items.push_back(pTokenItem->m_pToken);
	}
	return items;
}

void CGameTokenDialog::UpdateField(ETokenField field, const string& value, bool boolValue)
{
	if (m_bSkipUpdateItems)
		return;

	std::vector<CGameTokenItem*> items = GetSelectedItems();
	if (items.empty() && GetSelectedGameToken())
		items.push_back(GetSelectedGameToken());

	m_bSkipUpdateItems = true;
	for (CGameTokenItem* pToken : items)
	{
		bool recreateToken = false;
		switch (field)
		{
		case ETokenField::Type:
			pToken->SetTypeName(value.c_str());
			recreateToken = true;
			break;
		case ETokenField::Value:
			pToken->SetValueString(value.c_str());
			break;
		case ETokenField::Description:
			pToken->SetDescription(value.c_str());
			break;
		case ETokenField::LocalOnly:
			pToken->SetLocalOnly(boolValue);
			break;
		}
		pToken->Update(recreateToken);
	}
	UpdateSelectedItemInReport();
	m_bSkipUpdateItems = false;
}

void CGameTokenDialog::UpdateSelectedItemInReport()
{
	if (!m_pTokenTree)
		return;
	const QSignalBlocker blocker(m_pTokenTree);
	for (int index = 0; index < m_pTokenTree->topLevelItemCount(); ++index)
	{
		if (CGameTokenTreeItem* pItem = GameTokenTreeItem(m_pTokenTree->topLevelItem(index)))
			pItem->Update();
	}
}

bool CGameTokenDialog::CanSelectItem(CBaseLibraryItem* pItem) const
{
	if (!pItem || !m_pItemManager)
		return false;
	if (m_pItemManager->HasUidMap() && m_pItemManager->FindItem(pItem->GetGUID()) == pItem)
		return true;
	return m_pItemManager->HasNameMap() && m_pItemManager->FindItemByName(pItem->GetFullName()) == pItem;
}

bool CGameTokenDialog::SetItemName(CBaseLibraryItem* pItem, const string& groupName, const string& itemName)
{
	CRY_ASSERT(pItem);
	if (!pItem)
		return false;

	string name = groupName;
	if (!name.empty())
		name += ".";
	name += itemName;

	string fullName = name;
	if (pItem->GetLibrary())
		fullName = pItem->GetLibrary()->GetName() + "." + name;
	IDataBaseItem* pOtherItem = m_pItemManager->FindItemByName(fullName);
	if (pOtherItem && pOtherItem != pItem)
	{
		Warning("Duplicate Item Name %s", name.c_str());
		return false;
	}

	pItem->SetName(name);
	return true;
}

void CGameTokenDialog::OnAddLibrary()
{
	QStringDialog dialog(tr("New Library Name"), this, false, true);
	dialog.SetCheckCallback([this](const string& library)
	{
		if (QFileInfo::exists(QString::fromLocal8Bit(m_pItemManager->MakeFilename(library).GetString())))
		{
			CryWarning(VALIDATOR_MODULE_EDITOR, VALIDATOR_ERROR, "Library '%s' already exists.", library.c_str());
			return false;
		}
		return true;
	});

	if (dialog.exec() != QDialog::Accepted || dialog.GetString().IsEmpty())
		return;

	SelectItem(nullptr);
	const string library = dialog.GetString();
	m_pItemManager->AddLibrary(library, true);
	ReloadLibs();
	SelectLibrary(library);
	GetIEditorImpl()->SetModifiedFlag();
}

void CGameTokenDialog::OnRemoveLibrary()
{
	if (!m_pLibrary)
		return;

	if (m_pLibrary->IsModified())
	{
		const QString question = tr("Save changes to library %1?").arg(GameTokenToQString(m_selectedLib.c_str()));
		if (CQuestionDialog::SQuestion(tr("Remove Library"), question) == QDialogButtonBox::Yes)
			OnSave();
	}

	const QString warning = tr("Removing library %1 deletes all items in it. The library file remains on disk. Continue?")
	  .arg(GameTokenToQString(m_selectedLib.c_str()));
	if (CQuestionDialog::SQuestion(tr("Remove Library"), warning) != QDialogButtonBox::Yes)
		return;

	SelectItem(nullptr);
	m_pItemManager->DeleteLibrary(m_pLibrary->GetName());
	m_pLibrary = nullptr;
	m_selectedLib = "";
	ReloadLibs();
	GetIEditorImpl()->SetModifiedFlag();
}

void CGameTokenDialog::OnLoadLibrary()
{
	const string initialDirectory = PathUtil::GamePathToCryPakPath(m_pItemManager->GetLibsPath().GetString());
	const QStringList selectedFiles = QFileDialog::getOpenFileNames(
	  this, tr("Load Game Token Libraries"), QString::fromLocal8Bit(initialDirectory.c_str()), tr("XML Files (*.xml)"));
	if (selectedFiles.empty())
		return;

	GetIEditorImpl()->GetIUndoManager()->Suspend();
	IDataBaseLibrary* pLastLibrary = nullptr;
	for (const QString& file : selectedFiles)
		pLastLibrary = m_pItemManager->LoadLibrary(GameTokenToString(file));
	GetIEditorImpl()->GetIUndoManager()->Resume();

	ReloadLibs();
	if (pLastLibrary)
		SelectLibrary(pLastLibrary->GetName());
}

void CGameTokenDialog::OnSave()
{
	m_pItemManager->SaveAllLibs();
}

void CGameTokenDialog::OnRenameItem()
{
	if (!m_pCurrentItem)
		return;

	QGroupDialog dialog;
	dialog.SetGroup(m_pCurrentItem->GetGroupName());
	dialog.SetString(m_pCurrentItem->GetShortName());
	if (dialog.exec() != QDialog::Accepted)
		return;

	CUndo undo("Rename game token");
	_smart_ptr<CBaseLibraryItem> pItem = m_pCurrentItem;
	if (SetItemName(pItem, dialog.GetGroup().GetString(), dialog.GetString().GetString()))
	{
		pItem->SetModified();
		ReloadItems();
		SelectItem(pItem, true);
		GetIEditorImpl()->SetModifiedFlag();
	}
}

void CGameTokenDialog::OnClone()
{
	OnCopy();
	OnPaste();
}

void CGameTokenDialog::OnAddItem()
{
	if (!m_pLibrary)
		return;

	QGroupDialog dialog(QObject::tr("New GameToken Name"));
	dialog.SetGroup(m_selectedGroup);
	if (dialog.exec() != QDialog::Accepted || dialog.GetString().IsEmpty())
		return;

	string fullName = m_pItemManager->MakeFullItemName(m_pLibrary, dialog.GetGroup().GetString(), dialog.GetString().GetString());
	if (m_pItemManager->FindItemByName(fullName))
	{
		Warning("Item with name %s already exists", fullName.c_str());
		return;
	}

	auto* pItem = static_cast<CGameTokenItem*>(m_pItemManager->CreateItem(m_pLibrary));
	SetItemName(pItem, dialog.GetGroup().GetString(), dialog.GetString().GetString());
	pItem->Update();
	ReloadItems();
	SelectItem(pItem);
}

void CGameTokenDialog::DeleteItem(CBaseLibraryItem* pItem)
{
	m_pItemManager->DeleteItem(pItem);
	if (!m_bBatchDelete)
		ReloadItems();
}

void CGameTokenDialog::RemoveSelectedItems()
{
	std::vector<CGameTokenItem*> items = GetSelectedItems();
	if (items.empty() && GetSelectedGameToken())
		items.push_back(GetSelectedGameToken());
	if (items.empty())
		return;

	QString message = QObject::tr("Delete %1 selected game token(s)?").arg(items.size());
	if (CQuestionDialog::SQuestion(QObject::tr("Delete Confirmation"), message) != QDialogButtonBox::Yes)
		return;

	CUndo undo("Remove game tokens");
	m_bBatchDelete = true;
	for (CGameTokenItem* pItem : items)
		m_pItemManager->DeleteItem(pItem);
	m_bBatchDelete = false;
	SelectItem(nullptr);
	m_pGameTokenManager->SetSelectedItem(nullptr);
	GetIEditorImpl()->SetModifiedFlag();
	ReloadItems();
}

void CGameTokenDialog::OnCopy()
{
	if (CGameTokenItem* pItem = GetSelectedGameToken())
	{
		XmlNodeRef node = XmlHelpers::CreateXmlNode("GameToken");
		CBaseLibraryItem::SerializeContext context(node, false);
		context.bCopyPaste = true;
		CClipboard clipboard;
		pItem->Serialize(context);
		clipboard.Put(node);
	}
}

void CGameTokenDialog::OnPaste()
{
	if (!m_pLibrary)
		return;

	CClipboard clipboard;
	if (clipboard.IsEmpty())
		return;
	XmlNodeRef node = clipboard.Get();
	if (!node || strcmp(node->getTag(), "GameToken") != 0)
		return;

	auto* pItem = static_cast<CBaseLibraryItem*>(m_pGameTokenManager->CreateItem(m_pLibrary));
	if (pItem)
	{
		CBaseLibraryItem::SerializeContext context(node, true);
		context.bCopyPaste = true;
		context.bUniqName = true;
		pItem->Serialize(context);
		ReloadItems();
		SelectItem(pItem);
	}
}

void CGameTokenDialog::OnEditorNotifyEvent(EEditorNotifyEvent event)
{
	switch (event)
	{
	case eNotify_OnBeginNewScene:
		m_bLibsLoaded = false;
		m_selectedLib.clear();
		m_pLibrary = nullptr;
		SelectItem(nullptr);
		break;
	case eNotify_OnEndSceneOpen:
		m_bLibsLoaded = false;
		ReloadLibs();
		break;
	case eNotify_OnClearLevelContents:
		m_bLibsLoaded = false;
		SelectLibrary("");
		SelectItem(nullptr);
		break;
	case eNotify_OnDataBaseUpdate:
		if (m_pLibrary && m_pLibrary->IsModified())
			ReloadItems();
		break;
	default:
		break;
	}
	if ((event == eNotify_OnBeginNewScene || event == eNotify_OnClearLevelContents) && m_pTokenTree)
	{
		m_bSkipUpdateItems = true;
		m_pTokenTree->clear();
		m_bSkipUpdateItems = false;
		UpdateDetails();
	}
}

void CGameTokenDialog::Update()
{
}

void CGameTokenDialog::SetActive(bool bActive)
{
	if (bActive && !m_bLibsLoaded)
		ReloadLibs();
}

bool CGameTokenDialog::TrySelectItem(IDataBaseItem* pItem)
{
	auto* pLibraryItem = static_cast<CBaseLibraryItem*>(pItem);
	if (!pLibraryItem || !CanSelectItem(pLibraryItem))
		return false;
	SelectItem(pLibraryItem);
	return true;
}

CGameTokenItem* CGameTokenDialog::GetSelectedGameToken()
{
	return static_cast<CGameTokenItem*>(static_cast<CBaseLibraryItem*>(m_pCurrentItem));
}

void CGameTokenDialog::SetSelectedGameToken(CGameTokenItem* pItem)
{
	SelectItem(pItem, true);
}
