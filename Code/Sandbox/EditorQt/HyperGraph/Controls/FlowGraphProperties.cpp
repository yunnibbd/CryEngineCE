// Copyright 2006-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "FlowGraphProperties.h"

#include "HyperGraph/FlowGraph.h"
#include "HyperGraphEditorWnd.h"
#include "QT/Widgets/QVarBlockPropertyTree.h"

#include <QLabel>
#include <QTextEdit>
#include <QVBoxLayout>

#define IDC_NODE_INFO 4

CHGGraphPropsPanel::CHGGraphPropsPanel(CHyperGraphDialog* pParent, QWidget* pWidgetParent)
	: QWidget(pWidgetParent)
	, m_pParent(pParent)
{
	auto* pLayout = new QVBoxLayout(this);
	pLayout->setContentsMargins(0, 0, 0, 0);
	m_pPropertyTree = new QVarBlockPropertyTree(this);
	m_pPropertyTree->SetUpdateCallback([this](IVariable* pVariable) { OnVarChange(pVariable); });
	pLayout->addWidget(m_pPropertyTree);
	m_varEnabled->SetDescription(_T("Enable/Disable the FlowGraph"));

	m_varMultiPlayer->SetDescription(_T("MultiPlayer Option of the FlowGraph (Default: ServerOnly)"));
	m_varMultiPlayer->AddEnumItem("ServerOnly", (int) CHyperFlowGraph::eMPT_ServerOnly);
	m_varMultiPlayer->AddEnumItem("ClientOnly", (int) CHyperFlowGraph::eMPT_ClientOnly);
	m_varMultiPlayer->AddEnumItem("ClientServer", (int) CHyperFlowGraph::eMPT_ClientServer);

	setVisible(false);
}

void CHGGraphPropsPanel::SetGraph(CHyperGraph* pGraph)
{
	if (pGraph && pGraph->IsFlowGraph())
	{
		m_pGraph = static_cast<CHyperFlowGraph*>(pGraph);
	}
	else
	{
		m_pGraph = nullptr;
	}

	if (m_pGraph)
	{
		FillProps();
	}
	else
	{
		m_pPropertyTree->Clear();
		setVisible(false);
	}
}

void CHGGraphPropsPanel::FillProps()
{
	if (!m_pGraph)
		return;

	m_pPropertyTree->SetUpdatesEnabled(false);
	m_varEnabled = m_pGraph->IsEnabled();
	m_varMultiPlayer = m_pGraph->GetMPType();
	m_pPropertyTree->SetUpdatesEnabled(true);

	CVarBlockPtr pVB = new CVarBlock;
	if (m_pGraph->GetAIAction() == 0)
	{
		pVB->AddVariable(m_varEnabled, "Enabled");
		pVB->AddVariable(m_varMultiPlayer, "MultiPlayer Options");
	}

	m_pPropertyTree->SetVarBlock(pVB);

	setVisible(!pVB->IsEmpty());
}

void CHGGraphPropsPanel::OnVarChange(IVariable* pVar)
{
	assert(m_pGraph != 0);
	m_pGraph->SetEnabled(m_varEnabled);
	m_pGraph->SetMPType((CHyperFlowGraph::EMultiPlayerType) (int) m_varMultiPlayer);

	m_bUpdate = true;
	m_pParent->UpdateGraphProperties(m_pGraph);
	m_bUpdate = false;
}

void CHGGraphPropsPanel::UpdateGraphProperties(CHyperGraph* pGraph)
{
	if (m_bUpdate)
		return;

	if (pGraph && pGraph->IsFlowGraph())
	{
		CHyperFlowGraph* pFG = static_cast<CHyperFlowGraph*>(pGraph);
		if (pFG == m_pGraph)
		{
			FillProps();
		}
	}
}


////////////////////////////////////////////////////////////////////////////////


CHGSelNodeInfoPanel::CHGSelNodeInfoPanel(CHyperGraphDialog* pParent, QWidget* pWidgetParent)
	: QWidget(pWidgetParent)
	, m_pParent(pParent)
{
	auto* pLayout = new QVBoxLayout(this);
	pLayout->setContentsMargins(0, 0, 0, 0);
	m_pInfoLabel = new QLabel(tr("No Node selected."), this);
	pLayout->addWidget(m_pInfoLabel);
	m_pDescriptionLabel = new QLabel(tr("Description:"), this);
	pLayout->addWidget(m_pDescriptionLabel);
	m_pNodeDescription = new QTextEdit(this);
	m_pNodeDescription->setReadOnly(true);
	m_pNodeDescription->setFixedHeight(60);
	pLayout->addWidget(m_pNodeDescription);
	m_pDescriptionLabel->setVisible(false);
	m_pNodeDescription->setVisible(false);
}

void CHGSelNodeInfoPanel::SetNodeInfo(std::vector<CHyperNode*>& nodes)
{
	m_pDescriptionLabel->setVisible(false);
	m_pNodeDescription->setVisible(false);

	if (nodes.size() < 1)
	{
		m_pInfoLabel->setText(tr("No Node selected."));
	}
	else if (nodes.size() > 1)
	{
		m_pInfoLabel->setText(tr("Multiple Nodes selected."));
	}
	else // (nodes.size() == 1)
	{
		CHyperNode* pNode = nodes[0];
		if (pNode)
		{
			m_pInfoLabel->setText(QString::fromUtf8(pNode->GetInfoAsString()));

			m_pNodeDescription->setPlainText(QString::fromUtf8(pNode->GetDescription()));
			m_pDescriptionLabel->setVisible(true);
			m_pNodeDescription->setVisible(true);
		}
		else
		{
			m_pInfoLabel->setText(tr("No info available."));
		}
	}
}
