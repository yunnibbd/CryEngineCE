// Copyright 2012-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "MannTagDefEditorDialog.h"

#include "Helper/MannequinFileChangeWriter.h"
#include "MannequinDialog.h"

#include <Dialogs/QStringDialog.h>
#include <QtUtil.h>

#include <CryGame/IGameFramework.h>
#include <ICryMannequin.h>

#include <QAbstractSpinBox>
#include <QDialogButtonBox>
#include <QDropEvent>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QImage>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPixmap>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QToolButton>
#include <QTreeWidget>
#include <QVBoxLayout>

namespace
{
enum ETreeItemRole
{
	eItemTypeRole = Qt::UserRole,
	eItemIdRole,
	ePreviousNameRole,
	eOriginalCrcRole
};

enum ETreeItemType
{
	eGroupItem,
	eTagItem
};

qulonglong PointerToItemData(const void* pPointer)
{
	return static_cast<qulonglong>(reinterpret_cast<quintptr>(pPointer));
}

CTagDefinition* ItemDataToTagDefinition(const QListWidgetItem* pItem)
{
	return pItem ? reinterpret_cast<CTagDefinition*>(static_cast<quintptr>(pItem->data(Qt::UserRole).toULongLong())) : nullptr;
}

QPixmap LoadColorKeyedPixmap(const QString& resourcePath)
{
	QImage image(resourcePath);
	if (image.isNull())
		return QPixmap();

	image = image.convertToFormat(QImage::Format_ARGB32);
	for (int y = 0; y < image.height(); ++y)
	{
		QRgb* pPixel = reinterpret_cast<QRgb*>(image.scanLine(y));
		for (int x = 0; x < image.width(); ++x, ++pPixel)
		{
			const QRgb color = *pPixel;
			*pPixel = qRgba(qRed(color), qGreen(color), qBlue(color),
				(qRed(color) == 255 && qGreen(color) == 0 && qBlue(color) == 255) ? 0 : 255);
		}
	}

	return QPixmap::fromImage(image);
}

QIcon TagDefinitionToolbarIcon(int index)
{
	static const QPixmap toolbarStrip = LoadColorKeyedPixmap(QStringLiteral(":/icons/mann_tagdef_toolbar.bmp"));
	return toolbarStrip.isNull() ? QIcon() : QIcon(toolbarStrip.copy(index * 16, 0, 16, 16));
}

QIcon TagDefinitionTreeIcon(int index)
{
	static const QPixmap treeStrip = LoadColorKeyedPixmap(QStringLiteral(":/icons/mann_tagdef_tree.bmp"));
	return treeStrip.isNull() ? QIcon() : QIcon(treeStrip.copy(index * 16, 0, 16, 16));
}
}

class CTagDefTreeCtrl final : public QTreeWidget
{
public:
	explicit CTagDefTreeCtrl(CMannTagDefEditorDialog* pEditorDialog, QWidget* pParent)
		: QTreeWidget(pParent)
		, m_pEditorDialog(pEditorDialog)
	{
		setHeaderHidden(true);
		setSelectionMode(QAbstractItemView::SingleSelection);
		setEditTriggers(QAbstractItemView::EditKeyPressed | QAbstractItemView::SelectedClicked);
		setDragDropMode(QAbstractItemView::InternalMove);
		setDefaultDropAction(Qt::MoveAction);
		setDropIndicatorShown(true);
		setSortingEnabled(true);
	}

protected:
	void dropEvent(QDropEvent* pEvent) override
	{
		QTreeWidgetItem* pMovedItem = currentItem();
		TagID tagId;
		if (!pMovedItem || !m_pEditorDialog->IsTagTreeItem(pMovedItem, tagId))
		{
			pEvent->ignore();
			return;
		}

		QTreeWidgetItem* pTargetItem = itemAt(pEvent->pos());
		if (pTargetItem)
		{
			TagID targetId;
			if (pTargetItem == pMovedItem || m_pEditorDialog->IsTagTreeItem(pTargetItem, targetId))
			{
				pEvent->ignore();
				return;
			}
		}

		if (QTreeWidgetItem* pOldParent = pMovedItem->parent())
			pOldParent->takeChild(pOldParent->indexOfChild(pMovedItem));
		else
			takeTopLevelItem(indexOfTopLevelItem(pMovedItem));

		if (pTargetItem)
		{
			pTargetItem->addChild(pMovedItem);
			pTargetItem->setExpanded(true);
		}
		else
		{
			addTopLevelItem(pMovedItem);
		}

		setCurrentItem(pMovedItem);
		sortItems(0, Qt::AscendingOrder);
		m_pEditorDialog->MoveTagInTree(pMovedItem);
		pEvent->acceptProposedAction();
	}

private:
	CMannTagDefEditorDialog* m_pEditorDialog;
};

CMannTagDefEditorDialog::CMannTagDefEditorDialog(const QString& tagFilename, QWidget* pParent)
	: CEditorDialog(QStringLiteral("MannequinTagDefEditor"), pParent)
	, m_pTagsTree(nullptr)
	, m_pTagDefList(nullptr)
	, m_pCurrentTagFile(nullptr)
	, m_pPrioritySpin(nullptr)
	, m_pNewDefButton(nullptr)
	, m_pFilterTagsButton(nullptr)
	, m_pNewGroupButton(nullptr)
	, m_pEditGroupButton(nullptr)
	, m_pDeleteGroupButton(nullptr)
	, m_pNewTagButton(nullptr)
	, m_pEditTagButton(nullptr)
	, m_pDeleteTagButton(nullptr)
	, m_pOkButton(nullptr)
	, m_pSelectedTagDef(nullptr)
	, m_initialTagFilename(tagFilename)
	, m_updatingTree(false)
{
	CMannequinDialog::GetCurrentInstance()->FragmentEditor()->TrackPanel()->FlushChanges();
	SetupUi();
	PopulateTagDefList();

	if (!m_initialTagFilename.isEmpty())
	{
		for (int row = 0; row < m_pTagDefList->count(); ++row)
		{
			QListWidgetItem* pItem = m_pTagDefList->item(row);
			if (pItem->text().contains(m_initialTagFilename, Qt::CaseInsensitive))
			{
				m_pTagDefList->setCurrentItem(pItem);
				break;
			}
		}
	}

	EnableControls();
}

CMannTagDefEditorDialog::~CMannTagDefEditorDialog()
{
	while (!m_tagDefLocalCopy.empty())
	{
		delete m_tagDefLocalCopy.back().m_pCopy;
		m_tagDefLocalCopy.pop_back();
	}
}

int CMannTagDefEditorDialog::DoModal()
{
	return exec();
}

void CMannTagDefEditorDialog::SetupUi()
{
	setWindowTitle(tr("Mannequin Tag Definitions Editor"));

	auto createToolButton = [this](int iconIndex, const QString& toolTip)
	{
		auto* pButton = new QToolButton(this);
		pButton->setIcon(TagDefinitionToolbarIcon(iconIndex));
		pButton->setIconSize(QSize(16, 16));
		pButton->setFixedSize(20, 20);
		pButton->setToolTip(toolTip);
		pButton->setToolButtonStyle(Qt::ToolButtonIconOnly);
		pButton->setAutoRaise(true);
		pButton->setStyleSheet(QStringLiteral(
			"QToolButton { border: 0; padding: 2px; background: transparent; }"
			"QToolButton:hover { background: #555555; }"
			"QToolButton:pressed, QToolButton:checked { background: #2b9ed1; }"));
		return pButton;
	};

	auto* pTagDefsGroup = new QGroupBox(tr("Tag Definitions"), this);
	auto* pTagDefsLayout = new QVBoxLayout(pTagDefsGroup);
	pTagDefsLayout->setContentsMargins(8, 20, 8, 8);
	pTagDefsLayout->setSpacing(4);
	auto* pTagDefsToolbar = new QHBoxLayout();
	pTagDefsToolbar->setContentsMargins(0, 0, 0, 0);
	pTagDefsToolbar->setSpacing(0);
	m_pNewDefButton = createToolButton(0, tr("New Tag Definition"));
	m_pFilterTagsButton = createToolButton(6, tr("Show only tag definition files ending in tags.xml"));
	m_pFilterTagsButton->setCheckable(true);
	m_pFilterTagsButton->setChecked(true);
	pTagDefsToolbar->addWidget(m_pNewDefButton);
	pTagDefsToolbar->addWidget(m_pFilterTagsButton);
	pTagDefsToolbar->addStretch();
	m_pTagDefList = new QListWidget(pTagDefsGroup);
	m_pTagDefList->setStyleSheet(QStringLiteral(
		"QListWidget { border: 1px solid #777777; background: #333333; }"
		"QListWidget:disabled { background: #333333; }"));
	m_pTagDefList->setSelectionMode(QAbstractItemView::SingleSelection);
	m_pTagDefList->setSortingEnabled(true);
	m_pCurrentTagFile = new QLineEdit(pTagDefsGroup);
	m_pCurrentTagFile->setReadOnly(true);
	m_pCurrentTagFile->setFixedHeight(23);
	m_pCurrentTagFile->setStyleSheet(QStringLiteral(
		"QLineEdit { border: 2px solid #e0e0e0; background: #505050; padding: 0 3px; }"));
	auto* pCurrentLayout = new QHBoxLayout();
	pCurrentLayout->setContentsMargins(0, 0, 0, 0);
	pCurrentLayout->setSpacing(5);
	pCurrentLayout->addWidget(new QLabel(tr("Current:"), pTagDefsGroup));
	pCurrentLayout->addWidget(m_pCurrentTagFile, 1);
	pTagDefsLayout->addLayout(pTagDefsToolbar);
	pTagDefsLayout->addWidget(m_pTagDefList, 1);
	pTagDefsLayout->addLayout(pCurrentLayout);

	auto* pTagsGroup = new QGroupBox(tr("Tags"), this);
	auto* pTagsLayout = new QVBoxLayout(pTagsGroup);
	pTagsLayout->setContentsMargins(8, 20, 8, 8);
	pTagsLayout->setSpacing(4);
	auto* pTagsToolbar = new QHBoxLayout();
	pTagsToolbar->setContentsMargins(0, 0, 0, 0);
	pTagsToolbar->setSpacing(0);
	m_pNewGroupButton = createToolButton(2, tr("New Group"));
	m_pEditGroupButton = createToolButton(3, tr("Rename Group"));
	m_pDeleteGroupButton = createToolButton(4, tr("Delete Group"));
	m_pNewTagButton = createToolButton(5, tr("New Tag"));
	m_pEditTagButton = createToolButton(6, tr("Rename Tag"));
	m_pDeleteTagButton = createToolButton(7, tr("Delete Tag"));
	pTagsToolbar->addWidget(m_pNewGroupButton);
	pTagsToolbar->addWidget(m_pEditGroupButton);
	pTagsToolbar->addWidget(m_pDeleteGroupButton);
	pTagsToolbar->addSpacing(12);
	pTagsToolbar->addWidget(m_pNewTagButton);
	pTagsToolbar->addWidget(m_pEditTagButton);
	pTagsToolbar->addWidget(m_pDeleteTagButton);
	pTagsToolbar->addStretch();
	m_pTagsTree = new CTagDefTreeCtrl(this, pTagsGroup);
	m_pTagsTree->setStyleSheet(QStringLiteral(
		"QTreeWidget { border: 1px solid #777777; background: #333333; }"
		"QTreeWidget:disabled { background: #333333; }"));
	m_pPrioritySpin = new QSpinBox(pTagsGroup);
	m_pPrioritySpin->setRange(0, 10);
	m_pPrioritySpin->setButtonSymbols(QAbstractSpinBox::NoButtons);
	m_pPrioritySpin->setFixedSize(60, 23);
	m_pPrioritySpin->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
	m_pPrioritySpin->setStyleSheet(QStringLiteral(
		"QSpinBox { border: 2px solid #e0e0e0; background: #505050; padding: 0 3px; }"
		"QSpinBox:disabled { border-color: #888888; color: #999999; }"));
	auto* pPriorityLayout = new QHBoxLayout();
	pPriorityLayout->setContentsMargins(0, 0, 0, 0);
	pPriorityLayout->setSpacing(5);
	pPriorityLayout->addWidget(new QLabel(tr("Priority:"), pTagsGroup));
	pPriorityLayout->addWidget(m_pPrioritySpin);
	pPriorityLayout->addStretch();
	pTagsLayout->addLayout(pTagsToolbar);
	pTagsLayout->addWidget(m_pTagsTree, 1);
	pTagsLayout->addLayout(pPriorityLayout);

	auto* pEditorLayout = new QHBoxLayout();
	pEditorLayout->setContentsMargins(0, 0, 0, 0);
	pEditorLayout->setSpacing(7);
	pEditorLayout->addWidget(pTagDefsGroup, 1);
	pEditorLayout->addWidget(pTagsGroup, 1);
	auto* pButtons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
	m_pOkButton = pButtons->button(QDialogButtonBox::Ok);
	m_pOkButton->setFixedSize(72, 23);
	pButtons->button(QDialogButtonBox::Cancel)->setFixedSize(72, 23);
	auto* pMainLayout = new QVBoxLayout(this);
	pMainLayout->setContentsMargins(7, 8, 7, 7);
	pMainLayout->setSpacing(6);
	pMainLayout->addLayout(pEditorLayout, 1);
	pMainLayout->addWidget(pButtons);

	connect(m_pNewDefButton, &QToolButton::clicked, this, [this]() { OnNewDefButton(); });
	connect(m_pFilterTagsButton, &QToolButton::clicked, this, [this]() { OnFilterTagsButton(); });
	connect(m_pNewGroupButton, &QToolButton::clicked, this, [this]() { OnNewGroupButton(); });
	connect(m_pEditGroupButton, &QToolButton::clicked, this, [this]() { OnEditGroupButton(); });
	connect(m_pDeleteGroupButton, &QToolButton::clicked, this, [this]() { OnDeleteGroupButton(); });
	connect(m_pNewTagButton, &QToolButton::clicked, this, [this]() { OnNewTagButton(); });
	connect(m_pEditTagButton, &QToolButton::clicked, this, [this]() { OnEditTagButton(); });
	connect(m_pDeleteTagButton, &QToolButton::clicked, this, [this]() { OnDeleteTagButton(); });
	connect(m_pTagDefList, &QListWidget::currentItemChanged, this,
		[this](QListWidgetItem* pCurrent, QListWidgetItem*) { OnTagDefListItemChanged(pCurrent); });
	connect(m_pTagsTree, &QTreeWidget::currentItemChanged, this,
		[this](QTreeWidgetItem*, QTreeWidgetItem*) { OnTagTreeSelChanged(); });
	connect(m_pTagsTree, &QTreeWidget::itemChanged, this, &CMannTagDefEditorDialog::OnTagTreeItemChanged);
	connect(m_pPrioritySpin, &QSpinBox::editingFinished, this, &CMannTagDefEditorDialog::OnPriorityEditChanged);
	connect(pButtons, &QDialogButtonBox::accepted, this, &CMannTagDefEditorDialog::OnOKButton);
	connect(pButtons, &QDialogButtonBox::rejected, this, &QDialog::reject);

	setFixedSize(529, 394);
}

void CMannTagDefEditorDialog::OnOKButton()
{
	IMannequinEditorManager* pManager = gEnv->pGameFramework->GetMannequinInterface().GetMannequinEditorManager();
	for (STagDefPair& pair : m_tagDefLocalCopy)
	{
		for (STagDefPair::SRenameInfo& renameInfo : pair.m_renameInfo)
		{
			if (renameInfo.m_isGroup)
			{
				if (pair.m_pOriginal->FindGroup(renameInfo.m_originalCRC) != GROUP_ID_NONE)
					pManager->RenameTagGroup(pair.m_pOriginal, renameInfo.m_originalCRC, renameInfo.m_newName.c_str());
			}
			else if (pair.m_pOriginal->Find(renameInfo.m_originalCRC) != TAG_ID_INVALID)
			{
				pManager->RenameTag(pair.m_pOriginal, renameInfo.m_originalCRC, renameInfo.m_newName.c_str());
			}
		}
	}

	pManager->SaveDatabasesSnapshot(m_snapshotCollection);
	for (STagDefPair& pair : m_tagDefLocalCopy)
	{
		if (pair.m_modified)
			pManager->ApplyTagDefChanges(pair.m_pOriginal, pair.m_pCopy);
	}

	IAnimationDatabaseManager& databaseManager = gEnv->pGameFramework->GetMannequinInterface().GetAnimationDatabaseManager();
	CMannequinFileChangeWriter writer;
	databaseManager.SaveAll(&writer);
	pManager->LoadDatabasesSnapshot(m_snapshotCollection);

	CMannequinDialog::GetCurrentInstance()->LoadNewPreviewFile(nullptr);
	CMannequinDialog::GetCurrentInstance()->StopEditingFragment();
	accept();
}

void CMannTagDefEditorDialog::OnNewDefButton()
{
	QStringDialog dialog(tr("New Tag Definition Filename (*tags.xml)"), this);
	if (dialog.exec() != QDialog::Accepted)
		return;

	string text = dialog.GetString();
	text.Trim();
	if (!ValidateTagDefName(text))
		return;

	IAnimationDatabaseManager& databaseManager = gEnv->pGameFramework->GetMannequinInterface().GetAnimationDatabaseManager();
	const string filename = string(MANNEQUIN_FOLDER.GetString()) + text;
	CTagDefinition* pTagDef = databaseManager.CreateTagDefinition(filename.c_str());
	if (!pTagDef)
		return;

	CTagDefinition* pTagDefCopy = new CTagDefinition(*pTagDef);
	m_tagDefLocalCopy.emplace_back(pTagDef, pTagDefCopy);
	AddTagDefToList(pTagDefCopy, true);
	m_pTagDefList->setFocus();
}

void CMannTagDefEditorDialog::OnNewGroupButton()
{
	QStringDialog dialog(tr("New Group Name"), this);
	if (dialog.exec() != QDialog::Accepted)
		return;

	string text = dialog.GetString();
	text.Trim();
	if (!ValidateGroupName(text))
		return;

	const TagGroupID groupId = m_pSelectedTagDef->AddGroup(text.c_str());
	m_pSelectedTagDef->AssignBits();
	AddGroupToTree(text.c_str(), groupId, true);
	m_pTagsTree->setFocus();
	MarkSelectedTagDefModified();
}

void CMannTagDefEditorDialog::OnEditGroupButton()
{
	if (QTreeWidgetItem* pItem = m_pTagsTree->currentItem())
		m_pTagsTree->editItem(pItem);
}

void CMannTagDefEditorDialog::OnDeleteGroupButton()
{
	QTreeWidgetItem* pItem = m_pTagsTree->currentItem();
	if (!pItem || !ConfirmDelete(tr("Delete the group '%1' and all contained tags?").arg(pItem->text(0))))
		return;

	while (pItem->childCount() > 0)
	{
		QTreeWidgetItem* pChild = pItem->child(0);
		const TagID tagId = static_cast<TagID>(pChild->data(0, eItemIdRole).toULongLong());
		m_pSelectedTagDef->RemoveTag(tagId);
		delete pItem->takeChild(0);
		AdjustTagsForDelete(tagId);
	}

	const TagGroupID groupId = static_cast<TagGroupID>(pItem->data(0, eItemIdRole).toULongLong());
	m_pSelectedTagDef->RemoveGroup(groupId);
	m_pSelectedTagDef->AssignBits();
	delete m_pTagsTree->takeTopLevelItem(m_pTagsTree->indexOfTopLevelItem(pItem));
	AdjustGroupsForDelete(groupId);
	MarkSelectedTagDefModified();
	EnableControls();
}

void CMannTagDefEditorDialog::OnNewTagButton()
{
	QStringDialog dialog(tr("New Tag Name"), this);
	if (dialog.exec() != QDialog::Accepted)
		return;

	string text = dialog.GetString();
	text.Trim();
	if (!ValidateTagName(text))
		return;

	const TagGroupID groupId = GetSelectedTagGroupID();
	const char* const pGroupName = groupId != GROUP_ID_NONE ? m_pSelectedTagDef->GetGroupName(groupId) : nullptr;
	CTagDefinition temporaryDefinition = *m_pSelectedTagDef;
	const TagID tagId = temporaryDefinition.AddTag(text.c_str(), pGroupName);
	if (!temporaryDefinition.AssignBits())
	{
		QMessageBox::critical(this, tr("CryMannequin"),
			tr("Cannot add the tag because the tag definition has no remaining bit capacity."));
		return;
	}

	QTreeWidgetItem* pParent = nullptr;
	if (groupId != GROUP_ID_NONE)
	{
		pParent = m_pTagsTree->currentItem();
		pParent->setExpanded(true);
	}

	*m_pSelectedTagDef = temporaryDefinition;
	AddTagToTree(text.c_str(), tagId, pParent, true);
	m_pTagsTree->setFocus();
	MarkSelectedTagDefModified();
}

void CMannTagDefEditorDialog::OnEditTagButton()
{
	if (QTreeWidgetItem* pItem = m_pTagsTree->currentItem())
		m_pTagsTree->editItem(pItem);
}

void CMannTagDefEditorDialog::OnDeleteTagButton()
{
	QTreeWidgetItem* pItem = m_pTagsTree->currentItem();
	const TagID tagId = GetSelectedTagID();
	if (!pItem || tagId == TAG_ID_INVALID)
		return;

	STagDefPair* pPair = nullptr;
	for (STagDefPair& pair : m_tagDefLocalCopy)
	{
		if (pair.m_pCopy == m_pSelectedTagDef)
		{
			pPair = &pair;
			break;
		}
	}
	if (!pPair)
		return;

	char affectedFragments[4096] = {};
	IMannequinEditorManager* pManager = gEnv->pGameFramework->GetMannequinInterface().GetMannequinEditorManager();
	pManager->GetAffectedFragmentsString(pPair->m_pOriginal, tagId, affectedFragments, sizeof(affectedFragments));
	const QString message = tr("Deleting tag '%1' will affect:%2\nAre you sure?")
		.arg(pItem->text(0), QtUtil::ToQStringSafe(affectedFragments));
	if (!ConfirmDelete(message))
		return;

	m_pSelectedTagDef->RemoveTag(tagId);
	m_pSelectedTagDef->AssignBits();
	if (QTreeWidgetItem* pParent = pItem->parent())
		delete pParent->takeChild(pParent->indexOfChild(pItem));
	else
		delete m_pTagsTree->takeTopLevelItem(m_pTagsTree->indexOfTopLevelItem(pItem));
	AdjustTagsForDelete(tagId);
	pPair->m_modified = true;
	RemoveUnmodifiedTagDefs();
	EnableControls();
}

bool CMannTagDefEditorDialog::ConfirmDelete(const QString& text) const
{
	return QMessageBox::question(const_cast<CMannTagDefEditorDialog*>(this), tr("CryMannequin"), text,
		QMessageBox::Yes | QMessageBox::No, QMessageBox::No) == QMessageBox::Yes;
}

void CMannTagDefEditorDialog::PopulateTagDefListRec(const string& baseDir)
{
	ICryPak* pCryPak = gEnv->pCryPak;
	_finddata_t findData;
	const string wildcard = baseDir + "*";
	const intptr_t handle = pCryPak->FindFirst(wildcard.c_str(), &findData);
	if (handle == -1)
		return;

	do
	{
		if (findData.name[0] == '.')
			continue;

		const string filename = baseDir + findData.name;
		if (findData.attrib & _A_SUBDIR)
		{
			PopulateTagDefListRec(filename + "/");
			continue;
		}

		if (!QtUtil::ToQStringSafe(filename).endsWith(QStringLiteral(".xml"), Qt::CaseInsensitive))
			continue;

		XmlNodeRef root = GetISystem()->LoadXmlFromFile(filename.c_str());
		if (!root || strcmp(root->getTag(), "TagDefinition") != 0)
			continue;

		IAnimationDatabaseManager& databaseManager = gEnv->pGameFramework->GetMannequinInterface().GetAnimationDatabaseManager();
		const CTagDefinition* pTagDef = databaseManager.LoadTagDefs(filename.c_str(), true);
		if (pTagDef)
		{
			CTagDefinition* pTagDefCopy = new CTagDefinition(*pTagDef);
			m_tagDefLocalCopy.emplace_back(pTagDef, pTagDefCopy);
			AddTagDefToList(pTagDefCopy);
		}
		else
		{
			CryWarning(VALIDATOR_MODULE_EDITOR, VALIDATOR_ERROR,
				"CMannTagDefEditorDialog: Failed to load existing tag definition file '%s'", filename.c_str());
		}
	}
	while (pCryPak->FindNext(handle, &findData) >= 0);

	pCryPak->FindClose(handle);
}

void CMannTagDefEditorDialog::RemoveUnmodifiedTagDefs()
{
	for (int row = m_pTagDefList->count() - 1; row >= 0; --row)
	{
		if (ItemDataToTagDefinition(m_pTagDefList->item(row)) != m_pSelectedTagDef)
			delete m_pTagDefList->takeItem(row);
	}
}

void CMannTagDefEditorDialog::PopulateTagDefList()
{
	CTagDefinition* pPreviousSelection = m_pSelectedTagDef;
	{
		const QSignalBlocker blocker(m_pTagDefList);
		m_pTagDefList->clear();
		if (m_tagDefLocalCopy.empty())
		{
			PopulateTagDefListRec(MANNEQUIN_FOLDER.GetString());
		}
		else
		{
			for (STagDefPair& pair : m_tagDefLocalCopy)
				AddTagDefToList(pair.m_pCopy, pair.m_pCopy == pPreviousSelection);
		}
	}
	OnTagDefListItemChanged(m_pTagDefList->currentItem());
}

void CMannTagDefEditorDialog::AddTagDefToList(CTagDefinition* pTagDef, bool select)
{
	QString filename = QtUtil::ToQStringSafe(pTagDef->GetFilename());
	const QString mannequinFolder = QtUtil::ToQStringSafe(MANNEQUIN_FOLDER.GetString());
	if (filename.startsWith(mannequinFolder, Qt::CaseInsensitive))
		filename.remove(0, mannequinFolder.length());
	if (m_pFilterTagsButton->isChecked() && !filename.endsWith(QStringLiteral("tags.xml"), Qt::CaseInsensitive))
		return;

	auto* pItem = new QListWidgetItem(filename, m_pTagDefList);
	pItem->setData(Qt::UserRole, PointerToItemData(pTagDef));
	if (select)
		m_pTagDefList->setCurrentItem(pItem);
}

void CMannTagDefEditorDialog::EnableControls()
{
	const bool tagDefSelected = m_pSelectedTagDef != nullptr;
	m_pTagsTree->setEnabled(tagDefSelected);

	TagID selectedId;
	QTreeWidgetItem* pSelectedItem = m_pTagsTree->currentItem();
	const bool tagSelected = pSelectedItem && IsTagTreeItem(pSelectedItem, selectedId);
	const bool groupSelected = pSelectedItem && !tagSelected;
	m_pPrioritySpin->setEnabled(tagSelected);
	m_pNewGroupButton->setEnabled(tagDefSelected);
	m_pEditGroupButton->setEnabled(groupSelected);
	m_pDeleteGroupButton->setEnabled(groupSelected);
	m_pNewTagButton->setEnabled(tagDefSelected);
	m_pEditTagButton->setEnabled(tagSelected);
	m_pDeleteTagButton->setEnabled(tagSelected);
	m_pOkButton->setEnabled(true);
}

void CMannTagDefEditorDialog::OnTagDefListItemChanged(QListWidgetItem* pCurrent)
{
	m_pSelectedTagDef = ItemDataToTagDefinition(pCurrent);
	if (m_pSelectedTagDef)
	{
		QString filename = QtUtil::ToQStringSafe(m_pSelectedTagDef->GetFilename());
		const QString mannequinFolder = QtUtil::ToQStringSafe(MANNEQUIN_FOLDER.GetString());
		if (filename.startsWith(mannequinFolder, Qt::CaseInsensitive))
			filename.remove(0, mannequinFolder.length());
		m_pCurrentTagFile->setText(filename);
	}
	else
	{
		m_pCurrentTagFile->clear();
	}

	PopulateTagDefTree();
	EnableControls();
}

void CMannTagDefEditorDialog::PopulateTagDefTree()
{
	m_updatingTree = true;
	{
		const QSignalBlocker blocker(m_pTagsTree);
		m_pTagsTree->clear();
		if (m_pSelectedTagDef)
		{
			for (int groupIndex = 0; groupIndex < m_pSelectedTagDef->GetNumGroups(); ++groupIndex)
				AddGroupToTree(m_pSelectedTagDef->GetGroupName(groupIndex), groupIndex);

			for (int tagIndex = 0; tagIndex < m_pSelectedTagDef->GetNum(); ++tagIndex)
			{
				QTreeWidgetItem* pParent = nullptr;
				const TagGroupID groupId = m_pSelectedTagDef->GetGroupID(tagIndex);
				if (groupId != GROUP_ID_NONE)
				{
					for (int groupIndex = 0; groupIndex < m_pTagsTree->topLevelItemCount(); ++groupIndex)
					{
						QTreeWidgetItem* pGroup = m_pTagsTree->topLevelItem(groupIndex);
						TagID itemId;
						if (!IsTagTreeItem(pGroup, itemId) && itemId == groupId)
						{
							pParent = pGroup;
							break;
						}
					}
				}
				AddTagToTree(m_pSelectedTagDef->GetTagName(tagIndex), tagIndex, pParent);
			}
			m_pTagsTree->expandAll();
			m_pTagsTree->sortItems(0, Qt::AscendingOrder);
		}
	}
	m_updatingTree = false;
}

QTreeWidgetItem* CMannTagDefEditorDialog::AddGroupToTree(const char* pGroupName, TagGroupID groupId, bool select)
{
	auto* pItem = new QTreeWidgetItem(m_pTagsTree);
	pItem->setText(0, QtUtil::ToQStringSafe(pGroupName));
	pItem->setIcon(0, TagDefinitionTreeIcon(0));
	pItem->setData(0, eItemTypeRole, eGroupItem);
	pItem->setData(0, eItemIdRole, static_cast<qulonglong>(groupId));
	pItem->setData(0, ePreviousNameRole, pItem->text(0));
	pItem->setData(0, eOriginalCrcRole, static_cast<qulonglong>(m_pSelectedTagDef->GetGroupCRC(groupId)));
	pItem->setFlags((pItem->flags() | Qt::ItemIsEditable | Qt::ItemIsDropEnabled) & ~Qt::ItemIsDragEnabled);
	if (select)
		m_pTagsTree->setCurrentItem(pItem);
	return pItem;
}

QTreeWidgetItem* CMannTagDefEditorDialog::AddTagToTree(const char* pTagName, TagID tagId, QTreeWidgetItem* pParent, bool select)
{
	auto* pItem = pParent ? new QTreeWidgetItem(pParent) : new QTreeWidgetItem(m_pTagsTree);
	pItem->setText(0, QtUtil::ToQStringSafe(pTagName));
	pItem->setIcon(0, TagDefinitionTreeIcon(1));
	pItem->setData(0, eItemTypeRole, eTagItem);
	pItem->setData(0, eItemIdRole, static_cast<qulonglong>(tagId));
	pItem->setData(0, ePreviousNameRole, pItem->text(0));
	pItem->setData(0, eOriginalCrcRole, static_cast<qulonglong>(m_pSelectedTagDef->GetTagCRC(tagId)));
	pItem->setFlags((pItem->flags() | Qt::ItemIsEditable | Qt::ItemIsDragEnabled) & ~Qt::ItemIsDropEnabled);
	if (select)
		m_pTagsTree->setCurrentItem(pItem);
	return pItem;
}

void CMannTagDefEditorDialog::OnTagTreeSelChanged()
{
	if (m_pSelectedTagDef)
	{
		const TagID tagId = GetSelectedTagID();
		if (tagId != TAG_ID_INVALID)
		{
			const QSignalBlocker blocker(m_pPrioritySpin);
			m_pPrioritySpin->setValue(static_cast<int>(std::min(m_pSelectedTagDef->GetPriority(tagId), 10u)));
		}
	}
	EnableControls();
}

void CMannTagDefEditorDialog::OnTagTreeItemChanged(QTreeWidgetItem* pItem, int column)
{
	if (m_updatingTree || !m_pSelectedTagDef || !pItem || column != 0)
		return;

	const QString previousName = pItem->data(0, ePreviousNameRole).toString();
	const QString newName = pItem->text(0).trimmed();
	if (newName == previousName)
		return;

	const string engineName = QtUtil::ToString(newName);
	TagID itemId;
	const bool isTag = IsTagTreeItem(pItem, itemId);
	const bool valid = isTag ? ValidateTagName(engineName) : ValidateGroupName(engineName);
	if (!valid)
	{
		const QSignalBlocker blocker(m_pTagsTree);
		pItem->setText(0, previousName);
		return;
	}

	for (STagDefPair& pair : m_tagDefLocalCopy)
	{
		if (pair.m_pCopy != m_pSelectedTagDef)
			continue;

		const int32 originalCrc = static_cast<int32>(pItem->data(0, eOriginalCrcRole).toULongLong());
		bool updatedExistingRename = false;
		for (STagDefPair::SRenameInfo& renameInfo : pair.m_renameInfo)
		{
			if (renameInfo.m_originalCRC == originalCrc && renameInfo.m_isGroup != isTag)
			{
				renameInfo.m_newName = engineName;
				updatedExistingRename = true;
				break;
			}
		}
		if (!updatedExistingRename)
		{
			STagDefPair::SRenameInfo renameInfo;
			renameInfo.m_originalCRC = originalCrc;
			renameInfo.m_newName = engineName;
			renameInfo.m_isGroup = !isTag;
			pair.m_renameInfo.push_back(renameInfo);
		}
		pair.m_modified = true;
		break;
	}

	if (isTag)
		m_pSelectedTagDef->SetTagName(itemId, engineName.c_str());
	else
		m_pSelectedTagDef->SetGroupName(itemId, engineName.c_str());
	pItem->setData(0, ePreviousNameRole, newName);
	RemoveUnmodifiedTagDefs();
}

void CMannTagDefEditorDialog::OnPriorityEditChanged()
{
	if (!m_pSelectedTagDef)
		return;
	const TagID tagId = GetSelectedTagID();
	if (tagId == TAG_ID_INVALID)
		return;
	m_pSelectedTagDef->SetPriority(tagId, m_pPrioritySpin->value());
	MarkSelectedTagDefModified();
}

TagID CMannTagDefEditorDialog::GetSelectedTagID() const
{
	TagID itemId;
	return IsTagTreeItem(m_pTagsTree->currentItem(), itemId) ? itemId : TAG_ID_INVALID;
}

TagGroupID CMannTagDefEditorDialog::GetSelectedTagGroupID() const
{
	TagID itemId;
	return m_pTagsTree->currentItem() && !IsTagTreeItem(m_pTagsTree->currentItem(), itemId) ? itemId : GROUP_ID_NONE;
}

bool CMannTagDefEditorDialog::IsTagTreeItem(const QTreeWidgetItem* pItem, TagID& tagId) const
{
	if (!pItem)
		return false;
	tagId = static_cast<TagID>(pItem->data(0, eItemIdRole).toULongLong());
	return pItem->data(0, eItemTypeRole).toInt() == eTagItem;
}

void CMannTagDefEditorDialog::MoveTagInTree(QTreeWidgetItem* pItem)
{
	if (!m_pSelectedTagDef || !pItem)
		return;
	const TagID tagId = static_cast<TagID>(pItem->data(0, eItemIdRole).toULongLong());
	const TagGroupID groupId = pItem->parent()
		? static_cast<TagGroupID>(pItem->parent()->data(0, eItemIdRole).toULongLong())
		: GROUP_ID_NONE;
	m_pSelectedTagDef->SetTagGroup(tagId, groupId);
	m_pSelectedTagDef->AssignBits();
	MarkSelectedTagDefModified();
}

bool CMannTagDefEditorDialog::ValidateTagName(const string& name)
{
	if (name.empty())
	{
		QMessageBox::critical(this, tr("CryMannequin"), tr("Invalid tag name."));
		return false;
	}
	if (m_pSelectedTagDef->Find(name.c_str()) != TAG_ID_INVALID)
	{
		QMessageBox::critical(this, tr("CryMannequin"),
			tr("The tag name '%1' already exists.").arg(QtUtil::ToQStringSafe(name)));
		return false;
	}
	return true;
}

bool CMannTagDefEditorDialog::ValidateGroupName(const string& name)
{
	if (name.empty())
	{
		QMessageBox::critical(this, tr("CryMannequin"), tr("Invalid group name."));
		return false;
	}
	if (m_pSelectedTagDef->FindGroup(name.c_str()) != GROUP_ID_NONE)
	{
		QMessageBox::critical(this, tr("CryMannequin"),
			tr("The group name '%1' already exists.").arg(QtUtil::ToQStringSafe(name)));
		return false;
	}
	return true;
}

bool CMannTagDefEditorDialog::ValidateTagDefName(string& name)
{
	QString filename = QtUtil::ToQStringSafe(name).trimmed();
	if (filename.isEmpty())
	{
		QMessageBox::critical(this, tr("CryMannequin"), tr("Invalid tag definition name."));
		return false;
	}
	if (filename.contains(QLatin1Char('/')) || filename.contains(QLatin1Char('\\')))
	{
		QMessageBox::critical(this, tr("CryMannequin"),
			tr("The tag definition name cannot contain path information."));
		return false;
	}

	const int extensionIndex = filename.lastIndexOf(QLatin1Char('.'));
	if (extensionIndex > 0)
		filename.truncate(extensionIndex);
	if (!filename.endsWith(QStringLiteral("tags"), Qt::CaseInsensitive))
		filename += QStringLiteral("tags");
	filename += QStringLiteral(".xml");

	const string engineFilename = QtUtil::ToString(filename);
	const string fullFilename = string(MANNEQUIN_FOLDER.GetString()) + engineFilename;
	IAnimationDatabaseManager& databaseManager = gEnv->pGameFramework->GetMannequinInterface().GetAnimationDatabaseManager();
	if (databaseManager.FindTagDef(fullFilename.c_str()))
	{
		QMessageBox::critical(this, tr("CryMannequin"),
			tr("The tag definition name '%1' already exists.").arg(filename));
		return false;
	}

	name = engineFilename;
	return true;
}

void CMannTagDefEditorDialog::AdjustTagsForDelete(TagID deletedTagId, QTreeWidgetItem* pParent)
{
	QTreeWidgetItem* pRoot = pParent ? pParent : m_pTagsTree->invisibleRootItem();
	for (int childIndex = 0; childIndex < pRoot->childCount(); ++childIndex)
	{
		QTreeWidgetItem* pChild = pRoot->child(childIndex);
		TagID tagId;
		if (IsTagTreeItem(pChild, tagId))
		{
			if (tagId > deletedTagId)
				pChild->setData(0, eItemIdRole, static_cast<qulonglong>(tagId - 1));
		}
		else
		{
			AdjustTagsForDelete(deletedTagId, pChild);
		}
	}
}

void CMannTagDefEditorDialog::AdjustGroupsForDelete(TagGroupID deletedGroupId)
{
	for (int groupIndex = 0; groupIndex < m_pTagsTree->topLevelItemCount(); ++groupIndex)
	{
		QTreeWidgetItem* pItem = m_pTagsTree->topLevelItem(groupIndex);
		TagID groupId;
		if (!IsTagTreeItem(pItem, groupId) && groupId > deletedGroupId)
			pItem->setData(0, eItemIdRole, static_cast<qulonglong>(groupId - 1));
	}
}

void CMannTagDefEditorDialog::OnFilterTagsButton()
{
	PopulateTagDefList();
	EnableControls();
}

void CMannTagDefEditorDialog::MarkSelectedTagDefModified()
{
	for (STagDefPair& pair : m_tagDefLocalCopy)
	{
		if (pair.m_pCopy == m_pSelectedTagDef)
		{
			pair.m_modified = true;
			RemoveUnmodifiedTagDefs();
			break;
		}
	}
}
