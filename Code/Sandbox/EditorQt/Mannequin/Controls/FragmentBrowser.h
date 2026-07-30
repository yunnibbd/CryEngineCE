// Copyright 2011-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include <ICryMannequin.h>

#include <QCheckBox>
#include <QComboBox>
#include <QLineEdit>
#include <QToolButton>
#include <QTreeWidget>
#include <QWidget>

class CMannFragmentEditor;
struct SMannequinContexts;
class CFragmentBrowser;
class QDragEnterEvent;
class QDragMoveEvent;
class QDropEvent;
class QMimeData;

using TFragmentTreeItem = QTreeWidgetItem*;

// A small adapter keeps the established tree traversal code independent from
// the widget implementation while the browser itself is now entirely Qt.
class CFragmentTreeCtrl final : public QTreeWidget
{
public:
	explicit CFragmentTreeCtrl(QWidget* pParent = nullptr);
	void SetBrowser(CFragmentBrowser* pBrowser) { m_pBrowser = pBrowser; }

	TFragmentTreeItem InsertItem(const char* text, int image, int selectedImage, TFragmentTreeItem parent = nullptr, TFragmentTreeItem after = nullptr);
	TFragmentTreeItem InsertItem(const string& text, int image, int selectedImage, TFragmentTreeItem parent = nullptr, TFragmentTreeItem after = nullptr);
	void              DeleteAllItems();
	void              DeleteItem(TFragmentTreeItem item);
	bool              ItemHasChildren(TFragmentTreeItem item) const;
	TFragmentTreeItem GetRootItem() const;
	TFragmentTreeItem GetChildItem(TFragmentTreeItem item) const;
	TFragmentTreeItem GetParentItem(TFragmentTreeItem item) const;
	TFragmentTreeItem GetNextItem(TFragmentTreeItem item, unsigned int relation = 0) const;
	TFragmentTreeItem GetNextVisibleItem(TFragmentTreeItem item) const;
	TFragmentTreeItem GetPrevVisibleItem(TFragmentTreeItem item) const;
	TFragmentTreeItem GetSelectedItem() const;
	TFragmentTreeItem GetFirstSelectedItem() const;
	TFragmentTreeItem GetNextSelectedItem(TFragmentTreeItem item) const;
	void              SelectAll(bool select);
	void              SelectItem(TFragmentTreeItem item);
	void              EnsureVisible(TFragmentTreeItem item);
	void              Expand(TFragmentTreeItem item, unsigned int action);
	string            GetItemText(TFragmentTreeItem item) const;
	void              SetItemText(TFragmentTreeItem item, const char* text);
	quintptr          GetItemData(TFragmentTreeItem item) const;
	void              SetItemData(TFragmentTreeItem item, quintptr data);
	unsigned int      GetItemState(TFragmentTreeItem item, unsigned int mask) const;
	void              SetItemState(TFragmentTreeItem item, unsigned int state, unsigned int mask);
	void              SetRedraw(bool redraw);
	void              GetScrollInfo(int, SCROLLINFO* info) const;
	void              SetScrollInfo(int, const SCROLLINFO* info);

protected:
	void startDrag(Qt::DropActions supportedActions) override;
	void dragEnterEvent(QDragEnterEvent* pEvent) override;
	void dragMoveEvent(QDragMoveEvent* pEvent) override;
	void dropEvent(QDropEvent* pEvent) override;

private:
	CFragmentBrowser* m_pBrowser { nullptr };
};

class CFragmentComboBox final : public QComboBox
{
public:
	using QComboBox::QComboBox;
	void ResetContent() { clear(); }
	void AddString(const char* text) { addItem(QString::fromUtf8(text)); }
	int  GetCurSel() const { return currentIndex(); }
	void SetCurSel(int index) { setCurrentIndex(index); }
};

class CFragmentLineEdit final : public QLineEdit
{
public:
	using QLineEdit::QLineEdit;
	void SetWindowText(const char* value) { setText(QString::fromUtf8(value)); }
	void SetSel(int start, int length) { setSelection(start, length); }
	void GetWindowText(char* buffer, int capacity) const
	{
		cry_strcpy(buffer, capacity, text().toUtf8().constData());
	}
};

class CFragmentCheckBox final : public QCheckBox
{
public:
	using QCheckBox::QCheckBox;
	int  GetCheck() const { return isChecked() ? 1 : 0; }
	void SetCheck(int checked) { setChecked(checked != 0); }
};

class CFragmentBrowser : public QWidget
{
	class CTreeCtrlExpansionStateSaver
	{
	public:
		explicit CTreeCtrlExpansionStateSaver(CFragmentBrowser& fragmentBrowser);
		CTreeCtrlExpansionStateSaver(CFragmentBrowser& fragmentBrowser, TFragmentTreeItem parent);
		void Save();
		void Restore();

	private:
		template<typename TFunc>
		void TraverseHierarchy(TFunc func);

		CFragmentBrowser&  m_fragmentBrowser;
		TFragmentTreeItem  m_parent;
		std::vector<string> m_savedExpandedNodesPaths;
	};

public:
	explicit CFragmentBrowser(CMannFragmentEditor& fragEditor, QWidget* pParent = nullptr);
	~CFragmentBrowser() override;

	void SaveLayout(const XmlNodeRef& xmlLayout);
	void LoadLayout(const XmlNodeRef& xmlLayout);
	void Update();
	void SetContext(SMannequinContexts& context);
	void SetScopeContext(int scopeContextID);
	bool SelectFragments(const std::vector<FragmentID>& fragmentIDs, const std::vector<SFragTagState>& tagStates, const std::vector<uint32>& options);
	bool SelectFragment(FragmentID fragmentID, const SFragTagState& tagState, uint32 option = 0);
	bool SetTagState(const std::vector<SFragTagState>& newTagsVec);

	typedef Functor0 OnScopeContextChangedCallback;
	void       SetOnScopeContextChangedCallback(OnScopeContextChangedCallback onScopeContextChangedCallback);
	FragmentID GetSelectedFragmentId() const;
	string     GetSelectedNodeText() const;
	void       GetSelectedNodeTexts(std::vector<string>& outTexts) const;
	void       GetSelectedNodeFullTexts(std::vector<string>& outTexts) const;
	void       GetExpandedNodes(std::vector<string>& outTexts) const;
	string     GetNodePathName(TFragmentTreeItem item) const;
	void       SetADBFileNameTextToCurrent();
	int        GetScopeContextId() const { return m_cbContext.GetCurSel(); }
	void       RebuildAll();

	const std::vector<SFragTagState>& GetFragmentTagStates() const { return m_tagStates; }
	const std::vector<FragmentID>&    GetFragmentIDs() const       { return m_fragmentIDs; }
	void                              ClearSelectedItemData();

protected:
	bool eventFilter(QObject* pWatched, QEvent* pEvent) override;

private:
	friend class CFragmentTreeCtrl;

	void BuildUi();
	void EditSelectedItem();
	void SetEditItem(const std::vector<TFragmentTreeItem>& boldItems, std::vector<FragmentID> fragmentIDs, const std::vector<SFragTagState>& tagStates, const std::vector<uint32>& options);
	void SetDatabase(IAnimationDatabase* animDB);
	TFragmentTreeItem FindFragmentItem(FragmentID fragmentID, const SFragTagState& tagState, uint32 option) const;
	void CleanFragmentID(FragmentID fragID);
	void CleanFragment(FragmentID fragID);
	void BuildFragment(FragmentID fragID);
	void RebuildFragment(FragmentID fragID);
	TFragmentTreeItem FindInChildren(const char* szTagStr, TFragmentTreeItem parent);
	IAnimationDatabase* FindHostDatabase(uint32 contextID, const SFragTagState& tagState) const;
	string GetItemText(TFragmentTreeItem item) const;

	struct STreeFragmentData
	{
		FragmentID         fragID;
		SFragTagState      tagState;
		uint32             option;
		TFragmentTreeItem item;
		bool               tagSet;
	};

	void OnTreeContextMenu(const QPoint& position);
	void OnChangeFilterTags();
	void OnChangeFilterFragments();
	void OnChangeFilterAnimClip();
	void OnToggleSubfolders();
	void OnToggleShowEmpty();
	void OnNewBtn();
	void OnEditBtn();
	void OnDeleteBtn();
	void OnTagDefEditorBtn();
	void OnChangeContext();
	void OnNewDefinitionBtn();
	void OnDeleteDefinitionBtn();
	void OnRenameDefinitionBtn();
	void SelectFirstKey();
	uint32 AddNewFragment(FragmentID fragID, const SFragTagState& newTagState, const string& animName);
	void UpdateControlEnabledStatus();
	void OnSelectionChanged();
	void OnMenuCopy();
	void OnMenuPaste(bool advancedPaste);
	bool AddNewDefinition(bool pasteAction = false);
	void KeepCorrectData();
	QMimeData* CreateFragmentDescriptionMimeData(TFragmentTreeItem item) const;
	FragmentID GetValidFragmentForAnimation(TFragmentTreeItem item, const QMimeData* pData, string* pAnimationName = nullptr) const;
	bool AddAnimationToFragment(FragmentID fragmentId, const string& animationName);

	CFragmentTreeCtrl m_treeCtrl;
	CFragmentComboBox m_cbContext;
	CFragmentLineEdit m_editFilterTags;
	CFragmentLineEdit m_editFilterFragmentIDs;
	CFragmentLineEdit m_editAnimClipFilter;
	CFragmentCheckBox m_chkShowSubFolders;
	CFragmentCheckBox m_chkShowEmptyFolders;
	QToolButton       m_newEntry;
	QToolButton       m_deleteEntry;
	QToolButton       m_editEntry;
	QToolButton       m_newID;
	QToolButton       m_deleteID;
	QToolButton       m_renameID;
	QToolButton       m_tagDefEditor;

	bool                m_showSubFolders;
	bool                m_showEmptyFolders;
	string              m_filterText;
	std::vector<string> m_filters;
	string              m_filterFragmentIDText;
	string              m_filterAnimClipText;
	IAnimationDatabase* m_animDB;
	CMannFragmentEditor& m_fragEditor;
	std::vector<TFragmentTreeItem> m_boldItems;

	struct SCopyItem
	{
		SCopyItem(const CFragment& fragment_, const SFragTagState tagState_)
			: fragment(fragment_), tagState(tagState_) {}
		CFragment     fragment;
		SFragTagState tagState;
	};
	typedef std::vector<SCopyItem> TCopiedItems;
	TCopiedItems m_copiedItems;

	struct SCopyItemFragmentID
	{
		SCopyItemFragmentID() : fragmentID(FRAGMENT_ID_INVALID) {}
		FragmentID   fragmentID;
		SFragmentDef fragmentDef;
		string       subTagDefinitionFilename;
	};
	SCopyItemFragmentID m_copiedFragmentIDData;
	CFragmentLineEdit   m_CurrFile;
	SMannequinContexts* m_context;
	int                 m_scopeContext;
	FragmentID          m_fragmentID;
	std::vector<FragmentID> m_fragmentIDs;
	SFragTagState              m_tagState;
	std::vector<SFragTagState> m_tagStates;
	uint32                     m_option;
	std::vector<uint32>        m_options;

	typedef std::vector<STreeFragmentData*> TFragmentData;
	TFragmentData                   m_fragmentData;
	std::vector<TFragmentTreeItem> m_fragmentItems;
	float                           m_filterDelay;
	OnScopeContextChangedCallback   m_onScopeContextChangedCallback;
};

template<typename TFunc>
void CFragmentBrowser::CTreeCtrlExpansionStateSaver::TraverseHierarchy(TFunc func)
{
	CFragmentTreeCtrl& treeCtrl = m_fragmentBrowser.m_treeCtrl;
	std::vector<TFragmentTreeItem> parentStack;
	parentStack.reserve(64);
	parentStack.push_back(m_parent);
	while (!parentStack.empty())
	{
		TFragmentTreeItem currentParent = parentStack.back();
		parentStack.pop_back();
		if (treeCtrl.ItemHasChildren(currentParent))
		{
			TFragmentTreeItem currentChild = treeCtrl.GetChildItem(currentParent);
			while (currentChild != nullptr)
			{
				func(currentChild);
				parentStack.push_back(currentChild);
				currentChild = treeCtrl.GetNextItem(currentChild, TVGN_NEXT);
			}
		}
	}
}
