// Copyright 2005-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include <Controls/EditorDialog.h>
#include <QHash>

class QLabel;
class QPushButton;
class QTreeWidget;
class QTreeWidgetItem;

class CSmartObjectClassDialog : public CEditorDialog
{
public:
	CSmartObjectClassDialog(QWidget* pParent = nullptr, bool multi = false);

	void SetSOClass(const string& value) { m_sSOClass = value; }
	const string& GetSOClass() const { return m_sSOClass; }
	void EnableOK() { m_bEnableOK = true; }
	int DoModal();

private:
	using TSOClassesSet = std::set<string>;

	void Refresh();
	void UpdateSelection();
	void UpdateCheckedClasses(bool markModified);
	void OnItemChanged(QTreeWidgetItem* pItem);
	void OnNewBtn();
	void OnEditBtn();
	QTreeWidgetItem* AddItem(const char* name, const char* location, QHash<QString, QTreeWidgetItem*>& folders);
	QTreeWidgetItem* FindItem(const char* name) const;
	bool IsClassItem(const QTreeWidgetItem* pItem) const;

	string                          m_sSOClass;
	bool                            m_bMultiple;
	bool                            m_bEnableOK;
	TSOClassesSet                   m_setClasses;
	QHash<QString, QTreeWidgetItem*> m_itemsByName;
	QTreeWidget*                    m_pTree;
	QLabel*                         m_pDescription;
	QLabel*                         m_pSelectionList;
	QPushButton*                    m_pEditButton;
	QPushButton*                    m_pOkButton;
	QPushButton*                    m_pCancelButton;
};
