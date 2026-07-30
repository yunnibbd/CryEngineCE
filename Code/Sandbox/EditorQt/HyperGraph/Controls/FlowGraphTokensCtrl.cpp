// Copyright 2012-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "FlowGraphTokensCtrl.h"

#include "HyperGraphEditorWnd.h"
#include "QT/Widgets/QVarBlockPropertyTree.h"

#include <QVBoxLayout>

namespace
{
const char* const graphTokenTypeNames[] = { "Void", "Int", "Float", "EntityId", "Vec3", "String", "Bool" };
}

CFlowGraphTokensCtrl::CFlowGraphTokensCtrl(CHyperGraphDialog*, QWidget* pWidgetParent)
	: QWidget(pWidgetParent)
{
	auto* pLayout = new QVBoxLayout(this);
	pLayout->setContentsMargins(0, 0, 0, 0);
	m_pPropertyTree = new QVarBlockPropertyTree(this);
	m_pPropertyTree->SetReadOnly(true);
	pLayout->addWidget(m_pPropertyTree);
	FillProps();
	setVisible(false);
}

void CFlowGraphTokensCtrl::SetGraph(CHyperGraph* pGraph)
{
	m_pGraph = pGraph && pGraph->IsFlowGraph() ? static_cast<CHyperFlowGraph*>(pGraph) : nullptr;
	if (m_pGraph)
		FillProps();
	else
	{
		m_pPropertyTree->Clear();
		setVisible(false);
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
	setVisible(!pVarBlock->IsEmpty());
}

void CFlowGraphTokensCtrl::UpdateGraphProperties(CHyperGraph* pGraph)
{
	if (pGraph && pGraph->IsFlowGraph() && static_cast<CHyperFlowGraph*>(pGraph) == m_pGraph)
		FillProps();
}

CSmartVariableEnum<string> CFlowGraphTokensCtrl::CreateVariable(const char* name, EFlowDataTypes type)
{
	CSmartVariableEnum<string> variable;
	variable->SetDescription(name);
	const int index = static_cast<int>(type);
	variable->Set(index >= 0 && index < static_cast<int>(CRY_ARRAY_COUNT(graphTokenTypeNames)) ? graphTokenTypeNames[index] : "");
	return variable;
}
