// Copyright 2012-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "FlowGraphTokensCtrl.h"

#include "HyperGraphEditorWnd.h"
#include "QT/Widgets/QVarBlockPropertyTree.h"

#include <QMfcApp/qwinwidget.h>

#include <QVBoxLayout>

namespace
{
const char* const graphTokenTypeNames[] = { "Void", "Int", "Float", "EntityId", "Vec3", "String", "Bool" };
}

CFlowGraphTokensCtrl::CFlowGraphTokensCtrl(CHyperGraphDialog*, CXTPTaskPanel* pPanel)
	: QWidget(nullptr)
	, m_pTaskPanel(pPanel)
{}

CFlowGraphTokensCtrl::~CFlowGraphTokensCtrl()
{
	if (m_pHost)
	{
		setParent(nullptr);
		delete m_pHost;
		m_pHost = nullptr;
	}
}

BOOL CFlowGraphTokensCtrl::Create(DWORD, const CRect&, CWnd*, UINT nID)
{
	m_pHost = new QWinWidget(m_pTaskPanel);
	auto* pHostLayout = new QVBoxLayout(m_pHost);
	pHostLayout->setContentsMargins(0, 0, 0, 0);
	pHostLayout->addWidget(this);
	m_pHost->show();
	Init(nID);
	return TRUE;
}

void CFlowGraphTokensCtrl::Init(int nID)
{
	m_pGroup = m_pTaskPanel->AddGroup(nID);
	m_pGroup->SetCaption(_T("Graph Tokens"));
	m_pGroup->SetItemLayout(xtpTaskItemLayoutDefault);
	auto* pLayout = new QVBoxLayout(this);
	pLayout->setContentsMargins(0, 0, 0, 0);
	m_pPropertyTree = new QVarBlockPropertyTree(this);
	m_pPropertyTree->SetReadOnly(true);
	pLayout->addWidget(m_pPropertyTree);
	m_pPropItem = m_pGroup->AddControlItem(reinterpret_cast<HWND>(m_pHost->winId()));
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
		m_pPropertyTree->Clear();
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
	m_pPropertyTree->SetVarBlock(pVarBlock);
	ResizeProps(pVarBlock->IsEmpty());
}

void CFlowGraphTokensCtrl::ResizeProps(bool bHide)
{
	CRect rect;
	m_pTaskPanel->GetClientRect(rect);
	m_pHost->resize(rect.right, m_pPropertyTree->GetVisibleHeight() + 5);
	m_pPropItem->SetControlHandle(reinterpret_cast<HWND>(m_pHost->winId()));
	m_pPropItem->SetVisible(!bHide);
	m_pTaskPanel->Reposition(false);
}

void CFlowGraphTokensCtrl::UpdateGraphProperties(CHyperGraph* pGraph)
{
	if (pGraph && pGraph->IsFlowGraph() && static_cast<CHyperFlowGraph*>(pGraph) == m_pGraph)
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
