// Copyright 2005-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include "BaseLibrary.h"
#include "BaseLibraryItem.h"
#include "DataBaseDialog.h"
#include "IEditorImpl.h"

class CBaseLibraryManager;
class CGameTokenItem;
class CGameTokenManager;
class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QShowEvent;
class QTextEdit;
class QTreeWidget;
class QTreeWidgetItem;
class QSplitter;

class CGameTokenDialog final : public QWidget, public CDataBaseDialogPage, public IEditorNotifyListener
{
	Q_OBJECT

public:
	explicit CGameTokenDialog(QWidget* pParent = nullptr);
	~CGameTokenDialog() override;

	QWidget* GetWidget() override { return this; }
	void     SetActive(bool bActive) override;
	void     Update() override;
	bool     TrySelectItem(IDataBaseItem* pItem) override;
	void     ReloadLibraries() override { ReloadLibs(); }
	void     SelectLibraryByName(const string& library) override { SelectLibrary(library); }

	CGameTokenItem* GetSelectedGameToken();
	void            SetSelectedGameToken(CGameTokenItem* pItem);
	void            UpdateSelectedItemInReport();
	void            SelectLibrary(const string& library, bool bForceSelect = false);

private:
	enum class ETokenField
	{
		Type,
		Value,
		Description,
		LocalOnly
	};

	void BuildUi();
	void ReloadLibs();
	void ReloadItems();
	void SelectItem(CBaseLibraryItem* pItem, bool bForceReload = false);
	bool CanSelectItem(CBaseLibraryItem* pItem) const;
	bool SetItemName(CBaseLibraryItem* pItem, const string& groupName, const string& itemName);
	void DeleteItem(CBaseLibraryItem* pItem);

	void OnEditorNotifyEvent(EEditorNotifyEvent event) override;
	void OnAddLibrary();
	void OnRemoveLibrary();
	void OnLoadLibrary();
	void OnSave();
	void OnAddItem();
	void OnRenameItem();
	void OnClone();
	void OnCopy();
	void OnPaste();
	void showEvent(QShowEvent* pEvent) override;

	void SyncLibraryCombo();
	void OnTreeSelectionChanged();
	void OnTreeItemChanged(QTreeWidgetItem* pItem, int column);
	void UpdateDetails();
	void UpdateField(ETokenField field, const string& value = "", bool boolValue = false);
	void RemoveSelectedItems();
	std::vector<CGameTokenItem*> GetSelectedItems() const;

	CGameTokenManager*              m_pGameTokenManager = nullptr;
	CBaseLibraryManager*            m_pItemManager = nullptr;
	_smart_ptr<CBaseLibrary>        m_pLibrary;
	_smart_ptr<CBaseLibraryItem>    m_pCurrentItem;
	std::set<CBaseLibraryItem*>     m_selectedItems;
	string                          m_selectedLib;
	string                          m_selectedGroup;
	QComboBox*                      m_pLibraryCombo = nullptr;
	QTreeWidget*                    m_pTokenTree = nullptr;
	QLabel*                         m_pTokenName = nullptr;
	QComboBox*                      m_pTokenType = nullptr;
	QLineEdit*                      m_pTokenValue = nullptr;
	QCheckBox*                      m_pTokenLocalOnly = nullptr;
	QTextEdit*                      m_pTokenDescription = nullptr;
	QSplitter*                      m_pMainSplitter = nullptr;
	bool                            m_bLibsLoaded = false;
	bool                            m_bSkipUpdateItems = false;
	bool                            m_bBatchDelete = false;
	bool                            m_bLayoutInitialized = false;
};
