// Copyright 2005-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include "BaseLibraryDialog.h"

class CGameTokenItem;
class CGameTokenManager;
class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QTextEdit;
class QTreeWidget;
class QTreeWidgetItem;
class QWinWidget;

class CGameTokenDialog : public CBaseLibraryDialog
{
	DECLARE_DYNAMIC(CGameTokenDialog)

public:
	explicit CGameTokenDialog(CWnd* pParent);
	~CGameTokenDialog() override;

	void Update() override;
	UINT GetDialogMenuID() override;

	CGameTokenItem* GetSelectedGameToken();
	void SetSelectedGameToken(CGameTokenItem* pItem);
	void UpdateSelectedItemInReport();
	void SelectLibrary(const string& library, bool bForceSelect = false) override;

protected:
	BOOL OnInitDialog() override;
	BOOL OnCmdMsg(UINT nID, int nCode, void* pExtra, AFX_CMDHANDLERINFO* pHandlerInfo) override;
	LRESULT WindowProc(UINT message, WPARAM wParam, LPARAM lParam) override;

	void ReloadLibs() override;
	void ReloadItems() override;
	void SelectItem(CBaseLibraryItem* pItem, bool bForceReload = false) override;
	void DeleteItem(CBaseLibraryItem* pItem) override;
	void OnEditorNotifyEvent(EEditorNotifyEvent event) override;
	void OnCopy() override;
	void OnPaste() override;
	void OnAddItem() override;

private:
	enum class ETokenField
	{
		Type,
		Value,
		Description,
		LocalOnly
	};

	void ResizeQtHost();
	void SyncLibraryCombo();
	void OnTreeSelectionChanged();
	void OnTreeItemChanged(QTreeWidgetItem* pItem, int column);
	void UpdateDetails();
	void UpdateField(ETokenField field, const CString& value = "", bool boolValue = false);
	void RemoveSelectedItems();
	std::vector<CGameTokenItem*> GetSelectedItems() const;

	CGameTokenManager* m_pGameTokenManager = nullptr;
	QWinWidget*        m_pQtHost = nullptr;
	QComboBox*         m_pLibraryCombo = nullptr;
	QTreeWidget*       m_pTokenTree = nullptr;
	QLabel*            m_pTokenName = nullptr;
	QComboBox*         m_pTokenType = nullptr;
	QLineEdit*         m_pTokenValue = nullptr;
	QCheckBox*         m_pTokenLocalOnly = nullptr;
	QTextEdit*         m_pTokenDescription = nullptr;
	bool               m_bSkipUpdateItems = false;
	bool               m_bBatchDelete = false;
};
