// Copyright 2012-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include <Controls/EditorDialog.h>
#include <CryString/CryString.h>
#include <ICryMannequinEditor.h>
#include <ICryMannequinDefs.h>

class CTagDefinition;
class CTagDefTreeCtrl;
class QLineEdit;
class QListWidget;
class QListWidgetItem;
class QPushButton;
class QSpinBox;
class QToolButton;
class QTreeWidgetItem;

class CMannTagDefEditorDialog : public CEditorDialog
{
public:
	explicit CMannTagDefEditorDialog(const QString& tagFilename = QString(), QWidget* pParent = nullptr);
	~CMannTagDefEditorDialog() override;

	int DoModal();

private:
	friend class CTagDefTreeCtrl;

	struct STagDefPair
	{
		STagDefPair(const CTagDefinition* pOriginal, CTagDefinition* pCopy)
			: m_pOriginal(pOriginal)
			, m_pCopy(pCopy)
			, m_modified(false)
		{}

		const CTagDefinition* m_pOriginal;
		CTagDefinition*       m_pCopy;
		bool                  m_modified;

		struct SRenameInfo
		{
			string m_newName;
			int32  m_originalCRC;
			bool   m_isGroup;
		};
		DynArray<SRenameInfo> m_renameInfo;
	};

	void SetupUi();
	void PopulateTagDefList();
	void PopulateTagDefListRec(const string& baseDir);
	void AddTagDefToList(CTagDefinition* pTagDef, bool select = false);
	QTreeWidgetItem* AddGroupToTree(const char* szGroup, TagGroupID groupID, bool select = false);
	QTreeWidgetItem* AddTagToTree(const char* szTag, TagID tagID, QTreeWidgetItem* pParent, bool select = false);
	void PopulateTagDefTree();
	void EnableControls();
	void RemoveUnmodifiedTagDefs();
	void MarkSelectedTagDefModified();

	void OnNewDefButton();
	void OnNewGroupButton();
	void OnEditGroupButton();
	void OnDeleteGroupButton();
	void OnNewTagButton();
	void OnEditTagButton();
	void OnDeleteTagButton();
	void OnFilterTagsButton();
	void OnTagDefListItemChanged(QListWidgetItem* pCurrent);
	void OnTagTreeSelChanged();
	void OnTagTreeItemChanged(QTreeWidgetItem* pItem, int column);
	void OnPriorityEditChanged();
	void OnOKButton();

	bool ConfirmDelete(const QString& text) const;
	bool ValidateTagName(const string& name);
	bool ValidateGroupName(const string& name);
	bool ValidateTagDefName(string& name);

	TagID GetSelectedTagID() const;
	TagGroupID GetSelectedTagGroupID() const;
	bool IsTagTreeItem(const QTreeWidgetItem* pItem, TagID& tagID) const;
	void MoveTagInTree(QTreeWidgetItem* pItem);
	void AdjustTagsForDelete(TagID deletedTagID, QTreeWidgetItem* pParent = nullptr);
	void AdjustGroupsForDelete(TagGroupID deletedGroupID);

	CTagDefTreeCtrl* m_pTagsTree;
	QListWidget*     m_pTagDefList;
	QLineEdit*       m_pCurrentTagFile;
	QSpinBox*        m_pPrioritySpin;
	QToolButton*     m_pNewDefButton;
	QToolButton*     m_pFilterTagsButton;
	QToolButton*     m_pNewGroupButton;
	QToolButton*     m_pEditGroupButton;
	QToolButton*     m_pDeleteGroupButton;
	QToolButton*     m_pNewTagButton;
	QToolButton*     m_pEditTagButton;
	QToolButton*     m_pDeleteTagButton;
	QPushButton*     m_pOkButton;

	CTagDefinition*     m_pSelectedTagDef;
	DynArray<STagDefPair> m_tagDefLocalCopy;
	SSnapshotCollection m_snapshotCollection;
	QString             m_initialTagFilename;
	bool                m_updatingTree;
};
