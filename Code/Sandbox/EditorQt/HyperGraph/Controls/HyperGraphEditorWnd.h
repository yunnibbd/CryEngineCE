// Copyright 2005-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include "SandboxAPI.h"
#include <EditorFramework/Editor.h>

#include "HyperGraphView.h"
#include "HyperGraphEditorTree.h"
#include "HyperGraphEditorNodeList.h"
#include "BreakPointsCtrl.h"
#include <vector>


class CEntityObject;
class CHyperFlowGraph;
class CFlowGraphSearchResultsCtrl;
class CFlowGraphSearchCtrl;
class CHyperGraphDialog;
class CHGSelNodeInfoPanel;
class CHGGraphPropsPanel;
class CFlowGraphTokensCtrl;
class CHyperGraphsTreeCtrl;
class CHyperGraphComponentsReportCtrl;
class CBaseObject;
class CFlowGraphPanel;
class QPoint;
class QAction;
class QMenu;
class QCollapsibleFrame;
class QLabel;
class QSplitter;
class QVarBlockPropertyTree;
class QVBoxLayout;
struct CObjectEvent;


//////////////////////////////////////////////////////////////////////////
//! Main Editor Window for HyperGraph. Holds all the other panels such as the graph view, tree list, breakpoints panel, etc.
class SANDBOX_API CHyperGraphDialog : public CDockableEditor, private IEditorNotifyListener, private IHyperGraphManagerListener
{
	Q_OBJECT
public:
	explicit CHyperGraphDialog(QWidget* pParent = nullptr);
	~CHyperGraphDialog() override;

	const char* GetEditorName() const override { return "Flow Graph"; }
	QRect       GetPaneRect() override { return QRect(0, 0, 1200, 800); }

	//! Get the viewport that displays the graph nodes and edges.
	CHyperGraphView*      GetGraphView() { return &m_view; }
	//! Get the panel with the tree list of the available graphs.
	CHyperGraphsTreeCtrl* GetGraphsTreeCtrl() { return &m_graphsTreeCtrl; }
	//! Get the panel with the input and options for searching.
	CFlowGraphSearchCtrl* GetSearchControl() const { return m_pSearchOptionsView; }

	//! Update all the tool panels with a new graph (or null to clear them)
	void                  SetGraph(CHyperGraph* pGraph);
	//! Get the currently displayed graph. Can be null.
	CHyperGraph*          GetGraph() const;

	//! Force show/hide the search results list.
	void                  ShowResultsPane(bool bShow = true, bool bFocus = true);
	//! Open the dialog for editing the current graph's tokens.
	void                  OpenGraphTokenEditor() { OnEditGraphTokens(); }

	//! Called when the selection (nodes and edges) in the view has changed. Updates the selected node information panels.
	void                  OnViewSelectionChange();
	//! Sets the FG window and its subcomponents to respond or not to object and graph events, effectively (un)freezing the UI. bRefresh to true will reload the UI on unfreeze.
	void                  SetIgnoreEvents(bool bIgnore, bool bRefresh);
	//! Update the Graph Properties and Tokens Panels. Send notification that a graph property was modified.
	void                  UpdateGraphProperties(CHyperGraph* pGraph);
	void                  ReloadBreakpoints() { if (m_pBreakpointsTreeCtrl) m_pBreakpointsTreeCtrl->FillBreakpoints(); }
	void                  ClearBreakpoints() { if (m_pBreakpointsTreeCtrl) m_pBreakpointsTreeCtrl->clear(); }
	void                  ReloadGraphTreeList() { m_graphsTreeCtrl.FullReload(); }
	void                  ReloadComponents() { if (m_pComponentsReportCtrl) m_pComponentsReportCtrl->Reload(); }

	void                  CreateNodeFromList(const string& nodeClass, const QPoint& globalPosition);
	void                  ShowBreakpointItem(const SBreakpointItem& breakpointItem);

	using TreeItem = CHyperGraphsTreeCtrl::Item;
	using TDTreeItems = CHyperGraphsTreeCtrl::TDTreeItems;

	enum EContextMenuID
	{
		ID_GRAPHS_CHANGE_FOLDER = 1,
		ID_GRAPHS_SELECT_ENTITY,
		ID_GRAPHS_SAVE_GRAPH,
		ID_GRAPHS_DISCARD_GRAPH,
		ID_GRAPHS_REMOVE_GRAPH,
		ID_GRAPHS_IMPORT,
		ID_GRAPHS_EXPORT,
		ID_GRAPHS_EXPORTSELECTION,
		ID_GRAPHS_ENABLE,
		ID_GRAPHS_ENABLE_ALL,
		ID_GRAPHS_DISABLE_ALL,
		ID_GRAPHS_RENAME_FOLDER,
		ID_GRAPHS_RENAME_GRAPH,
		ID_GRAPHS_NEW_GLOBAL_MODULE,
		ID_GRAPHS_NEW_LEVEL_MODULE,
		ID_GRAPHS_ENABLE_DEBUGGING,
		ID_GRAPHS_DISABLE_DEBUGGING,
		ID_GRAPHS_RELOAD,
	};

protected:
	void OnFileNew();
	void OnFileSaveAllExternal();
	void OnFileNewAction();
	void OnFileNewUIAction();
	void OnFileNewCustomAction();
	void OnFileNewMatFXGraph();
	void OnFileNewGlobalFGModule();
	void OnFileNewLevelFGModule();
	void OnFileImport();
	void OnFileExport();
	void OnEditGraphTokens();
	void OnEditModuleInputsOutputs();
	void OnGraphsRightClick();
	void OnGraphsDblClick();
	void OnGraphsSelChanged();
	void OnPlay();
	void OnStop();
	void OnToggleDebug();
	void OnEraseDebug();
	void OnPause();
	void OnStep();
	bool OnFind() override;
	void OnComponentsViewToggle(uint32 flag);
	void OnDebugFlowgraphTypeToggle(uint32 type);
	void OnNavForward();
	void OnNavBack();
	void OnUndo();
	void OnRedo();
	void OnSave();

	void                    NewGraph();
	void                    SaveGraph(CHyperGraph* pGraph);
	void                    ExportGraph(CHyperGraph* pGraph);
	void                    ExportGraphSelection();

	void                    DisableGraph(CHyperFlowGraph* pFlowGraph, bool bEnable);
	void                    EnableItems(TreeItem pItem, bool bEnable, bool bRecurse);

	void                    RenameFlowGraph(CHyperFlowGraph* pFlowGraph, const string& newName);

	void                    UpdateNavHistory();

	// Creates the right click context menu based on the currently selected items.
	// The current policy will make the menu have only the menu items that are common
	// to the entire selection.
	// OBS: renaming is only allowed for single selections.
	bool CreateContextMenu(QMenu& menu, TDTreeItems& rchSelectedItems);

	// This function will take the result of the menu and will process its
	// results applying the appropriate changes.
	void ProcessMenu(int nMenuOption, TDTreeItems& rchSelectedItems);

	//////////////////////////////////////////////////////////////////////////
	// This set of functions is used to help determining which menu items will
	// be available. Their usage is not 100% efficient, still, they improved
	// the readability of the code and thus made refactoring a lot easier.
	bool IsAnEntityFolderOrSubFolder(TreeItem pSelectedItem);
	bool IsAnEntitySubFolder(TreeItem pSelectedItem);
	// As both values, true or false would have interpretations,
	// we need to add another flag identifying if the result
	bool IsGraphEnabled(TreeItem pSelectedItem, bool& boIsEnabled);
	bool IsOwnedByAnEntity(TreeItem pSelectedItem);
	bool IsAssociatedToFlowGraph(TreeItem pSelectedItem);
	bool IsGraphType(TreeItem pSelectedItem, IFlowGraph::EFlowGraphType type);
	bool IsEnabledForDebugging(TreeItem pSelectedItem);


private:
	void OnEditorNotifyEvent(EEditorNotifyEvent event);
	void OnObjectEvent(const std::vector<CBaseObject*>& objects, const CObjectEvent& eventObj);
	virtual void OnHyperGraphManagerEvent(EHyperGraphEvent event, IHyperGraph* pGraph, IHyperNode* pNode);

	void NewFGModule(bool bGlobal = true);
	//! Outputs a name for the graph, including type and filename, or just the name in the short version.
	void GetGraphPrettyName(CHyperGraph* pGraph, string& computedName, bool shortVersion);

	//! Update the title/status bar with the graphs name or with a null graph to clear it.
	void UpdateTitle(CHyperGraph* pGraph);

	//! Remove graph from the tree list and navigation history. clear the view and properties if this was the active graph.
	void RemoveGraph(CHyperGraph* pGraph);

	//! Clear the UI and remove all level graphs in one go.
	void PrepareLevelUnload();

	//! Load saved tool status, such as which panes were open.
	void LoadPersonalization();
	void SavePersonalization();
	bool RestoreDockLayout();

	void BuildInterface();
	void BuildMenusAndToolbar(QVBoxLayout* pRootLayout);
	void CreateRightPane();
	void CreateLeftPane();

	QWidget*                          m_pPropertiesHost;
	QVarBlockPropertyTree*            m_pPropertiesTree;
	QCollapsibleFrame*                m_pSelectedInputsFrame;
	QCollapsibleFrame*                m_pSelectedNodeInfoFrame;
	QCollapsibleFrame*                m_pGraphPropertiesFrame;
	QCollapsibleFrame*                m_pGraphTokensFrame;

	QLabel*                           m_pTitleBar;
	bool                              m_isTitleBarVisible; //! if the title bar is being displayed. saved to personalization.

	CHyperGraphView                   m_view; //! main 2D viewport that displays the graph nodes and edges.

	CHyperGraphsTreeCtrl              m_graphsTreeCtrl; //! panel with the tree list of available graphs.

	CHyperGraphComponentsReportCtrl*  m_pComponentsReportCtrl; //! tree list of available nodes per category.
	uint32                            m_componentsViewMask; //! which node categories (EFLN_DEBUG, EFLN_ADVANCED..) should be displayed.

	CFlowGraphSearchCtrl*             m_pSearchOptionsView; //! panel with the input and options for searching.
	CFlowGraphSearchResultsCtrl*      m_pSearchResultsCtrl; //! panel with the sortable result list of the search.

	CBreakpointsTreeCtrl*             m_pBreakpointsTreeCtrl; //! panel with the breakpoints list.
	CFlowGraphPanel*                  m_pNodesDock;
	CFlowGraphPanel*                  m_pGraphsDock;
	CFlowGraphPanel*                  m_pPropertiesDock;
	CFlowGraphPanel*                  m_pSearchDock;
	CFlowGraphPanel*                  m_pSearchResultsDock;
	CFlowGraphPanel*                  m_pBreakpointsDock;
	QSplitter*                        m_pMainSplitter;
	QSplitter*                        m_pLeftSplitter;
	QSplitter*                        m_pRightSplitter;
	QMenu*                            m_pViewMenu;
	QAction*                          m_pPlayAction;
	QAction*                          m_pStopAction;
	QAction*                          m_pDebugAction;
	QAction*                          m_pEraseDebugAction;
	QAction*                          m_pStepAction;

	CHGSelNodeInfoPanel*              m_pSelNodeInfo; //! panel with the selected node information. inside the Properties panel.
	CHGGraphPropsPanel*               m_pGraphProperties; //! panel with the current graph properties. inside the Properties panel.
	CFlowGraphTokensCtrl*             m_pGraphTokens; //! panel with the tokens of the current graph. inside the Properties panel.

	std::list<CHyperGraph*>           m_graphList; //! graph navigation history // TODO needs reviews and fixes.
	std::list<CHyperGraph*>::iterator m_graphIterCur;
	CHyperGraph*                      m_pNavGraph;

	IFlowGraphDebuggerPtr             m_pFlowGraphDebugger; //! FG debugger

	bool                              m_bIgnoreObjectEvents; //! All level contents and graphs are being created or deleted. Ignore certain types of events.
};
