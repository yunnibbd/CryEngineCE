// Copyright 2012-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "FlowGraphTokensCtrl.h"

#include "HyperGraphEditorWnd.h"

#define IDC_GRAPH_PROPERTIES 6

namespace
{
const char* const graphTokenTypeNames[] = { "Void", "Int", "Float", "EntityId", "Vec3", "String", "Bool" };
}

IMPLEMENT_DYNAMIC(CFlowGraphTokensCtrl, CWnd)

CFlowGraphTokensCtrl::CFlowGraphTokensCtrl(CHyperGraphDialog* pParent, CXTPTaskPanel* pPanel)
	: m_pParent(pParent)
	, m_pTaskPanel(pPanel)
{}

CFlowGraphTokensCtrl::~CFlowGraphTokensCtrl() = default;

BEGIN_MESSAGE_MAP(CFlowGraphTokensCtrl, CWnd)
END_MESSAGE_MAP()

BOOL CFlowGraphTokensCtrl::Create(DWORD dwStyle, const CRect& rc, CWnd* pParentWnd, UINT nID)
{
	__super::Create(nullptr, nullptr, dwStyle, rc, pParentWnd, nID);
	Init(nID);
	return TRUE;
}

void CFlowGraphTokensCtrl::Init(int nID)
{
	m_pGroup = m_pTaskPanel->AddGroup(nID);
	m_pGroup->SetCaption(_T("Graph Tokens"));
	m_pGroup->SetItemLayout(xtpTaskItemLayoutDefault);
	m_graphProps.Create(WS_CHILD | WS_VISIBLE, CRect(0, 0, 100, 100), this, IDC_GRAPH_PROPERTIES);
	m_graphProps.ModifyStyleEx(0, WS_EX_CLIENTEDGE);
	m_graphProps.SetParent(m_pTaskPanel);
	m_graphProps.SetItemHeight(16);
	m_graphProps.SetFlags(m_graphProps.GetFlags() | CPropertyCtrl::F_READ_ONLY);
	m_pPropItem = m_pGroup->AddControlItem(m_graphProps.GetSafeHwnd());
	FillProps();
	ResizeProps(true);
	m_pTaskPanel->ExpandGroup(m_pGroup, TRUE);
}

void CFlowGraphTokensCtrl::SetGraph(CHyperGraph* pGraph)
{
	m_pGraph = pGraph && pGraph->IsFlowGraph() ? static_cast<CHyperFlowGraph*>(pGraph) : nullptr;
	if (m_pGraph)
		FillProps();
	else
	{
		m_graphProps.RemoveAllItems();
		ResizeProps(true);
	}
}

void CFlowGraphTokensCtrl::FillProps()
{
	if (!m_pGraph)
		return;
	CVarBlockPtr pVarBlock = new CVarBlock;
	if (IFlowGraph* pFlowGraph = m_pGraph->GetIFlowGraph())
	{
		for (size_t i = 0; i < pFlowGraph->GetGraphTokenCount(); ++i)
		{
			if (const IFlowGraph::SGraphToken* pToken = pFlowGraph->GetGraphToken(i))
				pVarBlock->AddVariable(CreateVariable(pToken->name.c_str(), pToken->type), pToken->name.c_str());
		}
	}
	m_graphProps.RemoveAllItems();
	m_graphProps.AddVarBlock(pVarBlock);
	ResizeProps(pVarBlock->IsEmpty());
}

void CFlowGraphTokensCtrl::ResizeProps(bool bHide)
{
	CRect rect;
	m_pTaskPanel->GetClientRect(rect);
	m_graphProps.SetWindowPos(nullptr, 0, 0, rect.right, m_graphProps.GetVisibleHeight() + 5, SWP_NOMOVE);
	m_pPropItem->SetControlHandle(m_graphProps.GetSafeHwnd());
	m_pPropItem->SetVisible(!bHide);
	m_pTaskPanel->Reposition(false);
}

void CFlowGraphTokensCtrl::UpdateGraphProperties(CHyperGraph* pGraph)
{
	if (!m_bUpdate && pGraph && pGraph->IsFlowGraph() && static_cast<CHyperFlowGraph*>(pGraph) == m_pGraph)
		FillProps();
}

CSmartVariableEnum<CString> CFlowGraphTokensCtrl::CreateVariable(const char* name, EFlowDataTypes type)
{
	CSmartVariableEnum<CString> variable;
	variable->SetDescription(name);
	const int index = static_cast<int>(type);
	variable->Set(index >= 0 && index < static_cast<int>(CRY_ARRAY_COUNT(graphTokenTypeNames)) ? graphTokenTypeNames[index] : "");
	return variable;
}
