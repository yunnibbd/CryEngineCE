// Copyright 2017-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "HyperGraphEditorTree.h"
#include "IEditorImpl.h"

#include <CryGame/IGameFramework.h>
#include <CrySystem/Scaleform/IFlashUI.h>
#include <CryAISystem/IAgent.h>
#include <CryAISystem/IAIAction.h>
#include <CryAction/ICustomActions.h>
#include <CryFlowGraph/IFlowGraphModuleManager.h>

#include "HyperGraph/FlowGraph.h"
#include "HyperGraph/FlowGraphManager.h"
#include "HyperGraphEditorWnd.h"
#include "FlowGraphTreeBranchRenderer.h"

#include "Objects/EntityObject.h"
#include "Objects/PrefabObject.h"

#include <CryIcon.h>
#include <QPalette>
#include <QStyle>

// ---- Sorting Kludge - all this to sort alphabetically with folders first

struct SHGTCReloadItem
{
	string           name;
	int              image;
	QTreeWidgetItem* pParent;
	CHyperFlowGraph* pFlowGraph;

	SHGTCReloadItem(const string& name, int image, QTreeWidgetItem* pParent, CHyperFlowGraph* pFlowGraph)
		: name(name), image(image), pParent(pParent), pFlowGraph(pFlowGraph)
	{ }

	bool operator<(const SHGTCReloadItem& rhs) const
	{
		return stricmp(name.c_str(), rhs.name.c_str()) < 0;
	}

	QTreeWidgetItem* Add(CHyperGraphsTreeCtrl* pCtrl)
	{
		QTreeWidgetItem* pItem = pCtrl->InsertItem(name, image, pParent);
		pCtrl->SetItemData(pItem, pFlowGraph);
		return pItem;
	}

};
std::vector<SHGTCReloadItem> reloadItems;

void CHyperGraphsTreeCtrl::SortChildrenWithFoldersFirst(Item pParent)
{
	if (!pParent)
		return;

	QList<QTreeWidgetItem*> children = pParent->takeChildren();
	std::sort(children.begin(), children.end(), [](QTreeWidgetItem* pLeft, QTreeWidgetItem* pRight)
	{
		const bool leftIsFolder = pLeft->data(0, Qt::UserRole).value<quintptr>() == 0;
		const bool rightIsFolder = pRight->data(0, Qt::UserRole).value<quintptr>() == 0;
		if (leftIsFolder != rightIsFolder)
			return leftIsFolder;
		return QString::localeAwareCompare(pLeft->text(0), pRight->text(0)) < 0;
	});
	pParent->addChildren(children);
}

// ---- ~Sorting Kludge



CHyperGraphsTreeCtrl::CHyperGraphsTreeCtrl(QWidget* pParent)
	: QTreeWidget(pParent)
	, m_pCurrentGraph(nullptr)
	, m_bIgnoreReloads(false)
{
	setHeaderHidden(true);
	setSelectionMode(QAbstractItemView::ExtendedSelection);
	setContextMenuPolicy(Qt::CustomContextMenu);
	setRootIsDecorated(true);
	setItemsExpandable(true);
	setIndentation(20);
	setStyleSheet(QStringLiteral("QTreeWidget::item { min-height: 20px; }"));
	setUniformRowHeights(true);
	GetIEditorImpl()->GetFlowGraphManager()->AddListener(this);
}


CHyperGraphsTreeCtrl::~CHyperGraphsTreeCtrl()
{
	GetIEditorImpl()->GetFlowGraphManager()->RemoveListener(this);
}

void CHyperGraphsTreeCtrl::drawBranches(QPainter* pPainter, const QRect& rect, const QModelIndex& index) const
{
	QTreeWidget::drawBranches(pPainter, rect, index);
	FlowGraphTreeBranchRenderer::Draw(*this, pPainter, rect, index);
}


CHyperGraphsTreeCtrl::Item CHyperGraphsTreeCtrl::InsertItem(const string& text, int image, Item pParent)
{
	QTreeWidgetItem* pItem = pParent ? new QTreeWidgetItem(pParent) : new QTreeWidgetItem(this);
	pItem->setText(0, QString::fromUtf8(text.c_str()));
	SetItemImage(pItem, image);
	return pItem;
}

void CHyperGraphsTreeCtrl::SetItemData(Item pItem, CHyperGraph* pGraph)
{
	if (pItem)
	{
		pItem->setData(0, Qt::UserRole, QVariant::fromValue<quintptr>(reinterpret_cast<quintptr>(pGraph)));
		if (pGraph)
			m_graphItems[pGraph] = pItem;
	}
}

CHyperGraph* CHyperGraphsTreeCtrl::GetItemData(Item pItem) const
{
	return pItem ? reinterpret_cast<CHyperGraph*>(pItem->data(0, Qt::UserRole).value<quintptr>()) : nullptr;
}

void CHyperGraphsTreeCtrl::SetItemText(Item pItem, const string& text)
{
	if (pItem)
		pItem->setText(0, QString::fromUtf8(text.c_str()));
}

string CHyperGraphsTreeCtrl::GetItemText(Item pItem) const
{
	return pItem ? pItem->text(0).toUtf8().constData() : "";
}

void CHyperGraphsTreeCtrl::SetItemBold(Item pItem, bool bold)
{
	if (pItem)
	{
		QFont font = pItem->font(0);
		font.setBold(bold);
		pItem->setFont(0, font);
	}
}

void CHyperGraphsTreeCtrl::SetItemColor(Item pItem, const QColor& color)
{
	if (pItem)
		pItem->setForeground(0, color);
}

void CHyperGraphsTreeCtrl::SetItemImage(Item pItem, int image)
{
	if (!pItem)
		return;

	const bool hasError = image >= eFGI_ErrorOffset;
	const int baseImage = hasError ? image - eFGI_ErrorOffset : image;

	static const char* const icons[] =
	{
		"icons:ObjectTypes/node_flowgraph_entities.ico",
		"icons:ObjectTypes/node_flowgraph_ai.ico",
		"icons:ObjectTypes/node_flowgraph_ui.ico",
		"icons:ObjectTypes/node_flowgraph_N.ico",
		"icons:ObjectTypes/node_flowgraph_custom-actions.ico",
		"icons:ObjectTypes/node_flowgraph_fx.ico",
		"icons:ObjectTypes/node_flowgraph_fg.ico",
		"icons:ObjectTypes/node_flowgraph_folder.ico",
		"icons:ObjectTypes/node_flowgraph_question.ico",
	};

	if (hasError)
	{
		pItem->setIcon(0, style()->standardIcon(QStyle::SP_MessageBoxCritical));
	}
	else if (baseImage >= eFGI_Entity && baseImage <= eFGI_Disabled)
	{
		pItem->setIcon(0, CryIcon(icons[baseImage]));
	}
	else
	{
		pItem->setIcon(0, CryIcon("icons:ObjectTypes/node_flowgraph_question.ico"));
	}
}

bool CHyperGraphsTreeCtrl::ItemHasChildren(Item pItem) const
{
	return pItem && pItem->childCount() > 0;
}

CHyperGraphsTreeCtrl::Item CHyperGraphsTreeCtrl::GetNextSiblingItem(Item pItem) const
{
	if (!pItem)
		return nullptr;

	if (QTreeWidgetItem* pParent = pItem->parent())
	{
		const int index = pParent->indexOfChild(pItem) + 1;
		return index < pParent->childCount() ? pParent->child(index) : nullptr;
	}

	const int index = indexOfTopLevelItem(pItem) + 1;
	return index < topLevelItemCount() ? topLevelItem(index) : nullptr;
}

CHyperGraphsTreeCtrl::Item CHyperGraphsTreeCtrl::GetChildItem(Item pItem) const
{
	return pItem && pItem->childCount() > 0 ? pItem->child(0) : nullptr;
}

CHyperGraphsTreeCtrl::Item CHyperGraphsTreeCtrl::GetParentItem(Item pItem) const
{
	return pItem ? pItem->parent() : nullptr;
}

bool CHyperGraphsTreeCtrl::DeleteItem(Item pItem)
{
	if (!pItem)
		return false;
	if (CHyperGraph* pGraph = GetItemData(pItem))
		m_graphItems.erase(pGraph);

	if (QTreeWidgetItem* pParent = pItem->parent())
		pParent->takeChild(pParent->indexOfChild(pItem));
	else
		takeTopLevelItem(indexOfTopLevelItem(pItem));
	delete pItem;
	return true;
}

void CHyperGraphsTreeCtrl::DeleteAllItems()
{
	m_graphItems.clear();
	clear();
}

void CHyperGraphsTreeCtrl::EnsureVisible(Item pItem)
{
	if (pItem)
		scrollToItem(pItem);
}

void CHyperGraphsTreeCtrl::SelectItem(Item pItem)
{
	if (!pItem)
		return;

	clearSelection();
	pItem->setSelected(true);
	setCurrentItem(pItem);
}

void CHyperGraphsTreeCtrl::EnableMultiSelect(bool enabled)
{
	setSelectionMode(enabled ? QAbstractItemView::ExtendedSelection : QAbstractItemView::SingleSelection);
}

void CHyperGraphsTreeCtrl::SetRedraw(bool enabled)
{
	setUpdatesEnabled(enabled);
}

void CHyperGraphsTreeCtrl::Invalidate()
{
	viewport()->update();
}

CHyperGraphsTreeCtrl::Item CHyperGraphsTreeCtrl::ItemAtGlobalPosition(const QPoint& globalPosition) const
{
	return itemAt(viewport()->mapFromGlobal(globalPosition));
}


void CHyperGraphsTreeCtrl::GetSelectedItems(TDTreeItems& rchSelectedTreeItems)
{
	for (QTreeWidgetItem* pItem : selectedItems())
		rchSelectedTreeItems.push_back(pItem);
}


void CHyperGraphsTreeCtrl::SetCurrentGraph(CHyperGraph* pCurrentGraph)
{
	if (pCurrentGraph == m_pCurrentGraph)
		return;

	m_pCurrentGraph = pCurrentGraph;
	if (pCurrentGraph)
	{
		if (Item pItem = GetGraphItem(pCurrentGraph))
		{
			EnsureVisible(pItem);
			SelectItem(pItem);
		}
	}
}


CHyperGraphsTreeCtrl::Item CHyperGraphsTreeCtrl::GetGraphItem(CHyperGraph* pGraph) const
{
	auto it = m_graphItems.find(pGraph);
	return it != m_graphItems.end() ? it->second : nullptr;
}


void CHyperGraphsTreeCtrl::UpdateGraphLabel(CHyperGraph* pGraph)
{
	if (pGraph && !m_bIgnoreReloads)
	{
		Item pItem = GetGraphItem(pGraph);

		string label(pGraph->GetName());

		// graph with modifications?
		const bool bIsModified = pGraph->IsModified();
		SetItemText(pItem, bIsModified ? label.append("*") : label);
		SetItemBold(pItem, bIsModified);

		// enabled/disabled + error icon
		if (pGraph->IsFlowGraph())
		{
			CHyperFlowGraph* pFlowGraph = static_cast<CHyperFlowGraph*>(pGraph);
			const bool bIsDisabled = !pFlowGraph->IsEnabled();
			const bool bHasError = pFlowGraph->HasError();

			SetItemColor(pItem, bIsDisabled ? QColor(135, 135, 135) : palette().color(QPalette::Text));

			int img = bIsDisabled ? eFGI_Disabled : pFlowGraph->GetIFlowGraph()->GetType();
			if (bHasError)
				img += eFGI_ErrorOffset;
			SetItemImage(pItem, img);
		}
	}
}


void CHyperGraphsTreeCtrl::GetTypeDataForGraph(CHyperGraph* pGraph, EFlowGraphImage& outType, Item& outTopLevelFolder)
{
	outType = eFGI_ErrorOffset;
	outTopLevelFolder = nullptr;
	if (static_cast<CHyperGraph*>(pGraph)->IsFlowGraph())
	{
		CHyperFlowGraph* pFlowGraph = static_cast<CHyperFlowGraph*>(pGraph);
		IFlowGraph::EFlowGraphType type = pFlowGraph->GetIFlowGraph()->GetType();

		outType = static_cast<EFlowGraphImage>(type);
		if (type == IFlowGraph::eFGT_Default)
		{
			if (CEntityObject* pEntity = pFlowGraph->GetEntity())
			{
				outType = eFGI_Entity;
				if (pEntity->GetGroup() && pEntity->GetPrefab())
				{
					outType = eFGI_Folder;
				}
			}
			else
			{
				outType = eFGI_File;
			}
		}

		outTopLevelFolder = m_topLevelFolders[outType].item;
		if (outType == eFGI_Module)
		{
			bool bIsGlobal = true;
			if (IFlowGraphModule* pModule = gEnv->pFlowSystem->GetIModuleManager()->GetModule(pFlowGraph->GetName()))
			{
				bIsGlobal = (pModule->GetType() == IFlowGraphModule::eT_Global);
			}
			outTopLevelFolder = m_topLevelFolders[eFGI_Module].subFolders[(bIsGlobal ? "Global" : "Level")];
		}
	}
}


void CHyperGraphsTreeCtrl::OnHyperGraphManagerEvent(EHyperGraphEvent event, IHyperGraph* pGraph, IHyperNode* pNode)
{
	if (m_bIgnoreReloads)
		return;

	switch (event)
	{
	case EHG_GRAPH_OWNER_CHANGE: // graph's type was set, or the entity, or the group name. In either case, the graph is moving folder
		if (static_cast<CHyperGraph*>(pGraph)->IsFlowGraph())
		{
			CHyperFlowGraph* pFlowGraph = static_cast<CHyperFlowGraph*>(pGraph);
			bool bIsCurrentlyInView = (m_pCurrentGraph == pFlowGraph);

			// delete current entry & check for empty folders to remove
			Item pOldItem = GetGraphItem(pFlowGraph);
			Item pParentItem = GetParentItem(pOldItem);
			DeleteItem(pOldItem);
			DeleteEmptyParentFolders(pParentItem);

			// add new item
			AddGraphToTree(pFlowGraph, false);

			// re-select and expand the new item
			if (bIsCurrentlyInView)
			{
				CHyperFlowGraph* pFlowGraph = static_cast<CHyperFlowGraph*>(pGraph);
				if (Item pItem = GetGraphItem(pFlowGraph))
				{
					EnsureVisible(pItem);
					SelectItem(pItem);
				}
			}
		}
		break;
	case EHG_GRAPH_ADDED:
		{
			if (static_cast<CHyperGraph*>(pGraph)->IsFlowGraph())
			{
				CHyperFlowGraph* pFlowGraph = static_cast<CHyperFlowGraph*>(pGraph);
				AddGraphToTree(pFlowGraph, false);
			}
		}
		break;
	case EHG_GRAPH_MODIFIED:
		UpdateGraphLabel((CHyperGraph*)pGraph); // visually mark the graph as having changes
		break;
	//case EHG_GRAPH_REMOVED: the main dialog handles this event and calls DeleteGraphItem
	}


}


void CHyperGraphsTreeCtrl::RenameGraphItem(Item pGraphItem, const string& newName)
{
	if (pGraphItem)
	{
		// rename the entry for this graph and sort the containing folder alphabetically
		SetItemText(pGraphItem, newName);
		Item pParent = GetParentItem(pGraphItem);
		if (pParent)
		{
			SortChildrenWithFoldersFirst(pParent);
		}
	}
}


void CHyperGraphsTreeCtrl::RenameFolder(Item pFolderItem, const string& newName)
{
	// assume it's not a top level folder. The option shouldn't show in the UI to allow that.

	SetItemText(pFolderItem, newName);
	Item pParentItem = GetParentItem(pFolderItem);
	SortChildrenWithFoldersFirst(pParentItem);

	Item pChildItem = GetChildItem(pFolderItem);
	while (pChildItem)
	{
		CHyperGraph* pGraph = GetItemData(pChildItem);
		if (pGraph)
		{
			if (pGraph->IsFlowGraph())
			{
				CHyperFlowGraph* pFlowGraph = static_cast<CHyperFlowGraph*>(pGraph);
				pFlowGraph->SetGroupName(newName.c_str());
			}
		}
		pChildItem = GetNextSiblingItem(pChildItem);
	}
}


void CHyperGraphsTreeCtrl::RenameFolderByName(Item pParentItem, const string& folderName, const string& newName)
{
	Item pItem = GetChildItem(pParentItem);
	while (pItem && !GetItemData(pItem)) // folders are first. search only that
	{
		if (stricmp(folderName.c_str(), GetItemText(pItem).c_str()) == 0)
		{
			RenameFolder(pItem, newName);
			return;
		}
		pItem = GetNextSiblingItem(pItem);
	}
}


void CHyperGraphsTreeCtrl::RenameParentFolder(Item pChildItem, const string& newName)
{
	RenameFolder(GetParentItem(pChildItem), newName);
}


bool CHyperGraphsTreeCtrl::DeleteGraphItem(CHyperGraph* pGraph)
{
	if (pGraph == nullptr)
		return false;

	Item pItem = GetGraphItem(pGraph);
	if (pItem)
	{
		Item pParent = GetParentItem(pItem);
		if (DeleteItem(pItem))
		{
			DeleteEmptyParentFolders(pParent);
			return true;
		}
	}

	return false;
}


void CHyperGraphsTreeCtrl::PrepareLevelUnload()
{
	m_bIgnoreReloads = true;
	// TODO: explicitly delete level graphs?
}


void CHyperGraphsTreeCtrl::AddGraphItemToTree(bool isRebuild, const string& graphName, CHyperFlowGraph* pFlowGraph, EFlowGraphImage eType, Item pParentFolder)
{
	Item pTopLevelFolder = m_topLevelFolders[eType].item;

	Item pDefaultParentFolder = pParentFolder ? pParentFolder : pTopLevelFolder;
	Item pGroup = pDefaultParentFolder;
	bool bCreatedNewFolder = false;
	if (!pFlowGraph->GetGroupName().empty())
	{
		const string& groupName = pFlowGraph->GetGroupName();
		// if there is an actual group, check if it was already created when adding other item or if we do it now
		// limitation: group map is per the top level folder only, but at the moment nested hierarchies are unlikely
		pGroup = stl::find_in_map(m_topLevelFolders[eType].subFolders, groupName, nullptr);
		if (!pGroup)
		{
			pGroup = InsertItem(groupName, eFGI_Folder, pDefaultParentFolder);
			SetItemData(pGroup, nullptr);
			m_topLevelFolders[eType].subFolders[groupName] = pGroup;
			bCreatedNewFolder = true;
		}
	}

	if (pFlowGraph->HasError())
	{
		// propagate error icon up the folder hierarchy
		Item pParentItem = pGroup;
		do {
			SetItemImage(pParentItem, eFGI_Folder + eFGI_ErrorOffset);
		} while (pParentItem = GetParentItem(pParentItem));
		SetItemImage(pTopLevelFolder, eType + eFGI_ErrorOffset);
	}

	// set icon for this item
	int img = pFlowGraph->IsEnabled() ? (eType + (pFlowGraph->HasError() ? eFGI_ErrorOffset : 0)) : eFGI_Disabled;
	SHGTCReloadItem item = SHGTCReloadItem(graphName, img, pGroup, pFlowGraph);
	if (isRebuild)
	{
		// queue it for bulk insertion (done later so that all folders are inserted first)
		reloadItems.push_back(item);
	}
	else
	{
		item.Add(this);
		SortChildrenWithFoldersFirst(pGroup);
		if (bCreatedNewFolder)
		{
			SortChildrenWithFoldersFirst(pDefaultParentFolder);
		}
	}
	
}


void CHyperGraphsTreeCtrl::AddGraphToTree(CHyperFlowGraph* pFlowGraph, bool isRebuild)
{
	CEntityObject* pEntity = pFlowGraph->GetEntity();
	IFlowGraph::EFlowGraphType type = pFlowGraph->GetIFlowGraph()->GetType();

	if (type == IFlowGraph::eFGT_Default && pEntity)
	{
		if (pEntity->GetGroup())
		{
			CGroup* pObjGroup = (CGroup*)pEntity->GetGroup();
			if (!pObjGroup)
				return;

			if (CPrefabObject* pPrefab = (CPrefabObject*)pEntity->GetPrefab())
			{
				if (pObjGroup->IsOpen())
				{
					const string prefabInstanceName = pPrefab->GetName().c_str();
					Item pGroup = stl::find_in_map(m_topLevelFolders[eFGI_Folder].subFolders, prefabInstanceName, nullptr);
					if (!pGroup)
					{
						pGroup = InsertItem(prefabInstanceName, eFGI_Folder, m_topLevelFolders[eFGI_Folder].item);
						m_topLevelFolders[eFGI_Folder].subFolders[prefabInstanceName] = pGroup;
						SortChildrenWithFoldersFirst(m_topLevelFolders[eFGI_Folder].item);
					}
					AddGraphItemToTree(isRebuild, pEntity->GetName().GetString(), pFlowGraph, eFGI_Folder, pGroup);
				}
			}
			else // entity inside a group
			{
				string name;
				name.Format("[%s] %s", pObjGroup->GetName(), pEntity->GetName());
				AddGraphItemToTree(isRebuild, name, pFlowGraph, eFGI_Entity);
			}
		}
		else // normal entity
		{
			AddGraphItemToTree(isRebuild, pEntity->GetName().GetString(), pFlowGraph, eFGI_Entity);
		}
	}
	else if (type == IFlowGraph::eFGT_AIAction)
	{
		IAIAction* pAIAction = pFlowGraph->GetAIAction();
		if (!pAIAction || pAIAction->GetUserEntity() || pAIAction->GetObjectEntity())
			return;
		AddGraphItemToTree(isRebuild, pAIAction->GetName(), pFlowGraph, eFGI_AIAction);
	}
	else if (type == IFlowGraph::eFGT_UIAction)
	{
		IUIAction* pUIAction = pFlowGraph->GetUIAction();
		assert(pUIAction);
		if (!pUIAction) return;
		AddGraphItemToTree(isRebuild, pUIAction->GetName(), pFlowGraph, eFGI_UIAction);
	}
	else if (type == IFlowGraph::eFGT_CustomAction)
	{
		ICustomAction* pCustomAction = pFlowGraph->GetCustomAction();
		if (!pCustomAction || pCustomAction->GetObjectEntity())
			return;
		AddGraphItemToTree(isRebuild, pCustomAction->GetCustomActionGraphName(), pFlowGraph, eFGI_CustomAction);
	}
	else if (type == IFlowGraph::eFGT_Module)
	{
		if (IFlowGraphModule* pModule = gEnv->pFlowSystem->GetIModuleManager()->GetModule(pFlowGraph->GetName()))
		{
			IFlowGraphModule::EType moduleType = pModule->GetType();
			const bool bGlobal = (moduleType == IFlowGraphModule::eT_Global);
			AddGraphItemToTree(isRebuild, pFlowGraph->GetName(), pFlowGraph, eFGI_Module,
				bGlobal ? m_topLevelFolders[eFGI_Module].subFolders["Global"] : m_topLevelFolders[eFGI_Module].subFolders["Level"]);
		}
	}
	else if (type == IFlowGraph::eFGT_MaterialFx)
	{
		AddGraphItemToTree(isRebuild, pFlowGraph->GetName(), pFlowGraph, eFGI_MaterialFx);
	}
	else
	{
		AddGraphItemToTree(isRebuild, pFlowGraph->GetName(), pFlowGraph, eFGI_File);
	}
}


void CHyperGraphsTreeCtrl::FullReload()
{
	if (m_bIgnoreReloads)
		return;

	CRY_PROFILE_FUNCTION(PROFILE_LOADING_ONLY);

	SetRedraw(FALSE);

	// nuke existing tree
	DeleteAllItems();

	// create top level folders - inserted in the tree in order
	if (GetISystem()->GetAISystem())
	{
		m_topLevelFolders[eFGI_AIAction] = STreeFolder(this, "AI Actions", eFGI_AIAction);
	}
	if (gEnv->pFlashUI)
	{
		m_topLevelFolders[eFGI_UIAction] = STreeFolder(this, "UI Actions", eFGI_UIAction);
	}
	if (gEnv->pGameFramework->GetICustomActionManager())
	{
		m_topLevelFolders[eFGI_CustomAction] = STreeFolder(this, "Custom Actions", eFGI_CustomAction);
	}
	m_topLevelFolders[eFGI_MaterialFx] = STreeFolder(this, "Material FX", eFGI_MaterialFx);
	m_topLevelFolders[eFGI_Module] = STreeFolder(this, "FG Modules", eFGI_Module);
	m_topLevelFolders[eFGI_Entity] = STreeFolder(this, "Entities", eFGI_Entity);
	m_topLevelFolders[eFGI_Folder] = STreeFolder(this, "Prefabs", eFGI_Folder);
	m_topLevelFolders[eFGI_File] = STreeFolder(this, "Files", eFGI_File);

	Item pModules = m_topLevelFolders[eFGI_Module].item;
	m_topLevelFolders[eFGI_Module].subFolders["Global"] = InsertItem("Global", eFGI_Folder, pModules);
	m_topLevelFolders[eFGI_Module].subFolders["Level"] = InsertItem("Level", eFGI_Folder, pModules);

	// populate
	CFlowGraphManager* const pMgr = GetIEditorImpl()->GetFlowGraphManager();
	CHyperFlowGraph* pFlowGraph = nullptr;
	size_t numFGraphs = pMgr->GetFlowGraphCount();
	for (size_t i = 0; i < numFGraphs; ++i)
	{
		pFlowGraph = pMgr->GetFlowGraph(i);
		AddGraphToTree(pFlowGraph, true);
	}

	// sort all the items and add them to the tree in this order, after the folders were already inserted
	std::sort(reloadItems.begin(), reloadItems.end());
	for (size_t i = 0; i < reloadItems.size(); ++i)
	{
		Item pItem = reloadItems[i].Add(this);
		if (m_pCurrentGraph && (m_pCurrentGraph == reloadItems[i].pFlowGraph))
		{
			SelectItem(pItem);
		}
	}
	reloadItems.clear();

	SetRedraw(TRUE);
}


void CHyperGraphsTreeCtrl::DeleteEmptyParentFolders(Item pFirstParent)
{
	Item pParent = pFirstParent;
	while (pParent && !ItemHasChildren(pParent)) // parent is an empty folder
	{
		if (GetParentItem(pParent) && GetParentItem(pParent) != m_topLevelFolders[eFGI_Module].item) // parent is not a top level folder
		{
			Item pNextParent = GetParentItem(pParent);
			const string folderName = GetItemText(pParent);
			for (STreeFolder topFolder : m_topLevelFolders)
			{
				topFolder.subFolders.erase(folderName);
			}
			DeleteItem(pParent);

			pParent = pNextParent;
		}
		else // reached top level. we're done
			return;
	}
}
