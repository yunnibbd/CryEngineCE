// Copyright 2006-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include "DialogScriptView.h"
#include "QtViewPane.h"

#include <QTreeWidget>

class CBaseObject;
class CDialogManager;
class QAction;
class QGroupBox;
class QPlainTextEdit;
class QPushButton;
class QSplitter;
class QTreeWidgetItem;

#define DIALOG_EDITOR_NAME "Dialog Editor"
#define DIALOG_EDITOR_VER  "1.00"

class CDialogEditorDialog;

class CDialogFolderCtrl final : public QTreeWidget
{
public:
	explicit CDialogFolderCtrl(QWidget* pParent = nullptr);
	~CDialogFolderCtrl() override;

	void    Reload();
	void    SetDialog(CDialogEditorDialog* pDialog) { m_pDialog = pDialog; }
	void   GotoEntry(const string& entry);
	void   UpdateEntry(const string& entry);
	string GetCurrentGroup();

private:
	void OnSelectionChanged();
	void OnContextMenu(const QPoint& position);
	void UpdateSCStatus(QTreeWidgetItem* pItem, CEditorDialogScript* pScript = nullptr, bool useCached = false);
	void UpdateChildren(QTreeWidgetItem* pItem);

	CDialogEditorDialog* m_pDialog;
};

class CDialogEditorDialog final
	: public CDockableWidget
	, public IEditorNotifyListener
{
public:
	explicit CDialogEditorDialog(QWidget* pParent = nullptr);
	~CDialogEditorDialog() override;

	const char* GetPaneTitle() const override { return DIALOG_EDITOR_NAME; }

	CDialogManager* GetManager() const { return m_pDM; }
	bool SetCurrentScript(const string& script, bool selectInTree, bool saveModified = true, bool forceUpdate = false);
	bool SetCurrentScript(CEditorDialogScript* pScript, bool selectInTree, bool saveModified = true, bool forceUpdate = false);
	void NotifyChange(CEditorDialogScript* pScript, bool changed);
	void UpdateHelp(const QString& help);
	void UpdateActions();

	enum ESourceControlOp
	{
		ESCM_IMPORT,
		ESCM_CHECKIN,
		ESCM_CHECKOUT,
		ESCM_UNDO_CHECKOUT,
		ESCM_GETLATEST,
	};

	bool DoSourceControlOp(CEditorDialogScript* pScript, ESourceControlOp operation);

private:
	friend class CDialogFolderCtrl;

	void BuildUi();
	void OnEditorNotifyEvent(EEditorNotifyEvent event) override;
	void ReloadDialogBrowser();
	void OnLocalEdit();
	void OnAddDialog();
	void OnDelDialog();
	void OnRenameDialog();
	void OnDescriptionEdit();
	bool SaveCurrent();
	void UpdateWindowText(CEditorDialogScript* pScript, bool modified, bool titleOnly);
	CDialogScriptView* m_pView;
	CDialogFolderCtrl* m_pCtrlBrowser;
	QPlainTextEdit*    m_pDescription;
	QPlainTextEdit*    m_pHelp;
	QGroupBox*         m_pDescriptionGroup;
	QAction*           m_pAddLineAction;
	QAction*           m_pDeleteLineAction;
	QPushButton*       m_pDeleteDialogButton;
	QPushButton*       m_pRenameDialogButton;
	QSplitter*         m_pMainSplitter;
	QSplitter*         m_pRightSplitter;
	CDialogManager*    m_pDM;
	bool               m_updatingDescription;
};
