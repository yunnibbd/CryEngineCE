// Copyright 2012-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "stdafx.h"
#include "BreakPointsCtrl.h"
#include "IEditorImpl.h"

#include "HyperGraph/FlowGraph.h"
#include "HyperGraph/FlowGraphManager.h"
#include "HyperGraph/FlowGraphNode.h"
#include "HyperGraph/Controls/FlowGraphDebuggerEditor.h"
#include "HyperGraphEditorWnd.h"

#include <QAction>
#include <QMenu>
#include <QStyle>

namespace
{
enum
{
	BreakpointItemType = QTreeWidgetItem::UserType + 20
};

class CBreakpointTreeItem final : public QTreeWidgetItem
{
public:
	CBreakpointTreeItem(QTreeWidget* pTree, const QString& text, const SBreakpointItem& breakpoint)
		: QTreeWidgetItem(pTree, QStringList(text), BreakpointItemType)
		, data(breakpoint)
	{}

	CBreakpointTreeItem(QTreeWidgetItem* pParent, const QString& text, const SBreakpointItem& breakpoint)
		: QTreeWidgetItem(pParent, QStringList(text), BreakpointItemType)
		, data(breakpoint)
	{}

	SBreakpointItem data;
};

CBreakpointTreeItem* ToBreakpointItem(QTreeWidgetItem* pItem)
{
	return pItem && pItem->type() == BreakpointItemType ? static_cast<CBreakpointTreeItem*>(pItem) : nullptr;
}

const CBreakpointTreeItem* ToBreakpointItem(const QTreeWidgetItem* pItem)
{
	return pItem && pItem->type() == BreakpointItemType ? static_cast<const CBreakpointTreeItem*>(pItem) : nullptr;
}

QString BreakpointToQString(const char* text)
{
	return QString::fromLocal8Bit(text ? text : "");
}
}

CBreakpointsTreeCtrl::CBreakpointsTreeCtrl(CHyperGraphDialog* pDialog, QWidget* pParent)
	: QTreeWidget(pParent)
	, m_pDialog(pDialog)
	, m_pFlowGraphDebugger(GetIFlowGraphDebuggerPtr())
	, m_pFlowGraphDebuggerEditor(GetIEditorImpl()->GetFlowGraphDebuggerEditor())
{
	setHeaderHidden(true);
	setSelectionMode(QAbstractItemView::SingleSelection);
	setRootIsDecorated(true);
	setUniformRowHeights(true);
	setContextMenuPolicy(Qt::CustomContextMenu);

	QObject::connect(this, &QTreeWidget::customContextMenuRequested, this,
	                 [this](const QPoint& position) { ShowContextMenu(position); });
	QObject::connect(this, &QTreeWidget::itemClicked, this,
	                 [this](QTreeWidgetItem* pItem)
	                 {
		                 if (const CBreakpointTreeItem* pBreakpointItem = ToBreakpointItem(pItem))
			                 m_pDialog->ShowBreakpointItem(pBreakpointItem->data);
	                 });

	if (m_pFlowGraphDebugger)
	{
		if (!m_pFlowGraphDebugger->RegisterListener(this, "CBreakpointsTreeCtrl"))
		{
			CryWarning(VALIDATOR_MODULE_EDITOR, VALIDATOR_WARNING,
			           "Could not register as Flowgraph Debugger listener! [CBreakpointsTreeCtrl]");
		}
		FillBreakpoints();
	}
}

CBreakpointsTreeCtrl::~CBreakpointsTreeCtrl()
{
	if (m_pFlowGraphDebugger)
		m_pFlowGraphDebugger->UnregisterListener(this);
}

QTreeWidgetItem* CBreakpointsTreeCtrl::FindItemByGraph(IFlowGraphPtr pFlowGraph) const
{
	for (int index = 0; index < topLevelItemCount(); ++index)
	{
		QTreeWidgetItem* pItem = topLevelItem(index);
		const CBreakpointTreeItem* pBreakpointItem = ToBreakpointItem(pItem);
		if (pBreakpointItem && pBreakpointItem->data.flowgraph == pFlowGraph)
			return pItem;
	}
	return nullptr;
}

QTreeWidgetItem* CBreakpointsTreeCtrl::FindItemByNode(QTreeWidgetItem* pGraphItem, TFlowNodeId nodeId) const
{
	if (!pGraphItem)
		return nullptr;
	for (int index = 0; index < pGraphItem->childCount(); ++index)
	{
		QTreeWidgetItem* pItem = pGraphItem->child(index);
		const CBreakpointTreeItem* pBreakpointItem = ToBreakpointItem(pItem);
		if (pBreakpointItem && pBreakpointItem->data.addr.node == nodeId)
			return pItem;
	}
	return nullptr;
}

QTreeWidgetItem* CBreakpointsTreeCtrl::FindItemByPort(QTreeWidgetItem* pNodeItem, TFlowPortId portId, bool isOutput) const
{
	if (!pNodeItem)
		return nullptr;
	for (int index = 0; index < pNodeItem->childCount(); ++index)
	{
		QTreeWidgetItem* pItem = pNodeItem->child(index);
		const CBreakpointTreeItem* pBreakpointItem = ToBreakpointItem(pItem);
		if (pBreakpointItem && pBreakpointItem->data.addr.port == portId && pBreakpointItem->data.addr.isOutput == isOutput)
			return pItem;
	}
	return nullptr;
}

void CBreakpointsTreeCtrl::OnBreakpointAdded(const SBreakPoint& breakpoint)
{
	if (!m_pFlowGraphDebugger)
		return;

	IFlowGraphPtr pFlowGraph = m_pFlowGraphDebugger->GetRootGraph(breakpoint.flowGraph);
	CHyperFlowGraph* pHyperGraph = GetIEditorImpl()->GetFlowGraphManager()->FindGraph(pFlowGraph);
	if (!pHyperGraph)
		return;

	SBreakpointItem graphData { pFlowGraph, breakpoint.addr, SBreakpointItem::eIT_Graph };
	QTreeWidgetItem* pGraphItem = FindItemByGraph(pFlowGraph);
	if (!pGraphItem)
	{
		pGraphItem = new CBreakpointTreeItem(this, BreakpointToQString(pHyperGraph->GetName()), graphData);
		pGraphItem->setIcon(0, style()->standardIcon(QStyle::SP_DirIcon));
	}

	CFlowNode* pNode = pHyperGraph->FindFlowNode(breakpoint.addr.node);
	if (!pNode)
		return;

	SBreakpointItem nodeData { pFlowGraph, breakpoint.addr, SBreakpointItem::eIT_Node };
	QTreeWidgetItem* pNodeItem = FindItemByNode(pGraphItem, breakpoint.addr.node);
	if (!pNodeItem)
	{
		pNodeItem = new CBreakpointTreeItem(pGraphItem, BreakpointToQString(pNode->GetUIClassName()), nodeData);
		pNodeItem->setIcon(0, style()->standardIcon(QStyle::SP_FileIcon));
	}

	if (!FindItemByPort(pNodeItem, breakpoint.addr.port, breakpoint.addr.isOutput))
	{
		CHyperNodePort* pPort = pNode->FindPort(breakpoint.addr.port, !breakpoint.addr.isOutput);
		if (pPort)
		{
			SBreakpointItem portData { pFlowGraph, breakpoint.addr, SBreakpointItem::eIT_Port };
			auto* pPortItem = new CBreakpointTreeItem(pNodeItem, BreakpointToQString(pPort->GetHumanName()), portData);
			const bool enabled = m_pFlowGraphDebugger->IsBreakpointEnabled(breakpoint.flowGraph, breakpoint.addr);
			const bool tracepoint = m_pFlowGraphDebugger->IsTracepoint(breakpoint.flowGraph, breakpoint.addr);
			UpdatePortAppearance(pPortItem, enabled, tracepoint);
		}
	}

	pGraphItem->setExpanded(true);
	pNodeItem->setExpanded(true);
	sortItems(0, Qt::AscendingOrder);
}

void CBreakpointsTreeCtrl::OnBreakpointRemoved(const SBreakPoint& breakpoint)
{
	QTreeWidgetItem* pPortItem = GetPortItem(breakpoint);
	if (!pPortItem)
		return;

	QTreeWidgetItem* pNodeItem = pPortItem->parent();
	QTreeWidgetItem* pGraphItem = pNodeItem ? pNodeItem->parent() : nullptr;
	delete pPortItem;
	if (pNodeItem && pNodeItem->childCount() == 0)
		delete pNodeItem;
	if (pGraphItem && pGraphItem->childCount() == 0)
		delete pGraphItem;
}

void CBreakpointsTreeCtrl::OnAllBreakpointsRemovedForNode(IFlowGraphPtr pFlowGraph, TFlowNodeId nodeId)
{
	if (!m_pFlowGraphDebugger)
		return;
	pFlowGraph = m_pFlowGraphDebugger->GetRootGraph(pFlowGraph);
	QTreeWidgetItem* pGraphItem = FindItemByGraph(pFlowGraph);
	QTreeWidgetItem* pNodeItem = FindItemByNode(pGraphItem, nodeId);
	if (pNodeItem)
		delete pNodeItem;
	if (pGraphItem && pGraphItem->childCount() == 0)
		delete pGraphItem;
}

void CBreakpointsTreeCtrl::OnAllBreakpointsRemovedForGraph(IFlowGraphPtr pFlowGraph)
{
	if (!m_pFlowGraphDebugger)
		return;
	pFlowGraph = m_pFlowGraphDebugger->GetRootGraph(pFlowGraph);
	delete FindItemByGraph(pFlowGraph);
}

QTreeWidgetItem* CBreakpointsTreeCtrl::GetPortItem(const SBreakPointBase& breakpoint) const
{
	if (!m_pFlowGraphDebugger)
		return nullptr;

	IFlowGraphPtr pFlowGraph = m_pFlowGraphDebugger->GetRootGraph(breakpoint.flowGraph);
	QTreeWidgetItem* pGraphItem = FindItemByGraph(pFlowGraph);
	QTreeWidgetItem* pNodeItem = FindItemByNode(pGraphItem, breakpoint.addr.node);
	return FindItemByPort(pNodeItem, breakpoint.addr.port, breakpoint.addr.isOutput);
}

void CBreakpointsTreeCtrl::OnBreakpointHit(const SBreakPoint& breakpoint)
{
	QTreeWidgetItem* pPortItem = GetPortItem(breakpoint);
	if (!pPortItem)
		return;

	string value;
	breakpoint.value.GetValueWithConversion(value);
	pPortItem->setText(0, QString("%1 - (%2)").arg(pPortItem->text(0), BreakpointToQString(value.c_str())));
	pPortItem->setIcon(0, style()->standardIcon(QStyle::SP_MessageBoxWarning));
	setCurrentItem(pPortItem);
	scrollToItem(pPortItem);
}

void CBreakpointsTreeCtrl::OnBreakpointInvalidated(const SBreakPoint& breakpoint)
{
	QTreeWidgetItem* pPortItem = GetPortItem(breakpoint);
	if (!pPortItem || !m_pFlowGraphDebugger)
		return;

	IFlowGraphPtr pFlowGraph = m_pFlowGraphDebugger->GetRootGraph(breakpoint.flowGraph);
	CHyperFlowGraph* pGraph = GetIEditorImpl()->GetFlowGraphManager()->FindGraph(pFlowGraph);
	CFlowNode* pNode = pGraph ? pGraph->FindFlowNode(breakpoint.addr.node) : nullptr;
	CHyperNodePort* pPort = pNode ? pNode->FindPort(breakpoint.addr.port, !breakpoint.addr.isOutput) : nullptr;
	if (pPort)
		pPortItem->setText(0, BreakpointToQString(pPort->GetHumanName()));

	UpdatePortAppearance(pPortItem, true, false);
	setCurrentItem(nullptr);
}

void CBreakpointsTreeCtrl::OnEnableBreakpoint(const SBreakPoint& breakpoint, bool enable)
{
	QTreeWidgetItem* pPortItem = GetPortItem(breakpoint);
	if (!pPortItem || !m_pFlowGraphDebugger)
		return;
	UpdatePortAppearance(pPortItem, enable, m_pFlowGraphDebugger->IsTracepoint(breakpoint.flowGraph, breakpoint.addr));
}

void CBreakpointsTreeCtrl::OnEnableTracepoint(const STracePoint& tracepoint, bool enable)
{
	QTreeWidgetItem* pPortItem = GetPortItem(tracepoint);
	if (!pPortItem || !m_pFlowGraphDebugger)
		return;
	const bool breakpointEnabled = m_pFlowGraphDebugger->IsBreakpointEnabled(tracepoint.flowGraph, tracepoint.addr);
	UpdatePortAppearance(pPortItem, breakpointEnabled, enable);
}

void CBreakpointsTreeCtrl::UpdatePortAppearance(QTreeWidgetItem* pItem, bool enabled, bool tracepoint)
{
	if (!pItem)
		return;
	const CBreakpointTreeItem* pBreakpointItem = ToBreakpointItem(pItem);
	if (!pBreakpointItem)
		return;

	QStyle::StandardPixmap icon = pBreakpointItem->data.addr.isOutput ? QStyle::SP_ArrowRight : QStyle::SP_ArrowLeft;
	if (!enabled)
		icon = QStyle::SP_DialogCancelButton;
	else if (tracepoint)
		icon = QStyle::SP_MessageBoxInformation;
	pItem->setIcon(0, style()->standardIcon(icon));
	pItem->setForeground(0, enabled ? palette().brush(QPalette::Text) : palette().brush(QPalette::Disabled, QPalette::Text));
}

void CBreakpointsTreeCtrl::RemoveBreakpointForPort(QTreeWidgetItem* pItem)
{
	CBreakpointTreeItem* pBreakpointItem = ToBreakpointItem(pItem);
	if (!pBreakpointItem || !m_pFlowGraphDebuggerEditor)
		return;
	CHyperFlowGraph* pGraph = GetIEditorImpl()->GetFlowGraphManager()->FindGraph(pBreakpointItem->data.flowgraph);
	CFlowNode* pNode = pGraph ? pGraph->FindFlowNode(pBreakpointItem->data.addr.node) : nullptr;
	CHyperNodePort* pPort = pNode ? pNode->FindPort(pBreakpointItem->data.addr.port, !pBreakpointItem->data.addr.isOutput) : nullptr;
	if (pNode && pPort)
	{
		m_pFlowGraphDebuggerEditor->RemoveBreakpoint(pNode, pPort);
		pNode->Invalidate(true, false);
	}
}

void CBreakpointsTreeCtrl::RemoveBreakpointsForGraph(QTreeWidgetItem* pItem)
{
	CBreakpointTreeItem* pBreakpointItem = ToBreakpointItem(pItem);
	if (pBreakpointItem && m_pFlowGraphDebuggerEditor)
		m_pFlowGraphDebuggerEditor->RemoveAllBreakpointsForGraph(pBreakpointItem->data.flowgraph);
}

void CBreakpointsTreeCtrl::RemoveBreakpointsForNode(QTreeWidgetItem* pItem)
{
	CBreakpointTreeItem* pBreakpointItem = ToBreakpointItem(pItem);
	if (!pBreakpointItem || !m_pFlowGraphDebuggerEditor)
		return;
	CHyperFlowGraph* pGraph = GetIEditorImpl()->GetFlowGraphManager()->FindGraph(pBreakpointItem->data.flowgraph);
	CFlowNode* pNode = pGraph ? pGraph->FindFlowNode(pBreakpointItem->data.addr.node) : nullptr;
	if (pNode)
		m_pFlowGraphDebuggerEditor->RemoveAllBreakpointsForNode(pNode);
}

void CBreakpointsTreeCtrl::FillBreakpoints()
{
	if (!m_pFlowGraphDebugger)
		return;

	clear();
	DynArray<SBreakPoint> breakpoints;
	if (m_pFlowGraphDebugger->GetBreakpoints(breakpoints))
	{
		for (const SBreakPoint& breakpoint : breakpoints)
			OnBreakpointAdded(breakpoint);
	}
}

void CBreakpointsTreeCtrl::EnableBreakpoint(QTreeWidgetItem* pItem, bool enable)
{
	CBreakpointTreeItem* pBreakpointItem = ToBreakpointItem(pItem);
	if (!pBreakpointItem || !m_pFlowGraphDebuggerEditor)
		return;
	CHyperFlowGraph* pGraph = GetIEditorImpl()->GetFlowGraphManager()->FindGraph(pBreakpointItem->data.flowgraph);
	CFlowNode* pNode = pGraph ? pGraph->FindFlowNode(pBreakpointItem->data.addr.node) : nullptr;
	CHyperNodePort* pPort = pNode ? pNode->FindPort(pBreakpointItem->data.addr.port, !pBreakpointItem->data.addr.isOutput) : nullptr;
	if (pNode && pPort)
		m_pFlowGraphDebuggerEditor->EnableBreakpoint(pNode, pPort, enable);
}

void CBreakpointsTreeCtrl::EnableTracepoint(QTreeWidgetItem* pItem, bool enable)
{
	CBreakpointTreeItem* pBreakpointItem = ToBreakpointItem(pItem);
	if (!pBreakpointItem || !m_pFlowGraphDebuggerEditor)
		return;
	CHyperFlowGraph* pGraph = GetIEditorImpl()->GetFlowGraphManager()->FindGraph(pBreakpointItem->data.flowgraph);
	CFlowNode* pNode = pGraph ? pGraph->FindFlowNode(pBreakpointItem->data.addr.node) : nullptr;
	CHyperNodePort* pPort = pNode ? pNode->FindPort(pBreakpointItem->data.addr.port, !pBreakpointItem->data.addr.isOutput) : nullptr;
	if (pNode && pPort)
		m_pFlowGraphDebuggerEditor->EnableTracepoint(pNode, pPort, enable);
}

void CBreakpointsTreeCtrl::ShowContextMenu(const QPoint& position)
{
	QTreeWidgetItem* pItem = itemAt(position);
	CBreakpointTreeItem* pBreakpointItem = ToBreakpointItem(pItem);
	if (!pBreakpointItem)
		return;

	QMenu menu(this);
	QAction* pRemoveGraph = nullptr;
	QAction* pRemoveNode = nullptr;
	QAction* pRemovePort = nullptr;
	QAction* pEnabled = nullptr;
	QAction* pTracepoint = nullptr;

	switch (pBreakpointItem->data.type)
	{
	case SBreakpointItem::eIT_Graph:
		pRemoveGraph = menu.addAction(tr("Remove Breakpoints for Graph"));
		break;
	case SBreakpointItem::eIT_Node:
		pRemoveNode = menu.addAction(tr("Remove Breakpoints for Node"));
		break;
	case SBreakpointItem::eIT_Port:
		pRemovePort = menu.addAction(tr("Remove Breakpoint"));
		menu.addSeparator();
		if (m_pFlowGraphDebugger)
		{
			pEnabled = menu.addAction(tr("Enabled"));
			pEnabled->setCheckable(true);
			pEnabled->setChecked(m_pFlowGraphDebugger->IsBreakpointEnabled(pBreakpointItem->data.flowgraph, pBreakpointItem->data.addr));
			pTracepoint = menu.addAction(tr("Tracepoint"));
			pTracepoint->setCheckable(true);
			pTracepoint->setChecked(m_pFlowGraphDebugger->IsTracepoint(pBreakpointItem->data.flowgraph, pBreakpointItem->data.addr));
		}
		break;
	}

	QAction* pSelected = menu.exec(viewport()->mapToGlobal(position));
	if (pSelected == pRemoveGraph)
		RemoveBreakpointsForGraph(pItem);
	else if (pSelected == pRemoveNode)
		RemoveBreakpointsForNode(pItem);
	else if (pSelected == pRemovePort)
		RemoveBreakpointForPort(pItem);
	else if (pSelected == pEnabled)
		EnableBreakpoint(pItem, pEnabled->isChecked());
	else if (pSelected == pTracepoint)
		EnableTracepoint(pItem, pTracepoint->isChecked());
}
