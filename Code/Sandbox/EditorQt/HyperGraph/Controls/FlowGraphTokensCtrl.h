// Copyright 2012-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include "Controls/PropertyCtrl.h"
#include "HyperGraph/FlowGraph.h"

class CHyperGraphDialog;
class CXTPTaskPanel;
class CHyperGraph;

//! Read-only display of graph tokens in the right-hand properties panel.
class CFlowGraphTokensCtrl : public CWnd
{
public:
	DECLARE_DYNAMIC(CFlowGraphTokensCtrl)

	CFlowGraphTokensCtrl(CHyperGraphDialog* pParent, CXTPTaskPanel* pPanel);
	~CFlowGraphTokensCtrl() override;

	BOOL Create(DWORD dwStyle, const CRect& rc, CWnd* pParentWnd, UINT nID);
	void SetGraph(CHyperGraph* pGraph);
	void UpdateGraphProperties(CHyperGraph* pGraph);

protected:
	DECLARE_MESSAGE_MAP()

	void Init(int nID);
	void FillProps();
	void ResizeProps(bool bHide = false);
	CSmartVariableEnum<CString> CreateVariable(const char* name, EFlowDataTypes type);

	CHyperFlowGraph*        m_pGraph = nullptr;
	CHyperGraphDialog*      m_pParent = nullptr;
	CXTPTaskPanel*          m_pTaskPanel = nullptr;
	CXTPTaskPanelGroup*     m_pGroup = nullptr;
	CXTPTaskPanelGroupItem* m_pPropItem = nullptr;
	CPropertyCtrl           m_graphProps;
	bool                    m_bUpdate = false;
};
