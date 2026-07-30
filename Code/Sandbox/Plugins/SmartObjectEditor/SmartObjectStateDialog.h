// Copyright 2005-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include <set>

#include <Controls/EditorDialog.h>
#include <QHash>

class QLabel;
class QPushButton;
class QTreeWidget;
class QTreeWidgetItem;

class CSmartObjectStateDialog : public CEditorDialog
{
public:
	CSmartObjectStateDialog(QWidget* pParent = nullptr, bool multi = false, bool hasAdvanced = false);

	void SetSOState(const string& value) { m_sSOState = value; }
	const string& GetSOState() const { return m_sSOState; }
	int DoModal();

private:
	enum class EStateMode { None, Include, Exclude };
	using TStatesSet = std::set<string>;

	void Refresh();
	void UpdateSelection();
	void CycleState(QTreeWidgetItem* pItem);
	void SetItemMode(QTreeWidgetItem* pItem, EStateMode mode);
	void UpdateCurrentStates(bool markModified);
	void StoreResult();
	void OnNewBtn();
	void OnEditBtn();
	QTreeWidgetItem* AddItem(const char* name, const char* location, QHash<QString, QTreeWidgetItem*>& folders);
	QTreeWidgetItem* FindItem(const char* name) const;
	bool IsStateItem(const QTreeWidgetItem* pItem) const;

	string                           m_sSOState;
	bool                             m_bMultiple;
	bool                             m_bHasAdvanced;
	TStatesSet                       m_positive;
	TStatesSet                       m_negative;
	QHash<QString, QTreeWidgetItem*> m_itemsByName;
	QTreeWidget*                     m_pTree;
	QLabel*                          m_pDescription;
	QLabel*                          m_pIncludeList;
	QLabel*                          m_pExcludeList;
	QPushButton*                     m_pEditButton;
	QPushButton*                     m_pOkButton;
	QPushButton*                     m_pCancelButton;
};
