// Copyright 2004-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include "BaseLibrary.h"
#include "BaseLibraryItem.h"
#include "DataBaseDialog.h"
#include "IEditorImpl.h"

#include <functional>
#include <QString>

class CBaseLibraryManager;
class QAction;
class QComboBox;
class QShowEvent;
class QSplitter;
class QToolBar;
class QTreeWidget;
class QTreeWidgetItem;

//! MFC-free common implementation for legacy data-base library pages.
class CQtLibraryDialog : public QWidget, public CDataBaseDialogPage, public IEditorNotifyListener
{
public:
	explicit CQtLibraryDialog(CBaseLibraryManager* pManager, QWidget* pParent = nullptr, QTreeWidget* pTreeWidget = nullptr);
	~CQtLibraryDialog() override;

	QWidget* GetWidget() override { return this; }
	void     SetActive(bool bActive) override;
	void     Update() override {}
	bool     TrySelectItem(IDataBaseItem* pItem) override;
	void     ReloadLibraries() override { Reload(); }
	void     SelectLibraryByName(const string& library) override { SelectLibrary(library); }

	virtual void Reload();
	virtual void ReloadLibs();
	virtual void ReloadItems();
	virtual void SelectLibrary(const string& library, bool bForceSelect = false);
	virtual void SelectItem(CBaseLibraryItem* pItem, bool bForceReload = false);
	virtual bool CanSelectItem(CBaseLibraryItem* pItem) const;

	CBaseLibrary* GetCurrentLibrary() const { return m_pLibrary; }

protected:
	enum EItemDataRole
	{
		ItemPointerRole = Qt::UserRole,
		GroupPathRole
	};

	virtual QTreeWidgetItem* InsertItemToTree(CBaseLibraryItem* pItem, QTreeWidgetItem* pParent);
	virtual void             DeleteItem(CBaseLibraryItem* pItem);
	virtual bool             SetItemName(CBaseLibraryItem* pItem, const string& groupName, const string& itemName);
	virtual bool             CanRemoveEmptyFolder() const { return false; }
	virtual void             OnAddItem() {}
	virtual void             OnCopy() = 0;
	virtual void             OnPaste() = 0;
	virtual void             OnSelectionChanged();

	virtual void OnAddLibrary();
	virtual void OnRemoveLibrary();
	void OnLoadLibrary();
	void OnSave();
	virtual void OnRemoveItem();
	virtual void OnRenameItem();
	virtual void OnClone();
	void OnCut();

	void OnEditorNotifyEvent(EEditorNotifyEvent event) override;
	void showEvent(QShowEvent* pEvent) override;
	void SyncLibraryCombo();

	QAction*     AddPageToolBarAction(const char* szIcon, const QString& text, const std::function<void()>& callback);
	QToolBar*    GetToolBar() const { return m_pToolBar; }
	QSplitter*   GetContentSplitter() const { return m_pContentSplitter; }
	QTreeWidget* GetTreeWidget() const { return m_pTreeWidget; }
	void         SetInitialTreeWidth(int width) { m_initialTreeWidth = width; }
	void         SetLayoutSettingsKey(const QString& key) { m_layoutSettingsKey = key; }
	bool         IsLayoutInitialized() const { return m_bInitialLayoutApplied; }
	CBaseLibraryItem* ItemFromTree(QTreeWidgetItem* pTreeItem) const;
	void DoesItemExist(const string& itemName, bool& exists) const;
	void DoesGroupExist(const string& groupName, bool& exists) const;
	string MakeValidName(const string& candidateName, const std::function<void(const string&, bool&)>& exists) const;

	using ItemsToTreeMap = std::map<CBaseLibraryItem*, QTreeWidgetItem*>;
	CBaseLibraryManager*        m_pItemManager { nullptr };
	_smart_ptr<CBaseLibrary>    m_pLibrary;
	_smart_ptr<CBaseLibraryItem> m_pCurrentItem;
	std::set<CBaseLibraryItem*> m_selectedItems;
	ItemsToTreeMap              m_itemsToTree;
	string                      m_selectedLib;
	string                      m_selectedGroup;
	bool                        m_bLibsLoaded { false };
	bool                        m_bIgnoreSelectionChange { false };

private:
	QTreeWidgetItem* CreateGroupItem(const string& name, const string& path, QTreeWidgetItem* pParent);

	QToolBar*    m_pToolBar { nullptr };
	QComboBox*   m_pLibraryCombo { nullptr };
	QSplitter*   m_pContentSplitter { nullptr };
	QTreeWidget* m_pTreeWidget { nullptr };
	QString      m_layoutSettingsKey;
	bool         m_bInitialLayoutApplied { false };
	int          m_initialTreeWidth { 200 };
};
