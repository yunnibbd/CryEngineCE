// Copyright 2012-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include <CryFlowGraph/IFlowGraphDebugger.h>

#include <QTreeWidget>

class CFlowGraphDebuggerEditor;
class CHyperGraphDialog;

struct SBreakpointItem
{
	enum EItemType
	{
		eIT_Graph = 0,
		eIT_Node,
		eIT_Port
	};

	IFlowGraphPtr flowgraph;
	SFlowAddress  addr;
	EItemType     type;
};

class CBreakpointsTreeCtrl : public QTreeWidget, public IFlowGraphDebugListener
{
public:
	explicit CBreakpointsTreeCtrl(CHyperGraphDialog* pDialog, QWidget* pParent = nullptr);
	~CBreakpointsTreeCtrl() override;

	// IFlowgraphDebugListener
	void OnBreakpointAdded(const SBreakPoint& breakpoint) override;
	void OnBreakpointRemoved(const SBreakPoint& breakpoint) override;
	void OnAllBreakpointsRemovedForNode(IFlowGraphPtr pFlowGraph, TFlowNodeId nodeID) override;
	void OnAllBreakpointsRemovedForGraph(IFlowGraphPtr pFlowGraph) override;
	void OnBreakpointHit(const SBreakPoint& breakpoint) override;
	void OnTracepointHit(const STracePoint&) override {}
	void OnBreakpointInvalidated(const SBreakPoint& breakpoint) override;
	void OnEnableBreakpoint(const SBreakPoint& breakpoint, bool enable) override;
	void OnEnableTracepoint(const STracePoint& tracepoint, bool enable) override;

	void FillBreakpoints();

private:
	QTreeWidgetItem* FindItemByGraph(IFlowGraphPtr pFlowGraph) const;
	QTreeWidgetItem* FindItemByNode(QTreeWidgetItem* pGraphItem, TFlowNodeId nodeId) const;
	QTreeWidgetItem* FindItemByPort(QTreeWidgetItem* pNodeItem, TFlowPortId portId, bool isOutput) const;
	QTreeWidgetItem* GetPortItem(const SBreakPointBase& breakpoint) const;

	void RemoveBreakpointsForGraph(QTreeWidgetItem* pItem);
	void RemoveBreakpointsForNode(QTreeWidgetItem* pItem);
	void RemoveBreakpointForPort(QTreeWidgetItem* pItem);
	void EnableBreakpoint(QTreeWidgetItem* pItem, bool enable);
	void EnableTracepoint(QTreeWidgetItem* pItem, bool enable);
	void ShowContextMenu(const QPoint& position);
	void UpdatePortAppearance(QTreeWidgetItem* pItem, bool enabled, bool tracepoint);

	CHyperGraphDialog*       m_pDialog = nullptr;
	IFlowGraphDebuggerPtr    m_pFlowGraphDebugger;
	CFlowGraphDebuggerEditor* m_pFlowGraphDebuggerEditor = nullptr;
};
