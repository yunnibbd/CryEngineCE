// Copyright 2005-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include "SmartObjectLibrary.h"

#include <QtViewPane.h>

class CSOParamBase;
class IVariable;
class QLineEdit;
class QPushButton;
class QSplitter;
class QTableWidget;
class QTableWidgetItem;
class QTextEdit;
class QTreeWidget;
class QTreeWidgetItem;
class QVarBlockPropertyTree;

// Main Smart Object rule editor.  The rule library remains shared with the
// runtime, while the editor shell is implemented entirely with Qt widgets.
class CSmartObjectsEditorDialog
	: public CDockableWidget
	, public IEditorNotifyListener
{
public:
	explicit CSmartObjectsEditorDialog(QWidget* pParent = nullptr);
	~CSmartObjectsEditorDialog() override;

	const char* GetPaneTitle() const override { return "Smart Objects Editor"; }

	void ReloadEntries(bool fromFile);

private:
	enum EColumn
	{
		eColumn_Enabled,
		eColumn_Name,
		eColumn_Description,
		eColumn_UserClass,
		eColumn_UserState,
		eColumn_ObjectClass,
		eColumn_ObjectState,
		eColumn_Action,
		eColumn_Order,
		eColumn_Count
	};

	void OnEditorNotifyEvent(EEditorNotifyEvent event) override;

	void AddEntry();
	void DuplicateEntry();
	void RemoveEntries();
	void SaveLibrary();
	void ReloadLibrary();
	void MoveSelectedRule(int direction);
	void ManageClasses();
	void ManageStates();
	void ManageEvents();
	void ManageHelpers();

	void OnCurrentRuleChanged();
	void OnRuleItemChanged(QTableWidgetItem* pItem);
	void OnRuleActivated(QTableWidgetItem* pItem);
	void OnFolderChanged();
	void OnFolderItemChanged(QTreeWidgetItem* pItem, int column);
	void OnUpdateProperties(IVariable* pVariable);

	void PopulateFolders(const QString& preferredFolder);
	void PopulateRules(SmartObjectCondition* pPreferredCondition = nullptr);
	QTreeWidgetItem* EnsureFolder(const QString& folder);
	QString CurrentFolder() const;
	SmartObjectCondition* SelectedCondition() const;
	SmartObjectConditions::iterator FindRuleByPtr(const SmartObjectCondition* pCondition);
	void SelectCondition(SmartObjectCondition* pCondition);
	void UpdateRuleRow(int row, const SmartObjectCondition& condition);
	void UpdateActions();
	void ModifyRuleOrder(int from, int to);
	void MoveAllRules(const string& from, const string& to);
	bool ChangeTemplate(SmartObjectCondition* pRule, const CSOParamBase* pParam) const;
	void SetTemplateDefaults(SmartObjectCondition& condition, const CSOParamBase* pParam, string* pMessage = nullptr) const;

	QTreeWidget*            m_pFolders;
	QTableWidget*           m_pRules;
	QVarBlockPropertyTree*  m_pProperties;
	QTextEdit*              m_pDescription;
	QLineEdit*              m_pFilter;
	QPushButton*            m_pDuplicateButton;
	QPushButton*            m_pRemoveButton;
	QPushButton*            m_pMoveUpButton;
	QPushButton*            m_pMoveDownButton;
	QSplitter*              m_pMainSplitter;
	SmartObjectCondition*   m_pEditedCondition;
	bool                    m_ignoreUiChanges;
};
