// Copyright 2012-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include "HyperGraph/FlowGraph.h"

#include <Util/Variable.h>

#include <QWidget>

class CHyperGraphDialog;
class CXTPTaskPanel;
class CHyperGraph;
class QVarBlockPropertyTree;
class QWinWidget;

//! Read-only display of graph tokens in the right-hand properties panel.
class CFlowGraphTokensCtrl : public QWidget
{
public:
	CFlowGraphTokensCtrl(CHyperGraphDialog* pParent, CXTPTaskPanel* pPanel);
	~CFlowGraphTokensCtrl() override;

	BOOL Create(DWORD dwStyle, const CRect& rc, CWnd* pParentWnd, UINT nID);
	void SetGraph(CHyperGraph* pGraph);
	void UpdateGraphProperties(CHyperGraph* pGraph);

protected:
	void Init(int nID);
	void FillProps();
	void ResizeProps(bool bHide = false);
	CSmartVariableEnum<CString> CreateVariable(const char* name, EFlowDataTypes type);

	CHyperFlowGraph*        m_pGraph = nullptr;
	CXTPTaskPanel*          m_pTaskPanel = nullptr;
	CXTPTaskPanelGroup*     m_pGroup = nullptr;
	CXTPTaskPanelGroupItem* m_pPropItem = nullptr;
	QWinWidget*             m_pHost = nullptr;
	QVarBlockPropertyTree*  m_pPropertyTree = nullptr;
};
