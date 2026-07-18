// Copyright 2005-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "GameTokenDialog.h"

#include "Controls/QuestionDialog.h"
#include "Dialogs/QGroupDialog.h"
#include "GameTokenItem.h"
#include "GameTokenLibrary.h"
#include "GameTokenManager.h"
#include "IEditorImpl.h"
#include "Util/Clipboard.h"

#include <QMfcApp/qwinwidget.h>

#include <QCheckBox>
#include <QComboBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSplitter>
#include <QStyledItemDelegate>
#include <QTextEdit>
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

QString GameTokenToQString(const CString& value)
{
	return GameTokenToQString(value.GetString());
}

CString GameTokenToCString(const QString& value)
{
	return CString(value.toLocal8Bit().constData());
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

IMPLEMENT_DYNAMIC(CGameTokenDialog, CBaseLibraryDialog)

CGameTokenDialog::CGameTokenDialog(CWnd* pParent)
	: CBaseLibraryDialog(IDD_DB_ENTITY, pParent)
	, m_pGameTokenManager(GetIEditorImpl()->GetGameTokenManager())
{
	m_pItemManager = m_pGameTokenManager;
	Create(IDD_DB_ENTITY, pParent);
}

CGameTokenDialog::~CGameTokenDialog()
{
	SAFE_DELETE(m_pQtHost);
	m_pLibraryCombo = nullptr;
	m_pTokenTree = nullptr;
	m_pTokenName = nullptr;
	m_pTokenType = nullptr;
	m_pTokenValue = nullptr;
	m_pTokenLocalOnly = nullptr;
	m_pTokenDescription = nullptr;
}

BOOL CGameTokenDialog::OnInitDialog()
{
	CBaseLibraryDialog::OnInitDialog();

	m_pQtHost = new QWinWidget(this);
	auto* pRootLayout = new QVBoxLayout(m_pQtHost);
	pRootLayout->setContentsMargins(6, 6, 6, 6);

	auto* pLibraryRow = new QHBoxLayout();
	pLibraryRow->addWidget(new QLabel(QObject::tr("Library:"), m_pQtHost));
	m_pLibraryCombo = new QComboBox(m_pQtHost);
	pLibraryRow->addWidget(m_pLibraryCombo, 1);
	auto* pNewLibrary = new QPushButton(QObject::tr("New"), m_pQtHost);
	auto* pRemoveLibrary = new QPushButton(QObject::tr("Remove"), m_pQtHost);
	auto* pLoadLibrary = new QPushButton(QObject::tr("Load"), m_pQtHost);
	auto* pSaveLibraries = new QPushButton(QObject::tr("Save All"), m_pQtHost);
	pLibraryRow->addWidget(pNewLibrary);
	pLibraryRow->addWidget(pRemoveLibrary);
	pLibraryRow->addWidget(pLoadLibrary);
	pLibraryRow->addWidget(pSaveLibraries);
	pRootLayout->addLayout(pLibraryRow);

	auto* pSplitter = new QSplitter(Qt::Horizontal, m_pQtHost);
	auto* pTasks = new QWidget(pSplitter);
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

	m_pTokenTree = new QTreeWidget(pSplitter);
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

	pSplitter->addWidget(pTasks);
	pSplitter->addWidget(m_pTokenTree);
	pSplitter->setStretchFactor(0, 0);
	pSplitter->setStretchFactor(1, 1);
	pSplitter->setSizes({ 230, 700 });
	pRootLayout->addWidget(pSplitter, 1);

	QObject::connect(m_pLibraryCombo, &QComboBox::currentTextChanged, m_pQtHost,
	                 [this](const QString& library)
	                 {
		                 if (!m_bSkipUpdateItems)
			                 SelectLibrary(library.toLocal8Bit().constData());
	                 });
	QObject::connect(pNewLibrary, &QPushButton::clicked, m_pQtHost, [this]() { OnAddLibrary(); });
	QObject::connect(pRemoveLibrary, &QPushButton::clicked, m_pQtHost, [this]() { OnRemoveLibrary(); });
	QObject::connect(pLoadLibrary, &QPushButton::clicked, m_pQtHost, [this]() { OnLoadLibrary(); });
	QObject::connect(pSaveLibraries, &QPushButton::clicked, m_pQtHost, [this]() { OnSave(); });
	QObject::connect(m_pTokenTree, &QTreeWidget::itemSelectionChanged, m_pQtHost,
	                 [this]() { OnTreeSelectionChanged(); });
	QObject::connect(m_pTokenTree, &QTreeWidget::itemChanged, m_pQtHost,
	                 [this](QTreeWidgetItem* pItem, int column) { OnTreeItemChanged(pItem, column); });
	QObject::connect(m_pTokenType, qOverload<int>(&QComboBox::currentIndexChanged), m_pQtHost,
	                 [this](int) { if (!m_bSkipUpdateItems) UpdateField(ETokenField::Type, GameTokenToCString(m_pTokenType->currentText())); });
	QObject::connect(m_pTokenValue, &QLineEdit::textEdited, m_pQtHost,
	                 [this](const QString& value) { UpdateField(ETokenField::Value, GameTokenToCString(value)); });
	QObject::connect(m_pTokenDescription, &QTextEdit::textChanged, m_pQtHost,
	                 [this]()
	                 {
		                 if (!m_bSkipUpdateItems)
		                 {
			                 QString description = m_pTokenDescription->toPlainText();
			                 description.replace("\n", "\\n");
			                 UpdateField(ETokenField::Description, GameTokenToCString(description));
		                 }
	                 });
	QObject::connect(m_pTokenLocalOnly, &QCheckBox::toggled, m_pQtHost,
	                 [this](bool checked) { if (!m_bSkipUpdateItems) UpdateField(ETokenField::LocalOnly, "", checked); });

	m_pQtHost->show();
	ResizeQtHost();
	ReloadLibs();
	return TRUE;
}

BOOL CGameTokenDialog::OnCmdMsg(UINT nID, int nCode, void* pExtra, AFX_CMDHANDLERINFO* pHandlerInfo)
{
	if (nCode == CN_COMMAND)
	{
		switch (nID)
		{
		case ID_DB_ADD:
			OnAddItem();
			return TRUE;
		case ID_DB_COPY:
			OnCopy();
			return TRUE;
		case ID_DB_PASTE:
			OnPaste();
			return TRUE;
		case ID_DB_CLONE:
			OnClone();
			return TRUE;
		case ID_DB_REMOVE:
			RemoveSelectedItems();
			return TRUE;
		case ID_DB_RENAME:
			OnRenameItem();
			return TRUE;
		case ID_DB_CUT:
			OnCopy();
			RemoveSelectedItems();
			return TRUE;
		}
	}
	return CBaseLibraryDialog::OnCmdMsg(nID, nCode, pExtra, pHandlerInfo);
}

LRESULT CGameTokenDialog::WindowProc(UINT message, WPARAM wParam, LPARAM lParam)
{
	const LRESULT result = CBaseLibraryDialog::WindowProc(message, wParam, lParam);
	if (message == WM_SIZE)
		ResizeQtHost();
	return result;
}

void CGameTokenDialog::ResizeQtHost()
{
	if (!m_pQtHost || !GetSafeHwnd())
		return;
	CRect rect;
	GetClientRect(rect);
	m_pQtHost->setGeometry(0, 0, rect.Width(), rect.Height());
}

UINT CGameTokenDialog::GetDialogMenuID()
{
	return IDR_DB_ENTITY;
}

void CGameTokenDialog::ReloadLibs()
{
	CBaseLibraryDialog::ReloadLibs();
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
	CBaseLibraryDialog::SelectLibrary(library, bForceSelect);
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
	m_cpoSelectedLibraryItems.clear();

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
	CBaseLibraryDialog::SelectItem(pItem, bForceReload);
	m_pGameTokenManager->SetSelectedItem(pItem);
	if (!changed || !m_pTokenTree)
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

	m_cpoSelectedLibraryItems.clear();
	CGameTokenItem* pCurrent = nullptr;
	for (QTreeWidgetItem* pItem : m_pTokenTree->selectedItems())
	{
		if (CGameTokenTreeItem* pTokenItem = GameTokenTreeItem(pItem))
		{
			m_cpoSelectedLibraryItems.insert(pTokenItem->m_pToken);
			pCurrent = pTokenItem->m_pToken;
		}
	}
	CBaseLibraryDialog::SelectItem(pCurrent);
	m_pGameTokenManager->SetSelectedItem(pCurrent);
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
		pTokenItem->m_pToken->SetValueString(GameTokenToCString(pItem->text(column)));
		break;
	case TokenColumnType:
		pTokenItem->m_pToken->SetTypeName(GameTokenToCString(pItem->text(column)));
		recreateToken = true;
		break;
	case TokenColumnDescription:
		pTokenItem->m_pToken->SetDescription(GameTokenToCString(pItem->text(column)));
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

void CGameTokenDialog::UpdateField(ETokenField field, const CString& value, bool boolValue)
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
			pToken->SetTypeName(value);
			recreateToken = true;
			break;
		case ETokenField::Value:
			pToken->SetValueString(value);
			break;
		case ETokenField::Description:
			pToken->SetDescription(value);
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

void CGameTokenDialog::OnAddItem()
{
	if (!m_pLibrary)
		return;

	QGroupDialog dialog(QObject::tr("New GameToken Name"));
	dialog.SetGroup(m_selectedGroup);
	if (dialog.exec() != QDialog::Accepted || dialog.GetString().IsEmpty())
		return;

	CString fullName = m_pItemManager->MakeFullItemName(m_pLibrary, dialog.GetGroup().GetString(), dialog.GetString().GetString());
	if (m_pItemManager->FindItemByName(fullName))
	{
		Warning("Item with name %s already exists", fullName.GetString());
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
	CBaseLibraryDialog::DeleteItem(pItem);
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
		CBaseLibraryDialog::DeleteItem(pItem);
	m_bBatchDelete = false;
	CBaseLibraryDialog::SelectItem(nullptr);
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
	CBaseLibraryDialog::OnEditorNotifyEvent(event);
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

CGameTokenItem* CGameTokenDialog::GetSelectedGameToken()
{
	return static_cast<CGameTokenItem*>(static_cast<CBaseLibraryItem*>(m_pCurrentItem));
}

void CGameTokenDialog::SetSelectedGameToken(CGameTokenItem* pItem)
{
	SelectItem(pItem, true);
}
