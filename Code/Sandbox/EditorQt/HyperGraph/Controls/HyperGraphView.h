// Copyright 2005-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include <GdiPlus.h>
#include <QMenu>
#include <QWidget>

#include "HyperGraph/HyperGraph.h"
#include <EditorGeometry.h>

#include "UserMessageDefines.h"

class CHyperGraphView;
class CHyperGraphNode;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QVarBlockPropertyTree;
class QKeyEvent;
class QMouseEvent;
class QPaintEvent;
class QResizeEvent;
class QWheelEvent;

//////////////////////////////////////////////////////////////////////////
//
// CHyperGraphView is a window where all graph nodes are drawn on.
// View also provides an user interface to manipulate these nodes.
//
//////////////////////////////////////////////////////////////////////////
class CHyperGraphView : public QWidget, public IHyperGraphListener
{
public:
	CHyperGraphView();
	virtual ~CHyperGraphView();

	void Initialize();
	bool HandleCommand(UINT commandId);

	// Assign graph to the view.
	void         SetGraph(CHyperGraph* pGraph);
	CHyperGraph* GetGraph() const { return m_pGraph; }

	void         SetPropertyTree(QVarBlockPropertyTree* pPropertyTree);

	// Transform local rectangle into the view rectangle.
	SEditorRect      LocalToViewRect(const Gdiplus::RectF& localRect) const;
	Gdiplus::RectF  ViewToLocalRect(const SEditorRect& viewRect) const;

	SEditorPoint     LocalToView(Gdiplus::PointF point);
	Gdiplus::PointF ViewToLocal(SEditorPoint point);

	THyperNodePtr   CreateNode(const string& nodeClass, SEditorPoint point);

	template <class T> 
	_smart_ptr<T>   CreateNode(SEditorPoint point)
	{
		return static_cast<T*>(CreateNode(T::GetClassType(), point).get());
	}

	// Retrieve all nodes in give view rectangle, return true if any found.
	bool GetNodesInRect(const SEditorRect& viewRect, std::multimap<int, CHyperNode*>& nodes, bool bFullInside = false);
	// Retrieve all selected nodes in graph, return true if any selected.
	enum SelectionSetType
	{
		SELECTION_SET_ONLY_PARENTS,
		SELECTION_SET_NORMAL,
		SELECTION_SET_INCLUDE_RELATIVES
	};
	bool GetSelectedNodes(std::vector<CHyperNode*>& nodes, SelectionSetType setType = SELECTION_SET_NORMAL);

	void ClearSelection();

	// scroll/zoom pToNode (of current graph) into view and optionally select it
	void ShowAndSelectNode(CHyperNode* pToNode, bool bSelect = true);

	// Invalidates hypergraph view.
	void InvalidateView(bool bComplete = false);

	void FitFlowGraphToView();

	//////////////////////////////////////////////////////////////////////////
	// IHyperGraphListener implementation.
	//////////////////////////////////////////////////////////////////////////
	virtual void OnHyperGraphEvent(IHyperNode* pNode, EHyperGraphEvent event);
	//////////////////////////////////////////////////////////////////////////

	void        SetComponentViewMask(uint32 mask) { m_componentViewMask = mask; }

	CHyperNode* GetNodeAtPoint(SEditorPoint point);
	CHyperNode* GetMouseSensibleNodeAtPoint(SEditorPoint point);

	void        ShowEditPort(CHyperNode* pNode, CHyperNodePort* pPort);
	void        HideEditPort();
	void        UpdateFrozen();

	// Centers the view over an specific node.
	void CenterViewAroundNode(CHyperNode* poNode, bool boFitZoom = false, float fZoom = -1.0f);

	void SetIgnoreHyperGraphEvents(bool ignore) { m_bIgnoreHyperGraphEvents = ignore; }
	void PropagateChangesToGroupsAndPrefabs();

protected:
	void paintEvent(QPaintEvent* pEvent) override;
	void resizeEvent(QResizeEvent* pEvent) override;
	void wheelEvent(QWheelEvent* pEvent) override;
	void mousePressEvent(QMouseEvent* pEvent) override;
	void mouseReleaseEvent(QMouseEvent* pEvent) override;
	void mouseMoveEvent(QMouseEvent* pEvent) override;
	void mouseDoubleClickEvent(QMouseEvent* pEvent) override;
	void keyPressEvent(QKeyEvent* pEvent) override;
	void keyReleaseEvent(QKeyEvent* pEvent) override;
	bool nativeEvent(const QByteArray& eventType, void* pMessage, long* pResult) override;

	void OnMouseMove(UINT nFlags, SEditorPoint point);
	void OnSize(int cx, int cy);
	void OnPaint(const SEditorRect& updateRect);
	bool OnMouseWheel(UINT nFlags, short zDelta, SEditorPoint pt);
	void OnLButtonDown(UINT nFlags, SEditorPoint point);
	void OnLButtonUp(UINT nFlags, SEditorPoint point);
	void OnRButtonDown(UINT nFlags, SEditorPoint point);
	void OnRButtonUp(UINT nFlags, SEditorPoint point);
	void OnMButtonDown(UINT nFlags, SEditorPoint point);
	void OnMButtonUp(UINT nFlags, SEditorPoint point);
	void OnLButtonDblClk(UINT nFlags, SEditorPoint point);
	void OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags);
	void OnKeyUp(UINT nChar, UINT nRepCnt, UINT nFlags);
	bool OnSetCursor(UINT nHitTest, UINT message);
	void OnHScroll(UINT nSBCode, UINT nPos);
	void OnVScroll(UINT nSBCode, UINT nPos);

	void OnCommandDelete();
	void OnCommandDeleteKeepLinks();
	void OnCommandCopy();
	void OnCommandPaste();
	void OnCommandPasteWithLinks();
	void OnCommandCut();
	void OnCommandFitAll();
	void OnUndo();
	void OnRedo();
	void OnSelectEntity();
	void OnToggleMinimize();

	virtual void ShowContextMenu(SEditorPoint point, CHyperNode* pNode);
	virtual void UpdateTooltip(CHyperNode* pNode, CHyperNodePort* pPort);

	void         OnMouseMoveScrollMode(UINT nFlags, SEditorPoint point);
	void         OnMouseMovePortDragMode(UINT nFlags, SEditorPoint point);
	void         OnMouseMoveBorderDragMode(UINT nFlags, SEditorPoint point);

	// this function is called before the common rename edit box shows up
	// return true if you handled the rename by yourself,
	// return false if it should bring up the common edit box
	virtual bool HandleRenameNode(CHyperNode* pNode) { return false; }
	virtual void OnNodesConnected()                  {}
	virtual void OnEdgeRemoved()                     {}
	virtual void OnNodeRenamed()                     {}

	void         InternalPaste(bool bWithLinks, SEditorPoint point, std::vector<CHyperNode*>* pPastedNodes = nullptr);
	void         RenameNode(CHyperNode* pNode);

private:
	HWND NativeWindowHandle() const { return reinterpret_cast<HWND>(winId()); }
	void GetClientRect(SEditorRect& rect) const;
	void ScreenToClient(SEditorPoint* pPoint) const;
	void ClientToScreen(SEditorPoint* pPoint) const;
	void Invalidate(bool erase = true);
	void InvalidateRect(const RECT& rect, bool erase = true);
	void SetCapture();
	void ReleaseCapture();
	bool GetScrollInfo(int bar, LPSCROLLINFO pInfo) const;
	int  SetScrollInfo(int bar, LPSCROLLINFO pInfo, bool redraw);

	// Draw graph nodes in rectangle.
	void           DrawNodes(Gdiplus::Graphics& gr, const SEditorRect& rc);
	void           DrawEdges(Gdiplus::Graphics& gr, const SEditorRect& rc);
	// return the helper rectangle
	Gdiplus::RectF DrawArrow(Gdiplus::Graphics& gr, CHyperEdge* pEdge, bool helper, int selection = 0);
	void           ReroutePendingEdges();
	void           RerouteAllEdges();

	//////////////////////////////////////////////////////////////////////////
	void MoveSelectedNodes(SEditorPoint offset);

	void DrawGrid(Gdiplus::Graphics& gr, const SEditorRect& updateRect);

	struct SClassMenuGroup
	{
		SClassMenuGroup() : pMenu(new QMenu()) {}

		SClassMenuGroup* CreateSubMenu()
		{
			lSubMenus.emplace_back();
			return &lSubMenus.back();
		}

		std::unique_ptr<QMenu>      pMenu;
		std::list<SClassMenuGroup> lSubMenus;
	};

	void PopulateClassMenu(SClassMenuGroup& classMenu, std::vector<string>& classes);
	void PopulateSubClassMenu(SClassMenuGroup& classMenu, std::vector<string>& classes, int baseIndex);
	void ShowPortsConfigMenu(SEditorPoint point, bool bInputs, CHyperNode* pNode);
	void AddEntityMenu(CHyperNode* pNode, QMenu& menu);
	void HandleEntityMenu(CHyperNode* pNode, const uint entry);
	void UpdateNodeEntity(CHyperNode* pNode, const uint cmd);
	void AddPrefabMenu(CHyperNode* pNode, QMenu& menu);
	void HandlePrefabMenu(CHyperNode* pNode, const uint entry);
	void AddGameTokenMenu(QMenu& menu);
	void HandleGameTokenMenu(IFlowGraph* pGraph, const string& tokenName, const uint cmd);
	void AddModuleMenu(CHyperNode* pNode, QMenu& menu);
	void HandleModuleMenu(CHyperNode* pNode, const uint entry);
	void HandleGotoModule(const string &moduleGraphName);
	void HandleEditModulePortsFromNode(const string &moduleGraphName);
	void AddSelectionMenu(QMenu& menu, QMenu& selectionMenu);

	void InvalidateEdgeRect(SEditorPoint p1, SEditorPoint p2);
	void InvalidateEdge(CHyperEdge* pEdge);
	void InvalidateNode(CHyperNode* pNode, bool bRedraw = false, bool bIsModified = true);
	void ForceRedraw();

	//////////////////////////////////////////////////////////////////////////
	void CaptureMouse();
	void ReleaseMouse();
	bool CheckVirtualKey(int virtualKey);
	void UpdateWorkingArea();
	void SetScrollExtents(bool isUpdateWorkingArea = true);
	//////////////////////////////////////////////////////////////////////////

	void OnAcceptRename();
	void OnCancelRename();
	void CreateQuickSearchEdit();
	void DestroyQuickSearchEdit();
	void DestroyQtHosts();
	void UpdateQuickSearchDisplay();
	void QuickSearchNode(CHyperNode* pNode);
	void OnAcceptSearch();
	void OnCancelSearch();
	void OnSearchNodes();
	void OnSelectNextSearchResult(bool bUp);
	void OnSelectionChange();
	void UpdateNodeProperties(CHyperNode* pNode, IVariable* pVar);
	void OnUpdateProperties(IVariable* pVar);
	void OnToggleMinimizeNode(CHyperNode* pNode);

	bool HitTestEdge(SEditorPoint pnt, CHyperEdge*& pEdge, int& nIndex);

	// Simulate a flow (trigger input of target node)
	void SimulateFlow(CHyperEdge* pEdge);
	void UpdateDebugCount(CHyperNode* pNode);

	void SetZoom(float zoom);
	void NotifyZoomChangeToNodes();

	void CopyLinks(CHyperNode* pNode, bool isInput);
	void PasteLinks(CHyperNode* pNode, bool isInput);
	void DeleteLinks(CHyperNode* pNode, bool isInput);

	void SetupLayerList(CVarBlock* pVarBlock);

	bool QuickSearchMatch(const std::vector<string>& tokens, const string& name) const;
private:
	enum EOperationMode
	{
		NothingMode = 0,
		ScrollZoomMode,
		ScrollMode,
		ZoomMode,
		MoveMode,
		SelectMode,
		PortDragMode,
		EdgePointDragMode,
		ScrollModeDrag,
		NodeBorderDragMode,
		DragQuickSearchMode,
	};

	bool           m_bRefitGraphInOnSize;
	SEditorPoint   m_RButtonDownPos;
	SEditorPoint   m_mouseDownPos;
	SEditorPoint   m_scrollOffset;
	SEditorRect    m_rcSelect;
	EOperationMode m_mode;

	// Port we are dragging now.
	std::vector<_smart_ptr<CHyperEdge>> m_draggingEdges;
	bool                                m_bDraggingFixedOutput;
	bool                                m_bEdgeWasJustDisconnected;

	_smart_ptr<CHyperEdge>              m_pHitEdge;
	int m_nHitEdgePoint;
	float                               m_prevCornerW, m_prevCornerH;

	typedef std::set<_smart_ptr<CHyperEdge>> PendingEdges;
	PendingEdges m_edgesToReroute;

	// Structure to help with bookkeeping if something changed VISUALY in the graph (e.g. node resize, node position change)
	struct SGraphVisualChanges
	{
		SGraphVisualChanges() : m_graphChanged(false) {}

		bool                   HasGraphVisuallyChanged() { return m_graphChanged; }
		void                   Reset(bool resetFlagChanged);
		void                   NodeMoved(const CHyperNode& nodeRef);
		void                   NodeResized();
		const Gdiplus::PointF& GetNodeStartPosition(const CHyperNode& nodeRef) const;

	private:
		std::map<THyperNodePtr, Gdiplus::PointF> m_movedNodesStartPositions;
		bool m_graphChanged;
	};

	SGraphVisualChanges            m_graphVisuallyChangedHelper;
	Gdiplus::RectF                 m_workingArea;
	float                          m_zoom;

	bool                           m_bCopiedBlackBox;

	QWidget*                  m_pRenameHost;
	QPlainTextEdit*           m_pRenameEdit;
	bool                      m_bClosingRenameEdit;
	THyperNodePtr             m_pRenameNode;
	THyperNodePtr             m_pEditedNode;
	std::vector<CHyperNode*>  m_pMultiEditedNodes;
	_smart_ptr<CVarBlock>     m_pMultiEditVars;

	QWidget*                  m_pQuickSearchHost;
	QLineEdit*                m_pQuickSearchEdit;
	QLabel*                   m_pQuickSearchResult;
	QLabel*                   m_pQuickSearchCount;
	bool                      m_bClosingQuickSearchEdit;
	THyperNodePtr             m_pQuickSearchNode;
	std::vector<string>       m_SearchResults;
	string                    m_sCurrentSearchSelection;

	THyperNodePtr                  m_pMouseOverNode;
	CHyperNodePort*                m_pMouseOverPort;

	QVarBlockPropertyTree*         m_pPropertiesTree;

	// Current graph.
	CHyperGraph* m_pGraph;

	uint32       m_componentViewMask;

	// used when dragging the border of a node
	struct TDraggingBorderNodeInfo
	{
		THyperNodePtr   m_pNode;
		Gdiplus::PointF m_origNodePos;
		Gdiplus::RectF  m_origBorderRect;
		Gdiplus::PointF m_clickPoint;
		int             m_border; // actually is an EHyperNodeSubObjectId, but is managed as int in many other places, so
	}                 m_DraggingBorderNodeInfo;

	SEditorPoint      prevMovePoint;

	QWidget*              m_pEditParamHost;
	QVarBlockPropertyTree* m_pEditParamTree;
	bool                  m_isEditPort;
	CHyperNodePort*       m_pEditPort;
	CHyperNode*           m_pSrcDragNode;

	// struct for easier operation batching indication
	struct SStartNodeOperationBatching
	{
		SStartNodeOperationBatching(CHyperGraphView* pView) : m_pGraphView(pView) { pView->m_bBatchingChangesInProgress = true; }
		~SStartNodeOperationBatching() { m_pGraphView->m_bBatchingChangesInProgress = false; }
	private:
		SStartNodeOperationBatching();

		CHyperGraphView* m_pGraphView;
	};

	bool m_bIsFrozen;
	bool m_bIgnoreHyperGraphEvents;
	bool m_bBatchingChangesInProgress;

	static TFlowNodeId s_quickSearchNodeId;
};
