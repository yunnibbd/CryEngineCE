// Copyright 2013-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include <ICryMannequin.h>

#include <QComboBox>
#include <QLineEdit>
#include <QToolButton>
#include <QTreeWidget>
#include <QWidget>

struct SMannequinContexts;
class CTransitionEditorPage;
class CTransitionBrowser;

struct TTransitionID
{
	TTransitionID()
		: fromID(FRAGMENT_ID_INVALID), toID(FRAGMENT_ID_INVALID) {}

	TTransitionID(FragmentID fromId, FragmentID toId, const SFragTagState& fromTags, const SFragTagState& toTags, SFragmentBlendUid blendUid)
		: fromID(fromId), toID(toId), fromFTS(fromTags), toFTS(toTags), uid(blendUid) {}

	bool operator==(const TTransitionID& rhs) const
	{
		CRY_ASSERT((uid != rhs.uid) || (fromID == rhs.fromID && toID == rhs.toID && fromFTS == rhs.fromFTS && toFTS == rhs.toFTS));
		return uid == rhs.uid;
	}

	bool IsSameBlendVariant(const TTransitionID& rhs) const
	{
		return fromID == rhs.fromID && toID == rhs.toID && fromFTS == rhs.fromFTS && toFTS == rhs.toFTS;
	}

	FragmentID        fromID;
	FragmentID        toID;
	SFragTagState     fromFTS;
	SFragTagState     toFTS;
	SFragmentBlendUid uid;
};

class CTransitionBrowserRecord
{
public:
	struct SRecordData
	{
		SRecordData() : m_bFolder(false) {}
		SRecordData(const string& from, const string& to);
		SRecordData(const TTransitionID& transitionID, float selectTime);

		bool operator==(const SRecordData& rhs) const
		{
			return m_bFolder == rhs.m_bFolder && (m_bFolder ? (m_from == rhs.m_from && m_to == rhs.m_to) : (m_transitionID == rhs.m_transitionID));
		}
		bool operator!=(const SRecordData& rhs) const { return !(*this == rhs); }

		string        m_from;
		string        m_to;
		bool          m_bFolder;
		TTransitionID m_transitionID;
	};

	CTransitionBrowserRecord(const string& from, const string& to);
	CTransitionBrowserRecord(const TTransitionID& transitionID, float selectTime);
	~CTransitionBrowserRecord();

	CTransitionBrowserRecord* GetParent() const { return m_pParent; }
	int GetChildCount() const { return static_cast<int>(m_children.size()); }
	CTransitionBrowserRecord* GetChild(int index) const { return m_children[index]; }
	bool HasChildren() const { return !m_children.empty(); }
	const TTransitionID& GetTransitionID() const;
	const SRecordData& GetRecordData() const { return m_data; }
	bool IsFolder() const { return m_data.m_bFolder; }
	bool IsEqualTo(const TTransitionID& transitionID) const;
	bool IsEqualTo(const SRecordData& data) const;
	void SetBold(bool bold);

private:
	friend class CTransitionBrowserTreeCtrl;
	SRecordData                          m_data;
	CTransitionBrowserRecord*           m_pParent { nullptr };
	std::vector<CTransitionBrowserRecord*> m_children;
	QTreeWidgetItem*                    m_pItem { nullptr };
};

typedef std::vector<CTransitionBrowserRecord::SRecordData> TTransitionBrowserRecordDataCollection;

class CTransitionBrowserTreeCtrl final : public QTreeWidget
{
public:
	typedef CTransitionBrowserRecord CRecord;

	struct SPresentationState
	{
	private:
		TTransitionBrowserRecordDataCollection                 expandedRecordDataCollection;
		TTransitionBrowserRecordDataCollection                 selectedRecordDataCollection;
		std::unique_ptr<CTransitionBrowserRecord::SRecordData> pFocusedRecordData;
		friend class CTransitionBrowserTreeCtrl;
	};

	explicit CTransitionBrowserTreeCtrl(CTransitionBrowser* pTransitionBrowser, QWidget* pParent = nullptr);
	~CTransitionBrowserTreeCtrl() override;

	void BeginUpdate() { setUpdatesEnabled(false); }
	void EndUpdate() { setUpdatesEnabled(true); }
	void Populate() { viewport()->update(); }
	void RedrawControl() { viewport()->update(); }
	void DeleteAllItems();
	void AddTreeRecord(CRecord* pRecord, CRecord* pParent);
	void EnsureItemVisible(CRecord* pRecord);
	int  GetSelectedCount() const { return selectedItems().size(); }
	CRecord* GetFocusedRecord() const;
	void SelectItem(const TTransitionID& transitionID);
	CRecord* FindRecordForTransition(const TTransitionID& transitionID);
	void SavePresentationState(SPresentationState& outState) const;
	void RestorePresentationState(const SPresentationState& state);
	void SetBold(const TTransitionBrowserRecordDataCollection& recordDataCollection, bool bold = true);

protected:
	void keyPressEvent(QKeyEvent* pEvent) override;

private:
	void SelectAndFocusRecordDataCollection(const CRecord::SRecordData* pFocusedRecordData, const TTransitionBrowserRecordDataCollection* pSelectedRecordDataCollection);
	void ExpandRowsForRecordDataCollection(const TTransitionBrowserRecordDataCollection& expandedRecordDataCollection);
	CRecord* SearchRecordForTransition(CRecord* pRecord, const TTransitionID& transitionID) const;
	void SelectItem(CRecord* pRecord);
	void SetBoldRecursive(CRecord* pRecord, const TTransitionBrowserRecordDataCollection& recordDataCollection, bool bold);
	void VisitRecords(const std::function<void(CRecord*)>& visitor) const;

	CTransitionBrowser* m_pTransitionBrowser;
	std::vector<CRecord*> m_rootRecords;
};

class CTransitionComboBox final : public QComboBox
{
public:
	using QComboBox::QComboBox;
	void ResetContent() { clear(); }
	void AddString(const char* text) { addItem(QString::fromUtf8(text)); }
	int  GetCurSel() const { return currentIndex(); }
	void SetCurSel(int index) { setCurrentIndex(index); }
};

class CTransitionLineEdit final : public QLineEdit
{
public:
	using QLineEdit::QLineEdit;
	void SetWindowText(const char* value) { setText(QString::fromUtf8(value)); }
	void SetSel(int start, int length) { setSelection(start, length); }
	void GetWindowText(char* buffer, int capacity) const { cry_strcpy(buffer, capacity, text().toUtf8().constData()); }
	void SetFocus() { setFocus(Qt::OtherFocusReason); }
};

class CTransitionBrowser : public QWidget
{
public:
	explicit CTransitionBrowser(CTransitionEditorPage& transitionEditorPage, QWidget* pParent = nullptr);
	~CTransitionBrowser() override = default;

	void Refresh();
	void SetContext(SMannequinContexts& context);
	void SelectAndOpenRecord(const TTransitionID& transitionID);
	void FindFragmentReferences(const string& fragSearchStr);
	void FindTagReferences(const string& tagSearchStr);
	void FindClipReferences(const string& icafSearchStr);

private:
	void BuildUi();
	void OnSelectionChanged();
	void OnItemDoubleClicked(QTreeWidgetItem* pItem);
	void UpdateButtonStatus();
	void SetDatabase(IAnimationDatabase* animDB);
	void SetScopeContextDataIdx(int scopeContextDataIdx);
	void SetOpenedRecord(CTransitionBrowserRecord* pRecordToOpen, const TTransitionID& pickedTransitionID);
	CTransitionBrowserRecord* GetSelectedRecord();
	bool GetSelectedTransition(TTransitionID& outTransitionID);
	void OpenSelected();
	void EditSelected();
	void CopySelected();
	void DeleteSelected();
	void OpenSelectedTransition(const TTransitionID& transitionID);
	bool ShowTransitionSettingsDialog(TTransitionID& inoutTransitionID, const char* windowCaption);
	bool DeleteTransition(const TTransitionID& transitionToDelete);
	void OnNewBtn();
	void OnEditBtn();
	void OnCopyBtn();
	void OnDeleteBtn();
	void OnOpenBtn();
	void OnChangeContext();
	void OnSwapFragmentFilters();
	void OnSwapTagFilters();
	void OnSwapAnimClipFilters();
	void OnChangeFilterTagsFrom();
	void OnChangeFilterFragmentsFrom();
	void OnChangeFilterAnimClipFrom();
	void OnChangeFilterTagsTo();
	void OnChangeFilterFragmentsTo();
	void OnChangeFilterAnimClipTo();
	void UpdateTags(std::vector<string>& tags, const string& tagString);
	void UpdateFilters();
	bool FilterByAnimClip(FragmentID fragId, const SFragTagState& tagState, const string& filter);
	bool HasOpenedRecord() const { return !m_openedRecordDataCollection.empty(); }

	CTransitionBrowserTreeCtrl m_treeCtrl;
	CTransitionComboBox        m_cbContext;
	IAnimationDatabase*        m_animDB;
	CTransitionEditorPage&     m_transitionEditorPage;
	QToolButton m_newButton;
	QToolButton m_editButton;
	QToolButton m_copyButton;
	QToolButton m_deleteButton;
	QToolButton m_openButton;
	QToolButton m_swapFragmentButton;
	QToolButton m_swapTagButton;
	QToolButton m_swapAnimClipButton;
	CTransitionLineEdit m_editFilterTagsFrom;
	CTransitionLineEdit m_editFilterFragmentIDsFrom;
	CTransitionLineEdit m_editFilterAnimClipFrom;
	CTransitionLineEdit m_editFilterTagsTo;
	CTransitionLineEdit m_editFilterFragmentIDsTo;
	CTransitionLineEdit m_editFilterAnimClipTo;

	string              m_filterTextFrom;
	std::vector<string> m_filtersFrom;
	string              m_filterFragmentIDTextFrom;
	string              m_filterAnimClipFrom;
	string              m_filterTextTo;
	std::vector<string> m_filtersTo;
	string              m_filterFragmentIDTextTo;
	string              m_filterAnimClipTo;
	SMannequinContexts* m_context;
	int                 m_scopeContextDataIdx;
	TTransitionBrowserRecordDataCollection m_openedRecordDataCollection;
	TTransitionID                          m_openedTransitionID;
};
