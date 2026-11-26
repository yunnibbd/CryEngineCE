// Copyright 2017-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include "HyperGraph/HyperGraph.h"

#include <QColor>
#include <QPoint>
#include <QTreeWidget>

class CEntityObject;
class CPrefabObject;
class CHyperFlowGraph;

/*
 * Panel with the list of available Graphs
 *
 * There is a fixed structure with folders for the different graph types (Modules, Entity Graphs, and so on).
 * Currently all graphs are FlowGraphs and in fact it's only possible to check the graph type of a FG as HG doesn't have it.
 * Therefore, although this is meant to be a generic panel, it's quite specialized for FG.
 *
 * The Tree is responsible for showing all currently available graphs and their state (has modified changes? is disabled? has an error?)
 * The tree should also update when graphs are added, renamed or removed or change type such as when an entity is converted to a prefab.
 * Selecting a graph on the tree should select it for the all dialog - this is in HyperGraphEditorWnd.cpp
 * Right-clicking on one item (folder or graph) should present a context menu with options. - this is also in HyperGraphEditorWnd.cpp,
 *   although it should be refactored to belong here. CHyperGraphDialog::CreateContextMenu/ProcessMenu
 * The tree allows multiple item selection for bulk operations such as deleting or disabling. This is currently making everything complicated :)
 * 
 * Status: The Tree Ctrl was heavily reviewed in June 2017. The context menu still needs to be reviewed.
 * There should be support for drag and drop to move items between folders and in-place renaming without all the modal dialogs.
 * The ability to pin graphs or to have a tabbed system with open graphs is to be considered. A search for graph name would also be useful.
 * -- Ines 2017
 */

class CHyperGraphsTreeCtrl : public QTreeWidget, private IHyperGraphManagerListener
{
private:
	// Important: keep in sync with the order of IFlowGraph::EFlowGraphType
	enum EFlowGraphImage
	{
		eFGI_Entity = 0,
		eFGI_AIAction,
		eFGI_ReservedLegacyType,
		eFGI_Module,
		eFGI_CustomAction,
		eFGI_MaterialFx,
		eFGI_File,
		eFGI_Folder,
		eFGI_Disabled,
		eFGI_ErrorOffset,
	};

public:
	using Item = QTreeWidgetItem*;
	using TDTreeItems = std::vector<Item>;

	explicit CHyperGraphsTreeCtrl(QWidget* pParent = nullptr);
	~CHyperGraphsTreeCtrl();

	void         PrepareLevelUnload();
	void         SetIgnoreReloads(bool bIgnore) { m_bIgnoreReloads = bIgnore; }

	void         GetSelectedItems(TDTreeItems& rchSelectedTreeItems);
	void         SetCurrentGraph(CHyperGraph* pGraph);
	void         GetTypeDataForGraph(CHyperGraph* pGraph, EFlowGraphImage& outType, Item& outTopLevelFolder);
	Item         GetGraphItem(CHyperGraph* pGraph) const;

	void         UpdateGraphLabel(CHyperGraph* pGraph);

	void         RenameFolder(Item pFolderItem, const string& newName);
	void         RenameFolderByName(Item pParentItem, const string& folderName, const string& newName);
	void         RenameParentFolder(Item pChildItem, const string& newName);

	void         AddGraphToTree(CHyperFlowGraph* pFlowGraph, bool isRebuild);
	void         RenameGraphItem(Item pGraphItem, const string& newName);
	bool         DeleteGraphItem(CHyperGraph* pGraph);

	void         FullReload();

	Item InsertItem(const string& text, int image, Item pParent = nullptr);
	void SetItemData(Item pItem, CHyperGraph* pGraph);
	CHyperGraph* GetItemData(Item pItem) const;
	void SetItemText(Item pItem, const string& text);
	string GetItemText(Item pItem) const;
	void SetItemBold(Item pItem, bool bold);
	void SetItemColor(Item pItem, const QColor& color);
	void SetItemImage(Item pItem, int image);
	bool ItemHasChildren(Item pItem) const;
	Item GetNextSiblingItem(Item pItem) const;
	Item GetChildItem(Item pItem) const;
	Item GetParentItem(Item pItem) const;
	bool DeleteItem(Item pItem);
	void DeleteAllItems();
	void EnsureVisible(Item pItem);
	void SelectItem(Item pItem);
	void EnableMultiSelect(bool enabled);
	void SetRedraw(bool enabled);
	void Invalidate();
	Item ItemAtGlobalPosition(const QPoint& globalPosition) const;

protected:
	void drawBranches(QPainter* pPainter, const QRect& rect, const QModelIndex& index) const override;

private:
	virtual void OnHyperGraphManagerEvent(EHyperGraphEvent event, IHyperGraph* pGraph, IHyperNode* pNode);

	void         SortChildrenWithFoldersFirst(Item pParent);

	void         AddGraphItemToTree(bool isRebuild, const string& graphName, CHyperFlowGraph* pFlowGraph, EFlowGraphImage eType, Item pParentFolder = nullptr);
	void         DeleteEmptyParentFolders(Item pFirstParent);



	CHyperGraph* m_pCurrentGraph;
	bool         m_bIgnoreReloads;
	struct STreeFolder
	{
		Item item;
		string name;
		EFlowGraphImage folderID;
		std::map<string, Item, stl::less_stricmp<string>> subFolders;

		STreeFolder()
			: item(nullptr)
			, name("")
			, folderID(eFGI_Disabled)
		{}
		STreeFolder(CHyperGraphsTreeCtrl* pTreeCtrl, const char* name, EFlowGraphImage folderID)
			: name(name), folderID(folderID)
		{
			item = pTreeCtrl->InsertItem(name, folderID);
		}
		~STreeFolder()
		{
			subFolders.clear();
		}
	};
	std::array<STreeFolder, 8> m_topLevelFolders;
	std::unordered_map<CHyperGraph*, Item> m_graphItems;
};
