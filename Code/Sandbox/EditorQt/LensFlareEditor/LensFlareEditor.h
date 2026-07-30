// Copyright 2012-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include "ILensFlareListener.h"
#include "LensFlareItemTree.h"
#include "LensFlareUtil.h"
#include "QtLibraryDialog.h"

#include <QtViewPane.h>

class CLensFlareAtomicList;
class CLensFlareElementTree;
class CLensFlareItem;
class CLensFlareLibrary;
class CLensFlareLightEntityTree;
class CLensFlareView;
class QSplitter;
class QVarBlockPropertyTree;

class CLensFlareEditor final : public CQtLibraryDialog, public IPane, public ILensFlareChangeElementListener
{
public:
	explicit CLensFlareEditor(QWidget* pParent = nullptr);
	~CLensFlareEditor() override;

	QWidget* GetWidget() override { return this; }
	const char* GetPaneTitle() const override { return s_pLensFlareEditorClassName; }
	QRect GetPaneRect() override { return QRect(0, 0, 1100, 700); }
	IViewPaneClass::EDockingDirection GetDockingDirection() const override { return IViewPaneClass::DOCK_FLOAT; }

	CLensFlareItem* GetSelectedLensFlareItem() const;
	CLensFlareItem* GetLensFlareItem(QTreeWidgetItem* pItem) const;
	bool GetSelectedLensFlareName(string& outName) const;
	void UpdateLensFlareItem(CLensFlareItem* pLensFlareItem);
	void ResetElementTreeControl();

	CLensFlareLibrary* GetCurrentLibrary() const;
	bool IsExistTreeItem(const string& name, bool exclusiveSelectedItem = false);
	void RenameLensFlareItem(CLensFlareItem* pItem, const string& newGroupName, const string& newShortName);
	IOpticsElementBasePtr FindOptics(const string& itemPath, const string& opticsPath);

	CLensFlareElementTree* GetLensFlareElementTree() { return m_pLensFlareElementTree; }
	CLensFlareView* GetLensFlareView() const { return m_pLensFlareView; }
	CLensFlareItemTree* GetLensFlareItemTree() const { return static_cast<CLensFlareItemTree*>(GetTreeWidget()); }

	void RemovePropertyItems();
	bool IsPointInLensFlareElementTree(const QPoint& screenPos) const;
	bool IsPointInLensFlareItemTree(const QPoint& screenPos) const;
	void UpdateLensOpticsNames(const string& oldFullName, const string& newFullName);
	bool GetNameFromTreeItem(QTreeWidgetItem* pItem, string& outName) const;
	void SelectItemInLensFlareElementTreeByName(const string& name);
	void ReloadItems() override;
	void RegisterLensFlareItemChangeListener(ILensFlareChangeItemListener* pListener);
	void UnregisterLensFlareItemChangeListener(ILensFlareChangeItemListener* pListener);
	bool SelectItemByName(const string& itemName);

	static CLensFlareEditor* GetLensFlareEditor() { return s_pLensFlareEditor; }
	bool GetFullSelectedFlareItemName(string& outFullName) const;
	void SelectLensFlareItem(const string& fullItemName);
	void Paste(XmlNodeRef node);
	XmlNodeRef CreateXML(const char* type) const;
	static const char* s_pLensFlareEditorClassName;
	void AddNewItemByAtomicOptics(EFlareType flareType);
	void SelectFlareFromCurrentSelection() { OnGetFlareFromSelection(); }

protected:
	void OnSelectionChanged() override;
	void OnCopy() override;
	void OnPaste() override;
	void OnAddItem() override;
	void OnRemoveItem() override;
	void OnRenameItem() override;
	void OnClone() override { OnCopy(); OnPaste(); }
	void OnLensFlareChangeElement(CLensFlareElement* pLensFlareElement) override;

private:
	static CLensFlareEditor* s_pLensFlareEditor;

	void BuildUi();
	void OnCut();
	void UpdateClipboard(const char* type) const;
	bool GetClipboardDataList(std::vector<LensFlareUtil::SClipboardData>& outList, string& outGroupName) const;
	void OnAssignFlareToLightEntities();
	void OnSelectAssignedObjects();
	void OnGetFlareFromSelection();
	void OnCopyNameToClipboard();
	void ShowItemContextMenu(const QPoint& position);
	void SelectLensFlareItem(QTreeWidgetItem* pItem, QTreeWidgetItem* pPreviousItem);
	QTreeWidgetItem* FindLensFlareItemByFullName(const string& fullName) const;
	void ChangeGroupName(QTreeWidgetItem* pItem, const string& newGroupName);
	CLensFlareItem* AddNewLensFlareItem(const string& groupName, const string& shortName);
	QTreeWidgetItem* GetTreeLensFlareItem(CLensFlareItem* pItem) const;
	void ExpandTreeCtrl();
	void StartEditItem(QTreeWidgetItem* pItem);
	bool GetFullLensFlareItemName(QTreeWidgetItem* pItem, string& outFullName) const;
	void ResetLensFlareItems();
	void GetAllLensFlareItems(std::vector<QTreeWidgetItem*>& outItemList) const;
	void GetLensFlareItemsUnderSpecificItem(QTreeWidgetItem* pItem, std::vector<QTreeWidgetItem*>& outItemList) const;
	void OnUpdateProperties(IVariable* pVariable);

	enum ESelectedItemStatus
	{
		eSIS_Unselected,
		eSIS_Group,
		eSIS_Flare
	};
	ESelectedItemStatus GetSelectedItemStatus() const;

	CLensFlareView* m_pLensFlareView = nullptr;
	CLensFlareAtomicList* m_pLensFlareAtomicList = nullptr;
	CLensFlareElementTree* m_pLensFlareElementTree = nullptr;
	QVarBlockPropertyTree* m_pPropertiesTree = nullptr;
	CLensFlareLightEntityTree* m_pLensFlareLightEntityTree = nullptr;
	QSplitter* m_pWorkspaceSplitter = nullptr;
	QSplitter* m_pCenterSplitter = nullptr;
	QSplitter* m_pCenterBottomSplitter = nullptr;
	QSplitter* m_pRightSplitter = nullptr;
	std::vector<ILensFlareChangeItemListener*> m_LensFlareChangeItemListenerList;
	std::vector<QTreeWidgetItem*> m_AllLensFlareTreeItems;
};
