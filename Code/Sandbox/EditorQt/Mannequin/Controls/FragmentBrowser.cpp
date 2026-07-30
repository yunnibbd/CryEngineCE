// Copyright 2011-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "stdafx.h"
#include "FragmentBrowser.h"

#include "Mannequin/FragmentEditor.h"
#include "Mannequin/MannequinBase.h"

#include "Mannequin/MannTagEditorDialog.h"
#include "Mannequin/MannAdvancedPasteDialog.h"
#include "Mannequin/MannequinDialog.h"
#include "Mannequin/SequencerDopeSheetBase.h"
#include "Dialogs/QStringDialog.h"
#include <CryGame/IGameFramework.h>
#include <ICryMannequinEditor.h>
#include "Util/Clipboard.h"
#include "Controls/QuestionDialog.h"
#include "Mannequin/MannequinUtil.h"

#include <CryIcon.h>
#include <QAction>
#include <QDrag>
#include <QDragEnterEvent>
#include <QDragMoveEvent>
#include <QDropEvent>
#include <QEvent>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QMenu>
#include <QMimeData>
#include <QScrollBar>
#include <QVBoxLayout>

#define FILTER_DELAY_SECONDS (0.5f)

const int IMAGE_FOLDER = 1;
const int IMAGE_ANIM = 6;
const string DEFAULT_FRAGMENT_ID_FILTER_TEXT("<FragmentID Filter>");
const string DEFAULT_TAG_FILTER_TEXT("<Tag Filter>");
const string DEFAULT_ANIM_CLIP_FILTER_TEXT("<Anim Filter>");

namespace
{
TFragmentTreeItem const FRAGMENT_TREE_SORT = reinterpret_cast<TFragmentTreeItem>(quintptr(-1));
}

CFragmentTreeCtrl::CFragmentTreeCtrl(QWidget* pParent)
	: QTreeWidget(pParent)
{
	setHeaderHidden(true);
	setSelectionMode(QAbstractItemView::ExtendedSelection);
	setContextMenuPolicy(Qt::CustomContextMenu);
	setDragEnabled(true);
	setAcceptDrops(true);
	setDragDropMode(QAbstractItemView::DragDrop);
	setDropIndicatorShown(true);
}

void CFragmentTreeCtrl::startDrag(Qt::DropActions)
{
	if (!m_pBrowser)
		return;
	QMimeData* pMimeData = m_pBrowser->CreateFragmentDescriptionMimeData(currentItem());
	if (!pMimeData)
		return;
	auto* pDrag = new QDrag(this);
	pDrag->setMimeData(pMimeData);
	pDrag->exec(Qt::CopyAction | Qt::LinkAction, Qt::CopyAction);
}

void CFragmentTreeCtrl::dragEnterEvent(QDragEnterEvent* pEvent)
{
	if (m_pBrowser && m_pBrowser->GetValidFragmentForAnimation(itemAt(pEvent->pos()), pEvent->mimeData()) != FRAGMENT_ID_INVALID)
		pEvent->acceptProposedAction();
	else
		pEvent->ignore();
}

void CFragmentTreeCtrl::dragMoveEvent(QDragMoveEvent* pEvent)
{
	if (m_pBrowser && m_pBrowser->GetValidFragmentForAnimation(itemAt(pEvent->pos()), pEvent->mimeData()) != FRAGMENT_ID_INVALID)
		pEvent->acceptProposedAction();
	else
		pEvent->ignore();
}

void CFragmentTreeCtrl::dropEvent(QDropEvent* pEvent)
{
	if (!m_pBrowser)
	{
		pEvent->ignore();
		return;
	}
	string animationName;
	const FragmentID fragmentId = m_pBrowser->GetValidFragmentForAnimation(itemAt(pEvent->pos()), pEvent->mimeData(), &animationName);
	if (fragmentId != FRAGMENT_ID_INVALID && m_pBrowser->AddAnimationToFragment(fragmentId, animationName))
		pEvent->acceptProposedAction();
	else
		pEvent->ignore();
}

TFragmentTreeItem CFragmentTreeCtrl::InsertItem(const char* text, int, int, TFragmentTreeItem parent, TFragmentTreeItem after)
{
	TFragmentTreeItem item = new QTreeWidgetItem(QStringList(QString::fromUtf8(text)));
	if (parent)
		parent->addChild(item);
	else
		addTopLevelItem(item);
	if (after == FRAGMENT_TREE_SORT)
	{
		if (parent)
			parent->sortChildren(0, Qt::AscendingOrder);
		else
			sortItems(0, Qt::AscendingOrder);
	}
	return item;
}

TFragmentTreeItem CFragmentTreeCtrl::InsertItem(const string& text, int image, int selectedImage, TFragmentTreeItem parent, TFragmentTreeItem after)
{
	return InsertItem(text.c_str(), image, selectedImage, parent, after);
}

void CFragmentTreeCtrl::DeleteAllItems() { clear(); }
void CFragmentTreeCtrl::DeleteItem(TFragmentTreeItem item) { delete item; }
bool CFragmentTreeCtrl::ItemHasChildren(TFragmentTreeItem item) const { return item && item->childCount() != 0; }
TFragmentTreeItem CFragmentTreeCtrl::GetRootItem() const { return topLevelItemCount() ? topLevelItem(0) : nullptr; }
TFragmentTreeItem CFragmentTreeCtrl::GetChildItem(TFragmentTreeItem item) const { return item && item->childCount() ? item->child(0) : nullptr; }
TFragmentTreeItem CFragmentTreeCtrl::GetParentItem(TFragmentTreeItem item) const { return item ? item->parent() : nullptr; }

TFragmentTreeItem CFragmentTreeCtrl::GetNextItem(TFragmentTreeItem item, unsigned int relation) const
{
	if (!item)
		return nullptr;
	if (relation != TVGN_NEXT && item->childCount())
		return item->child(0);

	TFragmentTreeItem current = item;
	while (current)
	{
		TFragmentTreeItem parent = current->parent();
		const int index = parent ? parent->indexOfChild(current) : indexOfTopLevelItem(current);
		const int count = parent ? parent->childCount() : topLevelItemCount();
		if (index + 1 < count)
			return parent ? parent->child(index + 1) : topLevelItem(index + 1);
		if (relation == TVGN_NEXT)
			return nullptr;
		current = parent;
	}
	return nullptr;
}

TFragmentTreeItem CFragmentTreeCtrl::GetNextVisibleItem(TFragmentTreeItem item) const { return itemBelow(item); }
TFragmentTreeItem CFragmentTreeCtrl::GetPrevVisibleItem(TFragmentTreeItem item) const { return itemAbove(item); }
TFragmentTreeItem CFragmentTreeCtrl::GetSelectedItem() const { return currentItem(); }
TFragmentTreeItem CFragmentTreeCtrl::GetFirstSelectedItem() const { const auto items = selectedItems(); return items.isEmpty() ? nullptr : items.front(); }
TFragmentTreeItem CFragmentTreeCtrl::GetNextSelectedItem(TFragmentTreeItem item) const
{
	const auto items = selectedItems();
	const int index = items.indexOf(item);
	return index >= 0 && index + 1 < items.size() ? items[index + 1] : nullptr;
}
void CFragmentTreeCtrl::SelectAll(bool select) { select ? QTreeWidget::selectAll() : clearSelection(); }
void CFragmentTreeCtrl::SelectItem(TFragmentTreeItem item) { if (item) { item->setSelected(true); setCurrentItem(item, 0, QItemSelectionModel::NoUpdate); } }
void CFragmentTreeCtrl::EnsureVisible(TFragmentTreeItem item) { if (item) scrollToItem(item); }
void CFragmentTreeCtrl::Expand(TFragmentTreeItem item, unsigned int action) { if (item) item->setExpanded(action == TVE_EXPAND); }
string CFragmentTreeCtrl::GetItemText(TFragmentTreeItem item) const { return item ? item->text(0).toUtf8().constData() : ""; }
void CFragmentTreeCtrl::SetItemText(TFragmentTreeItem item, const char* text) { if (item) item->setText(0, QString::fromUtf8(text)); }
quintptr CFragmentTreeCtrl::GetItemData(TFragmentTreeItem item) const { return item ? item->data(0, Qt::UserRole).toULongLong() : 0; }
void CFragmentTreeCtrl::SetItemData(TFragmentTreeItem item, quintptr data) { if (item) item->setData(0, Qt::UserRole, QVariant::fromValue<qulonglong>(data)); }
unsigned int CFragmentTreeCtrl::GetItemState(TFragmentTreeItem item, unsigned int mask) const
{
	if (!item)
		return 0;
	unsigned int state = 0;
	if (item->isSelected()) state |= TVIS_SELECTED;
	if (item->isExpanded()) state |= TVIS_EXPANDED;
	if (item->font(0).bold()) state |= TVIS_BOLD;
	return state & mask;
}
void CFragmentTreeCtrl::SetItemState(TFragmentTreeItem item, unsigned int state, unsigned int mask)
{
	if (!item)
		return;
	if (mask & TVIS_SELECTED) item->setSelected((state & TVIS_SELECTED) != 0);
	if (mask & TVIS_EXPANDED) item->setExpanded((state & TVIS_EXPANDED) != 0);
	if (mask & TVIS_BOLD) { QFont font = item->font(0); font.setBold((state & TVIS_BOLD) != 0); item->setFont(0, font); }
}
void CFragmentTreeCtrl::SetRedraw(bool redraw) { setUpdatesEnabled(redraw); if (redraw) viewport()->update(); }
void CFragmentTreeCtrl::GetScrollInfo(int, SCROLLINFO* info) const
{
	if (!info) return;
	info->nMin = verticalScrollBar()->minimum();
	info->nMax = verticalScrollBar()->maximum();
	info->nPos = verticalScrollBar()->value();
}
void CFragmentTreeCtrl::SetScrollInfo(int, const SCROLLINFO* info) { if (info) verticalScrollBar()->setValue(info->nPos); }

CFragmentBrowser::CFragmentBrowser(CMannFragmentEditor& fragEditor, QWidget* pParent)
	: QWidget(pParent)
	, m_treeCtrl(this)
	, m_cbContext(this)
	, m_editFilterTags(this)
	, m_editFilterFragmentIDs(this)
	, m_editAnimClipFilter(this)
	, m_chkShowSubFolders(tr("Sub Folders"), this)
	, m_chkShowEmptyFolders(tr("Show Empty"), this)
	, m_newEntry(this)
	, m_deleteEntry(this)
	, m_editEntry(this)
	, m_newID(this)
	, m_deleteID(this)
	, m_renameID(this)
	, m_tagDefEditor(this)
	, m_animDB(nullptr)
	, m_fragEditor(fragEditor)
	, m_CurrFile(this)
	, m_context(nullptr)
	, m_scopeContext(-1)
	, m_fragmentID(FRAGMENT_ID_INVALID)
	, m_option(0)
	, m_showSubFolders(true)
	, m_showEmptyFolders(true)
	, m_filterDelay(0.0f)
{
	KeepCorrectData();
	BuildUi();
}

CFragmentBrowser::~CFragmentBrowser()
{
	for (STreeFragmentData* pData : m_fragmentData)
		delete pData;
}

void CFragmentBrowser::BuildUi()
{
	auto* pLayout = new QVBoxLayout(this);
	pLayout->setContentsMargins(7, 6, 7, 4);
	pLayout->setSpacing(3);
	m_treeCtrl.SetBrowser(this);

	auto* pControls = new QGridLayout;
	pControls->setContentsMargins(0, 0, 0, 0);
	pControls->setHorizontalSpacing(5);
	pControls->setVerticalSpacing(3);
	pControls->addWidget(new QLabel(tr("Context:"), this), 0, 0);
	pControls->addWidget(&m_cbContext, 0, 1, 1, 2);
	m_CurrFile.setReadOnly(true);
	m_CurrFile.setFrame(false);
	m_CurrFile.setPlaceholderText(QString());
	m_CurrFile.setStyleSheet(QStringLiteral("QLineEdit { background: transparent; border: none; padding: 0px 2px; }"));
	pControls->addWidget(new QLabel(tr("Current ADB:"), this), 1, 0);
	pControls->addWidget(&m_CurrFile, 1, 1, 1, 2);

	m_editFilterFragmentIDs.setPlaceholderText(QString::fromUtf8(DEFAULT_FRAGMENT_ID_FILTER_TEXT.c_str()));
	m_editFilterTags.setPlaceholderText(QString::fromUtf8(DEFAULT_TAG_FILTER_TEXT.c_str()));
	m_editAnimClipFilter.setPlaceholderText(QString::fromUtf8(DEFAULT_ANIM_CLIP_FILTER_TEXT.c_str()));
	const QString filterStyle = QStringLiteral(
		"QLineEdit { background-color: rgb(248, 248, 248); color: rgb(55, 55, 55);"
		" border: 1px solid rgb(135, 135, 135); padding: 1px 4px; }");
	for (QLineEdit* pFilter : { &m_editFilterFragmentIDs, &m_editFilterTags, &m_editAnimClipFilter })
	{
		pFilter->setStyleSheet(filterStyle);
		pFilter->setFixedHeight(22);
	}
	auto addFilterRow = [this, pControls](int row, const char* szIcon, QLineEdit* pFilter, QWidget* pOption)
	{
		auto* pIcon = new QLabel(this);
		pIcon->setPixmap(CryIcon(szIcon).pixmap(16, 16));
		pIcon->setFixedSize(20, 20);
		pIcon->setAlignment(Qt::AlignCenter);
		pControls->addWidget(pIcon, row, 0, Qt::AlignCenter);
		pControls->addWidget(pFilter, row, 1);
		if (pOption)
			pControls->addWidget(pOption, row, 2);
	};
	addFilterRow(2, "icons:General/Filter.ico", &m_editFilterFragmentIDs, &m_chkShowSubFolders);
	addFilterRow(3, "icons:General/Search.ico", &m_editFilterTags, &m_chkShowEmptyFolders);
	addFilterRow(4, "icons:common/assets_animation.ico", &m_editAnimClipFilter, nullptr);
	pControls->setColumnStretch(1, 1);
	pControls->setColumnMinimumWidth(2, 105);
	pLayout->addLayout(pControls);

	m_treeCtrl.setMinimumHeight(120);
	pLayout->addWidget(&m_treeCtrl, 1);

	auto setupButton = [](QToolButton& button, const char* szIcon, const QString& text, const QString& tip)
	{
		button.setIcon(CryIcon(szIcon));
		button.setIconSize(QSize(16, 16));
		button.setText(text);
		button.setToolTip(tip);
		button.setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
		button.setMinimumHeight(23);
		button.setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
		button.setStyleSheet(QStringLiteral(
			"QToolButton { background-color: rgb(245, 245, 245); color: rgb(55, 55, 55);"
			" border: 1px solid rgb(155, 155, 155); padding: 1px 4px; }"
			"QToolButton:disabled { background-color: rgb(238, 238, 238); color: rgb(130, 130, 130); }"
			"QToolButton:hover { background-color: rgb(220, 235, 247); }"));
	};
	setupButton(m_newEntry, "icons:General/File_Add.ico", tr("New"), tr("New Fragment Entry"));
	setupButton(m_deleteEntry, "icons:General/Delete.ico", tr("Delete..."), tr("Delete Fragment Entry"));
	setupButton(m_editEntry, "icons:General/Edit.ico", tr("Edit"), tr("Edit Fragment Entries"));
	setupButton(m_newID, "icons:General/Folder_Add.ico", tr("New ID..."), tr("New Fragment ID"));
	setupButton(m_deleteID, "icons:General/Folder_Remove.ico", tr("Delete ID..."), tr("Delete Fragment ID"));
	setupButton(m_renameID, "icons:General/Edit.ico", tr("Edit ID..."), tr("Rename Fragment ID"));
	setupButton(m_tagDefEditor, "icons:General/Edit.ico", tr("Tag Definition Editor..."), tr("Open Tag Definition Editor"));
	auto* pButtons = new QGridLayout();
	pButtons->setContentsMargins(0, 0, 0, 0);
	pButtons->setHorizontalSpacing(3);
	pButtons->setVerticalSpacing(3);
	pButtons->addWidget(&m_newEntry, 0, 0);
	pButtons->addWidget(&m_deleteEntry, 0, 1);
	pButtons->addWidget(&m_editEntry, 0, 2);
	pButtons->addWidget(&m_newID, 1, 0);
	pButtons->addWidget(&m_deleteID, 1, 1);
	pButtons->addWidget(&m_renameID, 1, 2);
	pButtons->addWidget(&m_tagDefEditor, 2, 0, 1, 3);
	pLayout->addLayout(pButtons);

	m_chkShowSubFolders.SetCheck(m_showSubFolders);
	m_chkShowEmptyFolders.SetCheck(m_showEmptyFolders);
	m_treeCtrl.installEventFilter(this);
	connect(&m_treeCtrl, &QTreeWidget::itemSelectionChanged, this, &CFragmentBrowser::OnSelectionChanged);
	connect(&m_treeCtrl, &QTreeWidget::itemActivated, this, [this](QTreeWidgetItem*, int) { EditSelectedItem(); });
	connect(&m_treeCtrl, &QWidget::customContextMenuRequested, this, &CFragmentBrowser::OnTreeContextMenu);
	connect(&m_cbContext, qOverload<int>(&QComboBox::currentIndexChanged), this, [this](int) { OnChangeContext(); });
	connect(&m_editFilterTags, &QLineEdit::textChanged, this, [this] { OnChangeFilterTags(); });
	connect(&m_editFilterFragmentIDs, &QLineEdit::textChanged, this, [this] { OnChangeFilterFragments(); });
	connect(&m_editAnimClipFilter, &QLineEdit::textChanged, this, [this] { OnChangeFilterAnimClip(); });
	connect(&m_chkShowSubFolders, &QCheckBox::toggled, this, [this] { OnToggleSubfolders(); });
	connect(&m_chkShowEmptyFolders, &QCheckBox::toggled, this, [this] { OnToggleShowEmpty(); });
	connect(&m_newEntry, &QToolButton::clicked, this, &CFragmentBrowser::OnNewBtn);
	connect(&m_deleteEntry, &QToolButton::clicked, this, &CFragmentBrowser::OnDeleteBtn);
	connect(&m_editEntry, &QToolButton::clicked, this, &CFragmentBrowser::OnEditBtn);
	connect(&m_newID, &QToolButton::clicked, this, &CFragmentBrowser::OnNewDefinitionBtn);
	connect(&m_deleteID, &QToolButton::clicked, this, &CFragmentBrowser::OnDeleteDefinitionBtn);
	connect(&m_renameID, &QToolButton::clicked, this, &CFragmentBrowser::OnRenameDefinitionBtn);
	connect(&m_tagDefEditor, &QToolButton::clicked, this, &CFragmentBrowser::OnTagDefEditorBtn);

	UpdateControlEnabledStatus();
}

void CFragmentBrowser::SaveLayout(const XmlNodeRef& xmlLayout)
{
	MannUtils::SaveCheckboxToXml(xmlLayout, "SubFoldersCheckbox", m_chkShowSubFolders.GetCheck() != 0);
	MannUtils::SaveCheckboxToXml(xmlLayout, "EmptyFoldersCheckbox", m_chkShowEmptyFolders.GetCheck() != 0);
}

void CFragmentBrowser::LoadLayout(const XmlNodeRef& xmlLayout)
{
	bool showSubFolders = m_chkShowSubFolders.GetCheck() != 0;
	bool showEmptyFolders = m_chkShowEmptyFolders.GetCheck() != 0;
	MannUtils::LoadCheckboxFromXml(xmlLayout, "SubFoldersCheckbox", showSubFolders);
	MannUtils::LoadCheckboxFromXml(xmlLayout, "EmptyFoldersCheckbox", showEmptyFolders);
	m_chkShowSubFolders.SetCheck(showSubFolders);
	m_chkShowEmptyFolders.SetCheck(showEmptyFolders);

	OnToggleSubfolders();
	OnToggleShowEmpty();
}

void CFragmentBrowser::Update()
{
	static CTimeValue timeLast = gEnv->pTimer->GetAsyncTime();

	CTimeValue timeNow = gEnv->pTimer->GetAsyncTime();
	CTimeValue deltaTime = timeNow - timeLast;
	timeLast = timeNow;

	if (m_filterDelay > 0.0f)
	{
		m_filterDelay -= deltaTime.GetSeconds();

		if (m_filterDelay <= 0.0f)
		{
			m_filterDelay = 0.0f;
			RebuildAll();
		}
	}
}

void CFragmentBrowser::UpdateControlEnabledStatus()
{
	int numSelectedItems = 0;
	bool canEdit = false;
	if (TFragmentTreeItem item = m_treeCtrl.GetFirstSelectedItem())
	{
		canEdit = true;
		do
		{
			if (m_treeCtrl.ItemHasChildren(item) || !m_treeCtrl.GetParentItem(item))
			{
				canEdit = false;
			}
			++numSelectedItems;
		}
		while (item = m_treeCtrl.GetNextSelectedItem(item));
	}

	m_editEntry.setEnabled(canEdit);

	TFragmentTreeItem item = m_treeCtrl.GetSelectedItem();
	if (!item || m_treeCtrl.ItemHasChildren(item) || !m_treeCtrl.GetParentItem(item) || numSelectedItems != 1)
	{
		m_deleteEntry.setEnabled(false);
	}
	else
	{
		m_deleteEntry.setEnabled(true);
	}

	if (!item || numSelectedItems != 1)
	{
		m_newEntry.setEnabled(false);
		m_renameID.setEnabled(false);
		m_deleteID.setEnabled(false);
	}
	else
	{
		m_newEntry.setEnabled(true);
		m_renameID.setEnabled(true);
		m_deleteID.setEnabled(true);
	}
}

void CFragmentBrowser::SetContext(SMannequinContexts& context)
{
	m_context = &context;

	m_cbContext.ResetContent();
	const uint32 numContexts = context.m_contextData.size();
	for (uint32 i = 0; i < numContexts; i++)
	{
		m_cbContext.AddString(context.m_contextData[i].name);
	}
	m_cbContext.SetCurSel(0);

	if (context.m_controllerDef)
	{
		SetScopeContext(0);
	}
}

void CFragmentBrowser::RebuildAll()
{
	// Get selected, expanded items and the current scrollbar position
	std::vector<string> previousSelected;
	GetSelectedNodeFullTexts(previousSelected);

	CTreeCtrlExpansionStateSaver expansionStateSaver(*this);
	expansionStateSaver.Save();

	SCROLLINFO previousScrollInfo{ 0 };
	m_treeCtrl.GetScrollInfo(SB_VERT, &previousScrollInfo);

	m_treeCtrl.SetRedraw(FALSE);

	// Clear old data
	m_fragEditor.FlushChanges();

	// WARNING: clear m_fragmentItems before m_TreeCtrl.DeleteAllItems() because
	//   DeleteAllItems() might still send a SelectItem message, which will
	//   do a lookup in the m_fragmentItems and subsequently the context,
	//   which could be switched already
	m_fragmentItems.clear();
	m_boldItems.clear();

	m_treeCtrl.DeleteAllItems();
	for (uint32 i = 0; i < m_fragmentData.size(); i++)
	{
		delete(m_fragmentData[i]);
	}
	m_fragmentData.resize(0);

	// Fill new data & try to reselect currently selected item
	if (m_animDB)
	{
		const CTagDefinition& fragDefs = m_animDB->GetFragmentDefs();
		const uint32 numFrags = fragDefs.GetNum();

		for (uint32 i = 0; i < numFrags; i++)
		{
			const string fragTagName = fragDefs.GetTagName(i);
			TFragmentTreeItem item = m_treeCtrl.InsertItem(fragTagName, IMAGE_FOLDER, IMAGE_FOLDER, nullptr, FRAGMENT_TREE_SORT);
			m_fragmentItems.push_back(item);
		}

		for (uint32 i = 0; i < numFrags; i++)
		{
			BuildFragment(i);
		}

		if (!m_showEmptyFolders)
		{
			for (uint32 i = 0; i < numFrags; i++)
			{
				if (!m_treeCtrl.ItemHasChildren(m_fragmentItems[i]))
				{
					m_treeCtrl.DeleteItem(m_fragmentItems[i]);
					m_fragmentItems[i] = 0;
				}
			}
		}

		if (!m_filterFragmentIDText.empty())
		{
			for (uint32 i = 0; i < numFrags; i++)
			{
				if (m_fragmentItems[i] != 0)
				{
					string fragTagName = fragDefs.GetTagName(i);
					fragTagName.MakeLower();
					if (fragTagName.find(m_filterFragmentIDText) == string::npos)
					{
						m_treeCtrl.DeleteItem(m_fragmentItems[i]);
						m_fragmentItems[i] = 0;
					}
				}
			}
		}

		int indexSelected = 0;

		TFragmentTreeItem currentItem = m_treeCtrl.GetRootItem();
		while (currentItem)
		{
			const string pathName = GetNodePathName(currentItem);

			// Tries to reselect all items
			if (indexSelected < previousSelected.size())
			{
				if (previousSelected[indexSelected] == pathName)
				{
					m_treeCtrl.SetItemState(currentItem, TVIS_SELECTED, TVIS_SELECTED);
					indexSelected++;
				}
			}

			currentItem = m_treeCtrl.GetNextItem(currentItem);
		}

		expansionStateSaver.Restore();
	}

	OnSelectionChanged();
	m_treeCtrl.SetRedraw(TRUE);

	// Tries to reset the scrollbar position
	SCROLLINFO currentScrollInfo{ 0 };
	m_treeCtrl.GetScrollInfo(SB_VERT, &currentScrollInfo);
	currentScrollInfo.nPos = crymath::clamp(previousScrollInfo.nPos, currentScrollInfo.nMin, currentScrollInfo.nMax);
	m_treeCtrl.SetScrollInfo(SB_VERT, &currentScrollInfo);
}

void CFragmentBrowser::SetDatabase(IAnimationDatabase* animDB)
{
	if (m_animDB != animDB)
	{
		m_animDB = animDB;

		RebuildAll();

		if (m_animDB)
		{
			if (m_fragmentID != FRAGMENT_ID_INVALID)
			{
				m_boldItems.resize(0);
				SelectFragment(m_fragmentID, m_tagState, m_option);
			}
		}
		else
		{
			ClearSelectedItemData();
		}
	}
}

TFragmentTreeItem CFragmentBrowser::FindFragmentItem(FragmentID fragmentID, const SFragTagState& tagState, uint32 option) const
{
	for (uint32 i = 0; i < m_fragmentData.size(); i++)
	{
		STreeFragmentData& fragData = *m_fragmentData[i];
		if ((fragData.fragID == fragmentID) && (fragData.tagState == tagState) && (fragData.option == option))
		{
			return fragData.item;
		}
	}

	return NULL;
}

bool CFragmentBrowser::SelectFragments(const std::vector<FragmentID>& fragmentIDs, const std::vector<SFragTagState>& tagStates, const std::vector<uint32>& options)
{
	bool bRet = false;
	std::vector<TFragmentTreeItem> newBoldItems;
	std::vector<FragmentID> newFragmentIDs;
	std::vector<SFragTagState> newTagStates;
	std::vector<uint32> newOptions;

	m_treeCtrl.SelectAll(FALSE);
	for (size_t i = 0; i < fragmentIDs.size(); ++i)
	{
		SFragTagState bestTagState;
		uint32 numOptions = m_animDB->FindBestMatchingTag(SFragmentQuery(fragmentIDs[i], tagStates[i]), &bestTagState);
		if (numOptions > 0)
		{
			uint32 option = options[i] % numOptions;
			TFragmentTreeItem selItem = FindFragmentItem(fragmentIDs[i], bestTagState, option);

			if (selItem)
			{
				newBoldItems.push_back(selItem);
				newFragmentIDs.push_back(fragmentIDs[i]);
				newTagStates.push_back(bestTagState);
				newOptions.push_back(option);

				//--- Found tag node
				TFragmentTreeItem fragItem = m_treeCtrl.GetParentItem(selItem);
				m_treeCtrl.Expand(fragItem, TVE_EXPAND);
				m_treeCtrl.SelectItem(selItem);

				bRet = true;
			}
		}
	}

	CMannequinDialog::GetCurrentInstance()->UpdateForFragment();

	if (bRet)
	{
		SetEditItem(newBoldItems, newFragmentIDs, newTagStates, newOptions);
		m_fragEditor.SetFragment(newFragmentIDs[0], newTagStates[0], newOptions[0]);

		CMannequinDialog::GetCurrentInstance()->ShowFragmentEditor();
		m_fragEditor.update();
	}

	return bRet;
}

bool CFragmentBrowser::SelectFragment(FragmentID fragmentID, const SFragTagState& tagState, uint32 option)
{
	std::vector<FragmentID> fragmentIDs;
	fragmentIDs.push_back(fragmentID);

	std::vector<SFragTagState> tagStates;
	tagStates.push_back(tagState);

	std::vector<uint32> options;
	options.push_back(option);

	return SelectFragments(fragmentIDs, tagStates, options);
}

IAnimationDatabase* CFragmentBrowser::FindHostDatabase(uint32 contextID, const SFragTagState& tagState) const
{
	const SScopeContextData* contextData = m_context->GetContextDataForID(tagState.globalTags, contextID, eMEM_FragmentEditor);
	if (contextData && contextData->database)
	{
		return contextData->database;
	}

	return m_animDB;
}

bool CFragmentBrowser::SetTagState(const std::vector<SFragTagState>& newTagsVec)
{
	bool isChanged = false;
	std::vector<uint32> newOptions;

	// Creating index buffer to use data from m_options
	// in reverse sorted order
	// without sorting of m_options.
	std::vector<size_t> inds;
	inds.reserve(m_options.size());
	inds.push_back(m_options.size() - 1);
	for (int i = m_options.size() - 2; i >= 0; --i)
	{
		inds.push_back(i);
		if (m_options[inds[inds.size() - 2]] < m_options[i])
		{
			size_t k = inds.size() - 1;
			for (; k >= 1; --k)
			{
				if (m_options[inds[k - 1]] < m_options[i])
					inds[k] = inds[k - 1];
				else
					break;
			}
			inds[k] = i;
		}
	}

	for (size_t index = 0; index < inds.size(); ++index)
	{
		size_t i = inds[index];
		FragmentID fragmentID = m_fragmentIDs[i];
		uint32 newOption = m_options[i];
		if ((fragmentID != FRAGMENT_ID_INVALID) && (newTagsVec[i] != m_tagStates[i]))
		{
			// Ensure edited fragment is stored
			m_fragEditor.FlushChanges();

			SFragmentQuery query(fragmentID, m_tagStates[i], m_options[i]);
			const CFragment* fragment = m_animDB->GetBestEntry(query);
			if (fragment)
			{
				IMannequin& mannequinSys = gEnv->pGameFramework->GetMannequinInterface();
				newOption = mannequinSys.GetMannequinEditorManager()->AddFragmentEntry(m_animDB, fragmentID, newTagsVec[i], *fragment);
				bool res = mannequinSys.GetMannequinEditorManager()->DeleteFragmentEntry(m_animDB, fragmentID, m_tagStates[i], m_options[i]);
				// if impossible to remove old fragment entry
				// we have to remove new one to exclude dublications
				if (!res)
				{
					mannequinSys.GetMannequinEditorManager()->DeleteFragmentEntry(m_animDB, fragmentID, newTagsVec[i], newOption);
					newOption = m_options[i];
				}
			}

			RebuildFragment(fragmentID);
			isChanged = true;
		}
		newOptions.push_back(newOption);
	}

	if (isChanged)
	{
		return SelectFragments(m_fragmentIDs, newTagsVec, newOptions);
	}

	return false;
}

enum
{
	CMD_COPY_SELECTED_TEXT = 1,
	CMD_COPY,
	CMD_PASTE,
	CMD_PASTE_INTO,
	CMD_FIND_FRAGMENT_REFERENCES,
	CMD_FIND_TAG_REFERENCES,
};

void CFragmentBrowser::OnTreeContextMenu(const QPoint& position)
{
	TFragmentTreeItem clickedItem = m_treeCtrl.itemAt(position);
	if (clickedItem && !clickedItem->isSelected())
	{
		m_treeCtrl.clearSelection();
		m_treeCtrl.SelectItem(clickedItem);
	}

	TFragmentTreeItem item = m_treeCtrl.GetFirstSelectedItem();
	if (!item || m_treeCtrl.GetNextSelectedItem(item))
		return;

	QMenu menu(this);

	const string selectedNodeText = m_treeCtrl.GetItemText(item).GetString();

	// Copy functionality
	if (!selectedNodeText.empty())
	{
		menu.addAction(tr("Copy Name"))->setData(CMD_COPY_SELECTED_TEXT);
		menu.addAction(tr("Copy\tCtrl+C"))->setData(CMD_COPY);
		QAction* pPaste = menu.addAction(tr("Paste\tCtrl+V"));
		pPaste->setData(CMD_PASTE);
		pPaste->setEnabled(!m_copiedItems.empty());
		QAction* pPasteInto = menu.addAction(tr("Paste Into...\tCtrl+Shift+V"));
		pPasteInto->setData(CMD_PASTE_INTO);
		pPasteInto->setEnabled(!m_copiedItems.empty());
		menu.addSeparator();
	}

	// Search functionality
	TFragmentTreeItem root = m_treeCtrl.GetParentItem(item);
	if (root != NULL)
	{
		menu.addAction(tr("Find Tag Transitions"))->setData(CMD_FIND_TAG_REFERENCES);
	}
	menu.addAction(tr("Find Fragment Transitions"))->setData(CMD_FIND_FRAGMENT_REFERENCES);

	QAction* pSelectedAction = menu.exec(m_treeCtrl.viewport()->mapToGlobal(position));
	if (!pSelectedAction)
		return;
	const int res = pSelectedAction->data().toInt();

	CMannequinDialog* pMannequinDialog = CMannequinDialog::GetCurrentInstance();

	switch (res)
	{
	case CMD_COPY_SELECTED_TEXT:
		{
			CClipboard clipboard;
			clipboard.PutString(selectedNodeText.c_str());
			break;
		}
	case CMD_FIND_FRAGMENT_REFERENCES:
		{
			// Find highest root (the fragment)
			while (root != NULL)
			{
				item = root;
				root = m_treeCtrl.GetParentItem(item);
			}

			const string fragmentName = m_treeCtrl.GetItemText(item).GetString();

			if (pMannequinDialog != NULL)
			{
				pMannequinDialog->FindFragmentReferences(fragmentName);
			}
		} break;
	case CMD_FIND_TAG_REFERENCES:
		{
			// GetSelectedNodeText (used earlier) doesn't actually get the text on the node...
			const string tagName = m_treeCtrl.GetItemText(item).GetString();

			if (pMannequinDialog != NULL)
			{
				pMannequinDialog->FindTagReferences(tagName);
			}
		} break;
	case CMD_COPY:
		OnMenuCopy();
		break;
	case CMD_PASTE:
		OnMenuPaste(false);
		break;
	case CMD_PASTE_INTO:
		OnMenuPaste(true);
		break;
	}
}

void CFragmentBrowser::OnMenuCopy()
{
	//--- Copy
	m_fragEditor.FlushChanges();

	const TFragmentTreeItem copySourceItem = m_treeCtrl.GetSelectedItem();
	const STreeFragmentData* const pFragmentDataCopy = (STreeFragmentData*)m_treeCtrl.GetItemData(copySourceItem);
	const FragmentID fragmentID = pFragmentDataCopy ? pFragmentDataCopy->fragID : m_animDB->GetFragmentID(m_treeCtrl.GetItemText(copySourceItem));

	// Copy fragmentID data (if present) when selecting a fragmentID
	m_copiedFragmentIDData.fragmentID = FRAGMENT_ID_INVALID;

	if (!pFragmentDataCopy && (fragmentID != FRAGMENT_ID_INVALID))
	{
		m_copiedFragmentIDData.fragmentID = fragmentID;
		m_copiedFragmentIDData.fragmentDef = m_context->m_controllerDef->GetFragmentDef(fragmentID);

		const CTagDefinition* const pSubTagDefinition = m_animDB->GetFragmentDefs().GetSubTagDefinition(fragmentID);
		m_copiedFragmentIDData.subTagDefinitionFilename = pSubTagDefinition ? pSubTagDefinition->GetFilename() : "";
	}

	m_copiedItems.clear();

	if (!pFragmentDataCopy || pFragmentDataCopy->tagSet)
	{
		// Copy all fragments matching the given tag set or FragmentID
		const SFragTagState& sharedTagState = pFragmentDataCopy ? pFragmentDataCopy->tagState : SFragTagState();
		const CTagDefinition& globalTagDef = m_animDB->GetTagDefs();
		const CTagDefinition* pFragTagDef = m_animDB->GetFragmentDefs().GetSubTagDefinition(fragmentID);
		const uint32 numTagSets = m_animDB->GetTotalTagSets(fragmentID);
		for (uint32 itTagSets = 0; itTagSets < numTagSets; ++itTagSets)
		{
			SFragTagState entryTagState;
			const uint32 numOptions = m_animDB->GetTagSetInfo(fragmentID, itTagSets, entryTagState);
			const bool globalTagsMatch = globalTagDef.Contains(entryTagState.globalTags, sharedTagState.globalTags);
			const bool fragmentTagsMatch = !pFragTagDef || pFragTagDef->Contains(entryTagState.fragmentTags, sharedTagState.fragmentTags);
			const bool subFolders = m_chkShowSubFolders.GetCheck() != 0;
			const bool tagsMatch = subFolders ? globalTagsMatch && fragmentTagsMatch : sharedTagState == entryTagState;
			if (!tagsMatch)
			{
				continue;
			}

			// Strip parent tags out
			const TFragmentTreeItem parentItem = m_treeCtrl.GetParentItem(copySourceItem);
			const STreeFragmentData* const pParentViewData = parentItem ? (STreeFragmentData*)m_treeCtrl.GetItemData(parentItem) : 0;
			if (pParentViewData)
			{
				entryTagState.globalTags = globalTagDef.GetDifference(entryTagState.globalTags, pParentViewData->tagState.globalTags);
				entryTagState.fragmentTags = pFragTagDef ? pFragTagDef->GetDifference(entryTagState.fragmentTags, pParentViewData->tagState.fragmentTags) : entryTagState.fragmentTags;
			}

			// Copy fragments
			for (uint32 itOptions = 0; itOptions < numOptions; ++itOptions)
			{
				const CFragment* const pFragment = m_animDB->GetEntry(fragmentID, itTagSets, itOptions);
				CRY_ASSERT(pFragment);
				m_copiedItems.push_back(SCopyItem(*pFragment, entryTagState));
			}
		}
	}
	else
	{
		// Copy selected fragment
		SFragmentQuery query(pFragmentDataCopy->fragID, pFragmentDataCopy->tagState, pFragmentDataCopy->option);
		const CFragment* cloneFrag = m_animDB->GetBestEntry(query);
		if (cloneFrag != NULL)
		{
			m_copiedItems.push_back(SCopyItem(*cloneFrag, SFragTagState()));
		}
	}
}

void CFragmentBrowser::OnMenuPaste(bool advancedPaste)
{
	if (m_copiedFragmentIDData.fragmentID != FRAGMENT_ID_INVALID)
	{
		const TFragmentTreeItem targetItem = m_treeCtrl.GetSelectedItem();
		const STreeFragmentData* const pFragmentDataTo = (STreeFragmentData*)m_treeCtrl.GetItemData(targetItem);

		if (!pFragmentDataTo && !advancedPaste)
		{
			if (!AddNewDefinition(true))
			{
				return;
			}
		}
	}

	if (!m_copiedItems.empty())
	{
		m_fragEditor.FlushChanges();

		const TFragmentTreeItem targetItem = m_treeCtrl.GetSelectedItem();
		const STreeFragmentData* const pFragmentDataTo = (STreeFragmentData*)m_treeCtrl.GetItemData(targetItem);

		IMannequin& mannequinSys = gEnv->pGameFramework->GetMannequinInterface();
		const FragmentID destFragmentID = pFragmentDataTo ? pFragmentDataTo->fragID : m_animDB->GetFragmentID(m_treeCtrl.GetItemText(targetItem));
		SFragTagState copyBaseTagState = pFragmentDataTo ? pFragmentDataTo->tagState : SFragTagState();

		if (advancedPaste)
		{
			// Advanced pasting: let the user change the destination base tag state
			CMannAdvancedPasteDialog advancedPasteDialog(*m_animDB, destFragmentID, copyBaseTagState);
			if (advancedPasteDialog.DoModal() == IDOK)
			{
				copyBaseTagState = advancedPasteDialog.GetTagState();
			}
			else
			{
				return;
			}
		}

		for (TCopiedItems::const_iterator itCopiedItems = m_copiedItems.begin(); itCopiedItems != m_copiedItems.end(); ++itCopiedItems)
		{
			if (destFragmentID != FRAGMENT_ID_INVALID)
			{
				// Convert tag state
				// For fragment tags, we need to do a CRC look-up since the tag definitions might not be the exact same
				SFragTagState insertionTagState = copyBaseTagState;
				const CTagDefinition& globalTagDef = m_animDB->GetTagDefs();
				const CTagDefinition* pFragTagDefDest = m_animDB->GetFragmentDefs().GetSubTagDefinition(destFragmentID);
				const CTagDefinition* pFragTagDefSource = m_animDB->GetFragmentDefs().GetSubTagDefinition(destFragmentID);

				const auto transferTags = [](const CTagDefinition& sourceDef, const CTagDefinition& destDef, const TagState& sourceTagState, TagState& destTagState)
				{
					const TagID numSourceTags = sourceDef.GetNum();
					for (TagID itSourceTags = 0; itSourceTags < numSourceTags; ++itSourceTags)
					{
						if (sourceDef.IsSet(sourceTagState, itSourceTags))
						{
							// Tag set in the source state, set it in the destination only if there's no tag set within the same group
							const TagID destTagID = destDef.Find(sourceDef.GetTagCRC(itSourceTags));
							const TagGroupID groupId = destTagID != TAG_ID_INVALID ? destDef.GetGroupID(destTagID) : GROUP_ID_NONE;
							const bool nonExclusive = groupId == GROUP_ID_NONE || !destDef.IsGroupSet(destTagState, groupId);
							if (destTagID != TAG_ID_INVALID && nonExclusive)
							{
								destDef.Set(destTagState, destTagID, true);
							}
						}
					}
				};
				transferTags(globalTagDef, globalTagDef, itCopiedItems->tagState.globalTags, insertionTagState.globalTags);
				if (pFragTagDefSource && pFragTagDefDest)
				{
					transferTags(*pFragTagDefSource, *pFragTagDefDest, itCopiedItems->tagState.fragmentTags, insertionTagState.fragmentTags);
				}

				const uint32 newOption = mannequinSys.GetMannequinEditorManager()->AddFragmentEntry(m_animDB, destFragmentID, insertionTagState, itCopiedItems->fragment);

				const bool isLast = itCopiedItems + 1 == m_copiedItems.end();
				if (isLast)
				{
					RebuildFragment(destFragmentID);
					SelectFragment(destFragmentID, insertionTagState, newOption);
				}
			}
		}
	}
}

bool CFragmentBrowser::eventFilter(QObject* pWatched, QEvent* pEvent)
{
	if (pWatched != &m_treeCtrl || pEvent->type() != QEvent::KeyPress || !m_animDB)
		return QWidget::eventFilter(pWatched, pEvent);

	auto* pKeyEvent = static_cast<QKeyEvent*>(pEvent);
	switch (pKeyEvent->key())
	{
	case Qt::Key_C:
		if (pKeyEvent->modifiers() & Qt::ControlModifier)
		{
			OnMenuCopy();
			return true;
		}
		break;
	case Qt::Key_V:
		if (pKeyEvent->modifiers() & Qt::ControlModifier)
		{
			const bool advancedPaste = (pKeyEvent->modifiers() & Qt::ShiftModifier) != 0;
			OnMenuPaste(advancedPaste);
			return true;
		}
		break;
	case Qt::Key_Delete:
		OnDeleteBtn();
		return true;
	case Qt::Key_Return:
	case Qt::Key_Enter:
		EditSelectedItem();
		return true;
	default:
		break;
	}
	return QWidget::eventFilter(pWatched, pEvent);
}

void CFragmentBrowser::SetEditItem(const std::vector<TFragmentTreeItem>& boldItems, std::vector<FragmentID> fragmentIDs, const std::vector<SFragTagState>& tagStates, const std::vector<uint32>& options)
{
	if (!m_boldItems.empty())
	{
		for (auto it = m_boldItems.begin(); it != m_boldItems.end(); ++it)
		{
			m_treeCtrl.SetItemState(*it, 0, TVIS_BOLD);
		}
	}

	m_boldItems = boldItems;
	if (!m_boldItems.empty())
	{
		for (auto it = m_boldItems.begin(); it != m_boldItems.end(); ++it)
		{
			m_treeCtrl.SetItemState(*it, TVIS_BOLD, TVIS_BOLD);
		}
	}
	m_fragmentID = fragmentIDs.empty() ? FRAGMENT_ID_INVALID : fragmentIDs[0];
	m_fragmentIDs = fragmentIDs;
	m_tagState = tagStates.empty() ? SFragTagState() : tagStates[0];
	m_tagStates = tagStates;
	m_option = options.empty() ? 0 : options[0];
	m_options = options;
	KeepCorrectData();
}

void CFragmentBrowser::SetADBFileNameTextToCurrent()
{
	TFragmentTreeItem rootItem = m_treeCtrl.GetSelectedItem();
	if (rootItem)
	{
		while (m_treeCtrl.GetParentItem(rootItem) != NULL)
			rootItem = m_treeCtrl.GetParentItem(rootItem);

		const string idName = m_treeCtrl.GetItemText(rootItem).GetString();
		const char* filename = m_animDB == NULL ? "" : m_animDB->FindSubADBFilenameForID(m_animDB->GetFragmentID(idName.c_str()));

		string adbName = PathUtil::GetFile(filename);
		m_CurrFile.SetWindowText(adbName.c_str());
	}
}

void CFragmentBrowser::OnSelectionChanged()
{
	UpdateControlEnabledStatus();
	SetADBFileNameTextToCurrent();
}

void CFragmentBrowser::OnChangeFilterTags()
{
	char filterBuffer[1024] = {};
	m_editFilterTags.GetWindowText(filterBuffer, CRY_ARRAY_COUNT(filterBuffer));
	string filter = filterBuffer;

	if (!filter.empty() && filter[0] != DEFAULT_TAG_FILTER_TEXT[0] && filter != m_filterText)
	{
		m_filterText = filter;
		m_filterDelay = FILTER_DELAY_SECONDS;

		int Position = 0;
		string token;

		m_filters.clear();
		token = filter.Tokenize(" ", Position);
		while (!token.empty())
		{
			m_filters.push_back(token.MakeLower());
			token = filter.Tokenize(" ", Position);
		}

		// The RebuildAll() is now called in Update() when the filter delay reaches 0
	}

	if (filter.empty())
	{
		m_editFilterTags.SetWindowText(DEFAULT_TAG_FILTER_TEXT.c_str());
		m_editFilterTags.SetSel(0, static_cast<int>(DEFAULT_TAG_FILTER_TEXT.length()));
	}
}

void CFragmentBrowser::OnChangeFilterFragments()
{
	char filterBuffer[1024] = {};
	m_editFilterFragmentIDs.GetWindowText(filterBuffer, CRY_ARRAY_COUNT(filterBuffer));
	string filter = filterBuffer;

	if (!filter.empty() && filter[0] != DEFAULT_FRAGMENT_ID_FILTER_TEXT[0] && filter != m_filterFragmentIDText)
	{
		m_filterFragmentIDText = filter.MakeLower();
		m_filterDelay = FILTER_DELAY_SECONDS;

		// The RebuildAll() is now called in Update() when the filter delay reaches 0
	}

	if (filter.empty())
	{
		m_editFilterFragmentIDs.SetWindowText(DEFAULT_FRAGMENT_ID_FILTER_TEXT.c_str());
		m_editFilterFragmentIDs.SetSel(0, static_cast<int>(DEFAULT_FRAGMENT_ID_FILTER_TEXT.length()));
	}
}

void CFragmentBrowser::OnChangeFilterAnimClip()
{
	char filterBuffer[1024] = {};
	m_editAnimClipFilter.GetWindowText(filterBuffer, CRY_ARRAY_COUNT(filterBuffer));
	string filter = filterBuffer;

	if (!filter.empty() && filter[0] != DEFAULT_ANIM_CLIP_FILTER_TEXT[0] && filter != m_filterAnimClipText)
	{
		m_filterAnimClipText = filter.MakeLower();
		m_filterDelay = FILTER_DELAY_SECONDS;

		// The RebuildAll() is now called in Update() when the filter delay reaches 0
	}

	if (filter.empty())
	{
		m_editAnimClipFilter.SetWindowText(DEFAULT_ANIM_CLIP_FILTER_TEXT.c_str());
		m_editAnimClipFilter.SetSel(0, static_cast<int>(DEFAULT_ANIM_CLIP_FILTER_TEXT.length()));
	}
}

void CFragmentBrowser::OnToggleSubfolders()
{
	bool newCheck = (m_chkShowSubFolders.GetCheck() != 0);

	if (newCheck != m_showSubFolders)
	{
		m_showSubFolders = newCheck;
		RebuildAll();
	}
}

void CFragmentBrowser::OnToggleShowEmpty()
{
	bool newCheck = (m_chkShowEmptyFolders.GetCheck() != 0);

	if (newCheck != m_showEmptyFolders)
	{
		m_showEmptyFolders = newCheck;
		RebuildAll();
	}
}

void CFragmentBrowser::OnTagDefEditorBtn()
{
	CMannequinDialog::GetCurrentInstance()->LaunchTagDefinitionEditor();
}

FragmentID CFragmentBrowser::GetSelectedFragmentId() const
{
	const TFragmentTreeItem item = m_treeCtrl.GetSelectedItem();
	if (!item)
	{
		return FRAGMENT_ID_INVALID;
	}

	const STreeFragmentData* pFragData = reinterpret_cast<STreeFragmentData*>(m_treeCtrl.GetItemData(item));
	if (!pFragData)
	{
		const size_t fragmentItemsCount = m_fragmentItems.size();
		for (size_t i = 0; i < fragmentItemsCount; ++i)
		{
			if (m_fragmentItems[i] == item)
			{
				const FragmentID fragmentId = static_cast<FragmentID>(i);
				return fragmentId;
			}
		}
		return FRAGMENT_ID_INVALID;
	}

	const FragmentID fragmentId = pFragData->fragID;
	return fragmentId;
}

string CFragmentBrowser::GetSelectedNodeText() const
{
	if (TFragmentTreeItem item = m_treeCtrl.GetSelectedItem())
		return GetItemText(item);
	else
		return "";
}

void CFragmentBrowser::GetSelectedNodeTexts(std::vector<string>& outTexts) const
{
	outTexts.resize(0);
	if (TFragmentTreeItem item = m_treeCtrl.GetFirstSelectedItem())
	{
		do
		{
			outTexts.push_back(GetItemText(item));
		}
		while (item = m_treeCtrl.GetNextSelectedItem(item));
	}
}

void CFragmentBrowser::GetSelectedNodeFullTexts(std::vector<string>& outTexts) const
{
	TFragmentTreeItem currentItem = m_treeCtrl.GetFirstSelectedItem();
	while (currentItem)
	{
		outTexts.push_back(GetNodePathName(currentItem));
		currentItem = m_treeCtrl.GetNextSelectedItem(currentItem);
	}
}

void CFragmentBrowser::GetExpandedNodes(std::vector<string>& outExpanedNodes) const
{
	TFragmentTreeItem currentItem = m_treeCtrl.GetRootItem();
	while (currentItem)
	{
		if (m_treeCtrl.GetItemState(currentItem, TVIS_EXPANDED) & TVIS_EXPANDED)
		{
			outExpanedNodes.push_back(GetNodePathName(currentItem));
		}

		currentItem = m_treeCtrl.GetNextItem(currentItem);
	}
}

string CFragmentBrowser::GetNodePathName(const TFragmentTreeItem item) const
{
	string pathName = m_treeCtrl.GetItemText(item).GetString();
	TFragmentTreeItem parentItem = m_treeCtrl.GetParentItem(item);

	while (parentItem)
	{
		pathName = string(m_treeCtrl.GetItemText(parentItem).GetString()) + '/' + pathName;
		parentItem = m_treeCtrl.GetParentItem(parentItem);
	}
	
	return pathName;
}

void CFragmentBrowser::OnChangeContext()
{
	SetScopeContext(m_cbContext.GetCurSel());
}

void CFragmentBrowser::SetScopeContext(int scopeContextID)
{
	const bool rangeValid = (0 <= scopeContextID) && (scopeContextID < m_context->m_contextData.size());
	const int modifiedScopeContextID = rangeValid ? scopeContextID : -1;

	if (modifiedScopeContextID != m_scopeContext)
	{
		m_scopeContext = modifiedScopeContextID;

		IAnimationDatabase* const pAnimationDatabase = rangeValid ? m_context->m_contextData[modifiedScopeContextID].database : NULL;

		SetDatabase(pAnimationDatabase);

		m_cbContext.SetCurSel(modifiedScopeContextID);

		if (m_onScopeContextChangedCallback)
		{
			m_onScopeContextChangedCallback();
		}
	}
}

void CFragmentBrowser::OnDeleteBtn()
{
	if (!m_animDB)
		return;

	const FragmentID selectedFragmentId = GetSelectedFragmentId();
	if (selectedFragmentId == FRAGMENT_ID_INVALID)
		return;

	if (TFragmentTreeItem item = m_treeCtrl.GetSelectedItem())
	{
		string message;
		const char* fragmentName = m_animDB->GetFragmentDefs().GetTagName(selectedFragmentId);
		message.Format("Delete the fragment '%s [%s]'?", fragmentName, GetSelectedNodeText().c_str());

		if (CQuestionDialog::SQuestion(QObject::tr("CryMannequin"), QString::fromUtf8(message.c_str())) == QDialogButtonBox::Yes)
		{
			STreeFragmentData* itemData = (STreeFragmentData*)m_treeCtrl.GetItemData(item);
			if (itemData && !itemData->tagSet)
			{
				m_fragEditor.FlushChanges();

				FragmentID fragID = itemData->fragID;
				IMannequin& mannequinSys = gEnv->pGameFramework->GetMannequinInterface();
				mannequinSys.GetMannequinEditorManager()->DeleteFragmentEntry(m_animDB, fragID, itemData->tagState, itemData->option);

				RebuildFragment(fragID);

				// Re-selects the current fragment with corrected tagState and option
				// If nothing was selected, select nothing
				if (m_fragmentID != -1)
				{
					SelectFragment(m_fragmentID, m_tagState, m_option);
					EditSelectedItem();
				}				
			}
		}
	}
}

void CFragmentBrowser::EditSelectedItem()
{
	std::vector<TFragmentTreeItem> boldItems;

	if (TFragmentTreeItem item = m_treeCtrl.GetFirstSelectedItem())
	{
		do
		{
			if (!m_treeCtrl.ItemHasChildren(item) && m_treeCtrl.GetParentItem(item))
				boldItems.push_back(item);
		}
		while (item = m_treeCtrl.GetNextSelectedItem(item));
	}

	std::vector<FragmentID> fragmentIDs;
	std::vector<SFragTagState> tagStates;
	std::vector<uint32> options;
	for (auto it = boldItems.begin(); it != boldItems.end(); ++it)
	{
		TFragmentTreeItem item = *it;
		STreeFragmentData* pFragData = (STreeFragmentData*)m_treeCtrl.GetItemData(item);
		if (pFragData)
		{
			fragmentIDs.push_back(pFragData->fragID);
			tagStates.push_back(pFragData->tagState);
			options.push_back(pFragData->option);
		}
	}

	SetEditItem(boldItems, fragmentIDs, tagStates, options);

	if (!boldItems.empty())
	{
		STreeFragmentData* pFragData = (STreeFragmentData*)m_treeCtrl.GetItemData(boldItems[0]);
		if (pFragData)
		{
			CMannequinDialog::GetCurrentInstance()->ShowFragmentEditor();
			m_fragEditor.SetFragment(pFragData->fragID, pFragData->tagState, pFragData->option);
			SelectFirstKey();
			m_fragEditor.update();
		}
	}
	CMannequinDialog::GetCurrentInstance()->UpdateForFragment();
}

string CFragmentBrowser::GetItemText(TFragmentTreeItem item) const
{
	if (m_showSubFolders)
	{
		// We don't want the "Option 1" bit...
		item = m_treeCtrl.GetParentItem(item);
	}

	// Get the tag name
	string tags = m_treeCtrl.GetItemText(item).GetString();
	item = m_treeCtrl.GetParentItem(item);

	// Build a string of "+" separated tag names (omitting the root parent)
	while (m_treeCtrl.GetParentItem(item) != NULL)
	{
		tags = string(m_treeCtrl.GetItemText(item).GetString()) + "+" + tags;
		item = m_treeCtrl.GetParentItem(item);
	}

	return tags;
}

void CFragmentBrowser::OnEditBtn()
{
	EditSelectedItem();
}

void CFragmentBrowser::CleanFragmentID(FragmentID fragID)
{
	// First remove the child fragment nodes
	CleanFragment(fragID);

	// Now the parent FragmentID
	TFragmentTreeItem fragmentDefItem = m_fragmentItems[fragID];
	m_treeCtrl.DeleteItem(fragmentDefItem);
	stl::find_and_erase(m_fragmentItems, fragmentDefItem);
	stl::find_and_erase(m_boldItems, fragmentDefItem);
	if (m_fragmentID == fragID)
		m_fragmentID = FRAGMENT_ID_INVALID;

	for (size_t i = 0; i < m_fragmentData.size(); i++)
	{
		STreeFragmentData* treeFragData = m_fragmentData[i];
		if (treeFragData->fragID > fragID)
			treeFragData->fragID--;
	}

	OnSelectionChanged(); // deleting the last item in the treeview doesn't call OnTVSelectChange
}

void CFragmentBrowser::CleanFragment(FragmentID fragID)
{
	//--- Remove old data
	const int numFragDatas = m_fragmentData.size();
	for (int i = numFragDatas - 1; i >= 0; i--)
	{
		STreeFragmentData* treeFragData = m_fragmentData[i];
		if (treeFragData->fragID == fragID)
		{
			m_treeCtrl.DeleteItem(treeFragData->item);
			stl::find_and_erase(m_boldItems, treeFragData->item);

			delete treeFragData;
			m_fragmentData.erase(m_fragmentData.begin() + i);
		}
	}
}

TFragmentTreeItem CFragmentBrowser::FindInChildren(const char* szTagStr, TFragmentTreeItem hCurrItem)
{
	if (m_treeCtrl.ItemHasChildren(hCurrItem))
	{
		TFragmentTreeItem hChildItem = m_treeCtrl.GetChildItem(hCurrItem);
		while (hChildItem != NULL)
		{

			const string name = m_treeCtrl.GetItemText(hChildItem).GetString();
			if (!strcmp(name.c_str(), szTagStr))
				return hChildItem;

			hChildItem = m_treeCtrl.GetNextItem(hChildItem, TVGN_NEXT);
		}
	}
	return NULL;
}

// helper function
struct sCompareTagPrio
{
	typedef std::pair<int, string> TTagPair;
	const bool operator()(const TTagPair& p1, const TTagPair& p2) const { return p1.first < p2.first; }
};

void CFragmentBrowser::BuildFragment(FragmentID fragID)
{
	TFragmentTreeItem fragItem = m_fragmentItems[fragID];

	const uint32 numFilters = m_filters.size();

	//--- Insert new data
	char szTagStateBuff[512];
	const uint32 numTagSets = m_animDB->GetTotalTagSets(fragID);
	for (uint32 t = 0; t < numTagSets; t++)
	{
		SFragTagState tagState;
		uint32 numOptions = m_animDB->GetTagSetInfo(fragID, t, tagState);

		MannUtils::FlagsToTagList(szTagStateBuff, 512, tagState, fragID, *m_context->m_controllerDef);
		string sTagState(szTagStateBuff);

		bool include = true;
		if (numFilters > 0)
		{
			string sTagStateLC = sTagState;
			sTagStateLC.MakeLower();

			for (uint32 f = 0; f < numFilters; f++)
			{
				if (sTagStateLC.Find(m_filters[f]) < 0)
				{
					include = false;
					break;
				}
			}
		}

		if (!m_filterAnimClipText.empty())
		{
			for (uint32 o = 0; o < numOptions; o++)
			{
				const CFragment* fragment = m_animDB->GetEntry(fragID, t, o);

				bool bMatch = false;
				uint32 numALayers = fragment->m_animLayers.size();
				for (uint32 ali = 0; ali < numALayers; ali++)
				{
					const TAnimClipSequence& animLayer = fragment->m_animLayers[ali];
					const uint32 numClips = animLayer.size();
					for (uint32 c = 0; c < numClips; c++)
					{
						const SAnimClip& animClip = animLayer[c];
						if (strstr(animClip.animation.animRef.c_str(), m_filterAnimClipText.c_str()))
						{
							bMatch = true;
							break;
						}
					}
				}
				if (!bMatch)
				{
					// Anim clip filter was specified, but didn't match anything in this fragment,
					// so don't add fragment to tree hierarchy.
					include = false;
				}
			}
		}

		if (!include)
			continue;

		TFragmentTreeItem parent = fragItem;

		typedef std::vector<sCompareTagPrio::TTagPair> TTags;
		TTags vTags;

		const bool noFolderForOptions = !m_showSubFolders && (numOptions < 2);

		if (m_showSubFolders)
		{
			bool bDone = sTagState.IsEmpty();
			while (!bDone)
			{
				// Separate the tag strings by '+'
				int nPlusIdx = sTagState.Find('+');

				string sSingleTagString;
				// None found - just copy the string into the buffer
				if (-1 == nPlusIdx)
				{
					sSingleTagString = sTagState;
					bDone = true;
				}
				// Found: split the string, copy the first name into the buffer
				else
				{
					sSingleTagString = sTagState.Left(nPlusIdx);
					sTagState = sTagState.Right(sTagState.GetLength() - nPlusIdx - 1);
				}

				const CTagDefinition& tagDefs = m_animDB->GetTagDefs();
				TagID id = tagDefs.Find(sSingleTagString);
				if (TAG_ID_INVALID == id)
				{
					const CTagDefinition* fragTagDefs = m_context->m_controllerDef->GetFragmentTagDef(fragID);
					if (fragTagDefs)
					{
						id = fragTagDefs->Find(sSingleTagString);
						if (id != TAG_ID_INVALID)
						{
							vTags.push_back(std::make_pair(fragTagDefs->GetPriority(id), sSingleTagString));
						}
					}
				}
				else
				{
					vTags.push_back(std::make_pair(tagDefs.GetPriority(id), sSingleTagString));
				}
			}
		}
		else if (!sTagState.IsEmpty() && !noFolderForOptions)
		{
			vTags.push_back(std::make_pair(0, string(sTagState)));
		}

		if (!vTags.empty())
		{
			std::sort(vTags.rbegin(), vTags.rend(), sCompareTagPrio());

			for (TTags::const_iterator it = vTags.begin(); it != vTags.end(); ++it)
			{
				// Search for the tag string under the current node.
				// If found, use that node as a parent. If not, create a new one for that tag
				TFragmentTreeItem newParent = FindInChildren(it->second.c_str(), parent);
				if (newParent)
				{
					parent = newParent;
				}
				else
				{
					const TFragmentTreeItem oldParent = parent;
					parent = m_treeCtrl.InsertItem(it->second.c_str(), IMAGE_FOLDER, IMAGE_FOLDER, parent);

					const STreeFragmentData* const pOldParentData = (STreeFragmentData*)m_treeCtrl.GetItemData(oldParent);
					SFragTagState itemTagState = pOldParentData ? pOldParentData->tagState : SFragTagState();

					const string& tagName = it->second;
					const CTagDefinition& globalTagDef = m_animDB->GetTagDefs();
					const CTagDefinition* pFragTagDef = m_animDB->GetFragmentDefs().GetSubTagDefinition(fragID);
					const TagID globalTagId = globalTagDef.Find(tagName.c_str());
					const TagID fragmentTagID = pFragTagDef ? pFragTagDef->Find(tagName.c_str()) : TAG_ID_INVALID;
					if (fragmentTagID != TAG_ID_INVALID)
					{
						pFragTagDef->Set(itemTagState.fragmentTags, fragmentTagID, true);
					}
					else
					{
						globalTagDef.Set(itemTagState.globalTags, globalTagId, true);
					}

					STreeFragmentData* fragmentData = new STreeFragmentData();
					fragmentData->fragID = fragID;
					fragmentData->tagState = itemTagState;
					fragmentData->item = parent;
					fragmentData->tagSet = true;
					m_fragmentData.push_back(fragmentData);
					m_treeCtrl.SetItemData(parent, (DWORD_PTR)fragmentData);
				}
			}
		}
		else if (!noFolderForOptions)
		{
			parent = m_treeCtrl.InsertItem(MannUtils::GetEmptyTagString(), IMAGE_FOLDER, IMAGE_FOLDER, parent);
			STreeFragmentData* fragmentData = new STreeFragmentData();
			fragmentData->fragID = fragID;
			fragmentData->tagState = tagState;
			fragmentData->item = parent;
			fragmentData->tagSet = true;
			m_fragmentData.push_back(fragmentData);
			m_treeCtrl.SetItemData(parent, (DWORD_PTR)fragmentData);
		}

		for (uint32 o = 0; o < numOptions; o++)
		{
			char subFragNameBuffer[128];
			const char* nodeName;

			if (noFolderForOptions)
			{
				nodeName = szTagStateBuff;
			}
			else
			{
				cry_sprintf(subFragNameBuffer, "Option %d", o + 1);
				nodeName = subFragNameBuffer;
			}

			TFragmentTreeItem entry = m_treeCtrl.InsertItem(nodeName, IMAGE_ANIM, IMAGE_ANIM, parent);

			STreeFragmentData* fragmentData = new STreeFragmentData();
			fragmentData->fragID = fragID;
			fragmentData->tagState = tagState;
			fragmentData->option = o;
			fragmentData->item = entry;
			fragmentData->tagSet = false;
			m_fragmentData.push_back(fragmentData);

			m_treeCtrl.SetItemData(entry, (DWORD_PTR)fragmentData);
		}
	}
}

void CFragmentBrowser::RebuildFragment(FragmentID fragID)
{
	// We collect the expanded sub tree items so we can expand them again at the end of the operation
	CTreeCtrlExpansionStateSaver expandedStateSaver(*this, m_fragmentItems[fragID]);
	expandedStateSaver.Save();
	CleanFragment(fragID);
	BuildFragment(fragID);
	expandedStateSaver.Restore();
}

uint32 CFragmentBrowser::AddNewFragment(FragmentID fragID, const SFragTagState& newTagState, const string& sAnimName)
{
	IMannequin& mannequinSys = gEnv->pGameFramework->GetMannequinInterface();

	ActionScopes scopeMask = m_context->m_controllerDef->GetScopeMask(fragID, newTagState);
	uint32 numScopes = m_context->m_controllerDef->m_scopeDef.size();
	uint32 newOption = OPTION_IDX_INVALID;

	// Add fragment on root scope (only)
	for (uint32 itScopes = 0; itScopes < numScopes; ++itScopes)
	{
		if (scopeMask & BIT64(itScopes))
		{
			const SScopeDef& scopeDef = m_context->m_controllerDef->m_scopeDef[itScopes];
			SFragTagState tagState = newTagState;
			tagState.globalTags = m_context->m_controllerDef->m_tags.GetUnion(tagState.globalTags, scopeDef.additionalTags);

			IAnimationDatabase* pDatabase = FindHostDatabase(scopeDef.context, tagState);
			if (!sAnimName.empty())
			{
				CFragment newFrag;
				newFrag.m_animLayers.push_back(TAnimClipSequence());
				TAnimClipSequence& animSeq = newFrag.m_animLayers.back();

				animSeq.push_back(SAnimClip());
				SAnimClip& animClp = animSeq.back();
				animClp.animation.animRef.SetByString(sAnimName);

				newOption = mannequinSys.GetMannequinEditorManager()->AddFragmentEntry(pDatabase, fragID, tagState, newFrag);
			}
			else
			{
				newOption = mannequinSys.GetMannequinEditorManager()->AddFragmentEntry(pDatabase, fragID, tagState, CFragment());
			}

			break;
		}
	}

	RebuildFragment(fragID);

	SelectFragment(fragID, newTagState, newOption);
	return newOption;
}

void CFragmentBrowser::OnNewBtn()
{
	if (TFragmentTreeItem item = m_treeCtrl.GetSelectedItem())
	{
		STreeFragmentData* pFragData = (STreeFragmentData*)m_treeCtrl.GetItemData(item);
		FragmentID fragID;
		SFragTagState newTagState;
		if (pFragData)
		{
			fragID = pFragData->fragID;
			newTagState = pFragData->tagState;
		}
		else
		{
			const string szFragID = m_treeCtrl.GetItemText(item).GetString();
			fragID = m_animDB->GetFragmentID(szFragID.c_str());

			if (fragID == FRAGMENT_ID_INVALID)
				return;
		}
		IMannequin& mannequinSys = gEnv->pGameFramework->GetMannequinInterface();
		uint32 newOption = mannequinSys.GetMannequinEditorManager()->AddFragmentEntry(m_animDB, fragID, newTagState, CFragment());

		RebuildFragment(fragID);

		SelectFragment(fragID, newTagState, newOption);
	}
}

void CFragmentBrowser::OnNewDefinitionBtn()
{
	AddNewDefinition();
}

bool CFragmentBrowser::AddNewDefinition(bool bPasteAction)
{
	if (!m_animDB)
		return false;

	IMannequin& mannequinSys = gEnv->pGameFramework->GetMannequinInterface();
	IMannequinEditorManager* pManEditMan = mannequinSys.GetMannequinEditorManager();
	assert(pManEditMan);

	string fragmentName;
	EModifyFragmentIdResult result = eMFIR_Success;

	// Keep retrying until we get a valid name or the user gives up
	do
	{
		QStringDialog fragmentNameDialog("New FragmentID Name");
		fragmentNameDialog.SetString(fragmentName.c_str());
		if (fragmentNameDialog.exec() != QDialog::Accepted)
			return false;

		fragmentName = fragmentNameDialog.GetString();

		result = pManEditMan->CreateFragmentID(m_animDB->GetFragmentDefs(), fragmentName.c_str());
		if (result != eMFIR_Success)
		{
			const string commonErrorMessage = "Failed to create FragmentID with name '" + fragmentName + "'.\n  Reason:\n\n  ";
			switch (result)
			{
			case eMFIR_DuplicateName:
				CQuestionDialog::SCritical(QObject::tr(""), QString::fromUtf8((commonErrorMessage + "There is already a FragmentID with this name.").c_str()));
				break;

			case eMFIR_InvalidNameIdentifier:
				CQuestionDialog::SCritical(QObject::tr(""), QString::fromUtf8((commonErrorMessage + "Invalid name identifier for a FragmentID.\n  A valid name can only use a-Z, A-Z, 0-9 and _ characters and cannot start with a digit.").c_str()));
				break;

			case eMFIR_UnknownInputTagDefinition:
				CQuestionDialog::SCritical(QObject::tr(""), QString::fromUtf8((commonErrorMessage + "Unknown input tag definition. Your changes cannot be saved.").c_str()));
				break;

			default:
				assert(false);
				return false;
			}
		}
	}
	while (result != eMFIR_Success);

	const FragmentID fragID = m_animDB->GetFragmentID(fragmentName.c_str());

	if (bPasteAction)
	{
		if (m_copiedFragmentIDData.fragmentID != FRAGMENT_ID_INVALID)
		{
			pManEditMan->SetFragmentDef(*m_context->m_controllerDef, fragID, m_copiedFragmentIDData.fragmentDef);

			const bool hasFilename = !m_copiedFragmentIDData.subTagDefinitionFilename.empty();
			const CTagDefinition* pTagDef = hasFilename ? mannequinSys.GetAnimationDatabaseManager().LoadTagDefs(m_copiedFragmentIDData.subTagDefinitionFilename.c_str(), true) : NULL;

			const bool success = pManEditMan->SetFragmentTagDef(m_context->m_controllerDef->m_fragmentIDs, fragID, pTagDef);
		}
	}
	else
	{
		CMannTagEditorDialog tagEditorDialog(m_animDB, fragID);

		if (tagEditorDialog.DoModal() != IDOK)
		{
			pManEditMan->DeleteFragmentID(m_animDB->GetFragmentDefs(), fragID);
			return false;
		}

		fragmentName = tagEditorDialog.FragmentName();
	}

	TFragmentTreeItem item = m_treeCtrl.InsertItem(fragmentName.c_str(), 1, 1, nullptr, FRAGMENT_TREE_SORT);
	m_fragmentItems.push_back(item);

	RebuildFragment(fragID);

	//--- Autoselect the new node
	m_treeCtrl.Expand(item, TVE_EXPAND);
	m_treeCtrl.SelectItem(item);

	return true;
}

static void CollectFilenamesOfSubADBsUsingFragmentIDInRule(const SMiniSubADB::TSubADBArray& subADBs, const FragmentID fragmentIDToFind, DynArray<string>& outDatabases)
{
	assert(fragmentIDToFind != FRAGMENT_ID_INVALID);

	for (const auto& subADB : subADBs)
	{
		for (const auto& fragID : subADB.vFragIDs)
		{
			if (fragID == fragmentIDToFind)
			{
				outDatabases.push_back(subADB.filename);
				break;
			}
		}

		CollectFilenamesOfSubADBsUsingFragmentIDInRule(subADB.vSubADBs, fragmentIDToFind, outDatabases);
	}
}

void CFragmentBrowser::OnDeleteDefinitionBtn()
{
	if (!m_animDB)
		return;

	const FragmentID selectedFragmentId = GetSelectedFragmentId();
	if (selectedFragmentId == FRAGMENT_ID_INVALID)
		return;

	IMannequin& mannequinSys = gEnv->pGameFramework->GetMannequinInterface();
	IMannequinEditorManager* pManEditMan = mannequinSys.GetMannequinEditorManager();
	assert(pManEditMan);

	// Warn and bail out if a sub ADB rule uses this fragmentID
	{
		DynArray<string> foundFragmentIDRules;
		DynArray<const IAnimationDatabase*> databases;
		pManEditMan->GetLoadedDatabases(databases);

		const char* fragmentDefFilename = m_animDB->GetFragmentDefs().GetFilename();
		const uint32 fragmentDefFilenameCrc = CCrc32::ComputeLowercase(fragmentDefFilename);

		for (const IAnimationDatabase* pDatabase : databases)
		{
			if (!pDatabase)
				continue;

			const char* databaseFragmentDefFilename = pDatabase->GetFragmentDefs().GetFilename();
			const uint32 databaseFragmentDefFilenameCrc = CCrc32::ComputeLowercase(databaseFragmentDefFilename);
			const bool usingSameFragmentDef = (databaseFragmentDefFilenameCrc == fragmentDefFilenameCrc);
			if (usingSameFragmentDef)
			{
				SMiniSubADB::TSubADBArray subADBs;
				pDatabase->GetSubADBFragmentFilters(subADBs);

				CollectFilenamesOfSubADBsUsingFragmentIDInRule(subADBs, selectedFragmentId, foundFragmentIDRules);
			}
		}

		if (!foundFragmentIDRules.empty())
		{
			string message;
			const string fragmentName = m_animDB->GetFragmentDefs().GetTagName(selectedFragmentId);
			message.Format("Unable to delete FragmentID '%s'.\n\nIt is still used in a sub ADB rule for\n", fragmentName.c_str());
			for (const string& s : foundFragmentIDRules)
			{
				message += s;
				message += "\n";
			}

			CQuestionDialog::SWarning(QObject::tr("CryMannequin"), QString::fromUtf8(message.c_str()));
			return;
		}
	}

	string message;
	const string fragmentName = m_animDB->GetFragmentDefs().GetTagName(selectedFragmentId);
	message.Format("Delete the FragmentID '%s'?", fragmentName.c_str());

	if (CQuestionDialog::SQuestion(QObject::tr("CryMannequin"), QString::fromUtf8(message.c_str())) == QDialogButtonBox::Yes)
	{
		m_fragEditor.FlushChanges();

		// Save the current previewer sequence to a temp file
		char szTempFileName[MAX_PATH] = "Mannequin_Temp.tmp";
		::GetTempFileName(".", "MNQ", 0, szTempFileName);
		CMannequinDialog::GetCurrentInstance()->Previewer()->SaveSequence(szTempFileName);

		// Delete the FragmentID
		EModifyFragmentIdResult result = pManEditMan->DeleteFragmentID(m_animDB->GetFragmentDefs(), selectedFragmentId);

		if (result != eMFIR_Success)
		{
			const string commonErrorMessage = "Failed to delete FragmentID with name '" + fragmentName + "'.\n  Reason:\n\n  ";
			switch (result)
			{
			case eMFIR_UnknownInputTagDefinition:
				CQuestionDialog::SCritical(QObject::tr(""), QString::fromUtf8((commonErrorMessage + "Unknown input tag definition. Your changes cannot be saved.").c_str()));
				break;

			case eMFIR_InvalidFragmentId:
				CQuestionDialog::SCritical(QObject::tr(""), QString::fromUtf8((commonErrorMessage + "Invalid FragmentID. Your changes cannot be saved.").c_str()));
				break;

			default:
				assert(false);
				break;
			}

			// Clean up the temp file
			::DeleteFile(szTempFileName);
			return;
		}

		CleanFragmentID(selectedFragmentId);

		// Reload the previewer sequence from the temp file and clean up
		CMannequinDialog::GetCurrentInstance()->Previewer()->LoadSequence(szTempFileName);
		::DeleteFile(szTempFileName);

		CMannequinDialog::GetCurrentInstance()->Previewer()->KeyProperties()->ForceUpdate();

		// Only force a selection change if we've deleted the FragmentID we were editing
		if (m_fragmentID == FRAGMENT_ID_INVALID)
			EditSelectedItem();
	}
}

void CFragmentBrowser::OnRenameDefinitionBtn()
{
	if (!m_animDB)
		return;

	const FragmentID selectedFragmentId = GetSelectedFragmentId();
	if (selectedFragmentId == FRAGMENT_ID_INVALID)
		return;

	CMannTagEditorDialog tagEditorDialog(m_animDB, selectedFragmentId);
	if (tagEditorDialog.DoModal() != IDOK)
		return;

	const string& fragmentName = tagEditorDialog.FragmentName();

	const TFragmentTreeItem item = m_treeCtrl.GetSelectedItem();
	m_treeCtrl.SetItemText(item, fragmentName.c_str());

	RebuildFragment(selectedFragmentId);

	OnSelectionChanged();
}

void CFragmentBrowser::SetOnScopeContextChangedCallback(OnScopeContextChangedCallback onScopeContextChangedCallback)
{
	m_onScopeContextChangedCallback = onScopeContextChangedCallback;
}

void CFragmentBrowser::SelectFirstKey()
{
	if (!m_fragEditor.SelectFirstKey(SEQUENCER_PARAM_ANIMLAYER))
	{
		if (!m_fragEditor.SelectFirstKey(SEQUENCER_PARAM_PROCLAYER))
		{
			m_fragEditor.SelectFirstKey();
		}
	}
}

QMimeData* CFragmentBrowser::CreateFragmentDescriptionMimeData(TFragmentTreeItem item) const
{
	const auto* pFragmentData = reinterpret_cast<const STreeFragmentData*>(m_treeCtrl.GetItemData(item));
	if (!pFragmentData || pFragmentData->tagSet)
		return nullptr;

	const MannequinDragDropHelpers::SFragmentData fragmentData =
	{
		pFragmentData->fragID,
		pFragmentData->tagState,
		pFragmentData->option
	};
	auto* pMimeData = new QMimeData();
	pMimeData->setData(MannequinDragDropHelpers::FragmentMimeType,
		QByteArray(reinterpret_cast<const char*>(&fragmentData), sizeof(fragmentData)));
	return pMimeData;
}

FragmentID CFragmentBrowser::GetValidFragmentForAnimation(TFragmentTreeItem item, const QMimeData* pData, string* pAnimationName) const
{
	if (!item || !m_context || !m_animDB)
		return FRAGMENT_ID_INVALID;

	const QByteArray payload = MannequinDragDropHelpers::GetAnimationPayload(pData);
	if (payload.isEmpty())
		return FRAGMENT_ID_INVALID;
	const string animationName(payload.constData());
	if (animationName.empty())
		return FRAGMENT_ID_INVALID;

	bool animationExists = false;
	for (const SScopeContextData& contextData : m_context->m_contextData)
	{
		if (contextData.animSet && contextData.animSet->GetAnimIDByName(animationName) >= 0)
		{
			animationExists = true;
			break;
		}
	}
	if (!animationExists)
		return FRAGMENT_ID_INVALID;

	TFragmentTreeItem rootItem = item;
	while (m_treeCtrl.GetParentItem(rootItem))
		rootItem = m_treeCtrl.GetParentItem(rootItem);
	const FragmentID fragmentId = m_animDB->GetFragmentID(m_treeCtrl.GetItemText(rootItem).c_str());
	if (fragmentId != FRAGMENT_ID_INVALID && pAnimationName)
		*pAnimationName = animationName;
	return fragmentId;
}

bool CFragmentBrowser::AddAnimationToFragment(FragmentID fragmentId, const string& animationName)
{
	if (fragmentId == FRAGMENT_ID_INVALID || animationName.empty())
		return false;
	SFragTagState tagState;
	MannUtils::AppendTagsFromAnimName(animationName, tagState);
	AddNewFragment(fragmentId, tagState, animationName);
	return true;
}

void CFragmentBrowser::KeepCorrectData()
{
	if (m_fragmentIDs.empty())
		m_fragmentIDs.push_back(FRAGMENT_ID_INVALID);
	if (m_tagStates.empty())
		m_tagStates.push_back(SFragTagState());
	if (m_options.empty())
		m_options.push_back(0);
}

void CFragmentBrowser::ClearSelectedItemData()
{
	m_boldItems.resize(0);
	m_fragmentID = FRAGMENT_ID_INVALID;
	m_tagState = SFragTagState();
	m_option = 0;
	m_fragmentIDs.resize(0);
	m_tagStates.resize(0);
	m_options.resize(0);
	KeepCorrectData();
}

CFragmentBrowser::CTreeCtrlExpansionStateSaver::CTreeCtrlExpansionStateSaver(CFragmentBrowser& fragmentBrowser, TFragmentTreeItem parent)
	: m_fragmentBrowser(fragmentBrowser), m_parent(parent)
{

}

CFragmentBrowser::CTreeCtrlExpansionStateSaver::CTreeCtrlExpansionStateSaver(CFragmentBrowser& fragmentBrowser)
	: m_fragmentBrowser(fragmentBrowser), m_parent(fragmentBrowser.m_treeCtrl.GetRootItem())
{

}

void CFragmentBrowser::CTreeCtrlExpansionStateSaver::Save()
{
	m_savedExpandedNodesPaths.clear();
	TraverseHierarchy([this](TFragmentTreeItem hCurrentChild)
	{
		if (m_fragmentBrowser.m_treeCtrl.GetItemState(hCurrentChild, TVIS_EXPANDED))
		{
			m_savedExpandedNodesPaths.push_back(m_fragmentBrowser.GetNodePathName(hCurrentChild));
		}
	});
}

void CFragmentBrowser::CTreeCtrlExpansionStateSaver::Restore()
{
	TraverseHierarchy([this](TFragmentTreeItem hCurrentChild)
	{
		const string currentNodeName = m_fragmentBrowser.GetNodePathName(hCurrentChild);
		if (stl::find(m_savedExpandedNodesPaths, currentNodeName))
		{
			m_fragmentBrowser.m_treeCtrl.Expand(hCurrentChild, TVE_EXPAND);
		}
	});
}
