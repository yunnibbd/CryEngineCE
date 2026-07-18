// Copyright 2006-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "FlowGraphProperties.h"

#include "HyperGraph/FlowGraph.h"
#include "HyperGraphEditorWnd.h"
#include "QT/Widgets/QVarBlockPropertyTree.h"

#include <QMfcApp/qwinwidget.h>

#include <QTextEdit>
#include <QVBoxLayout>

#define IDC_NODE_INFO 4

CHGGraphPropsPanel::CHGGraphPropsPanel(CHyperGraphDialog* pParent, CXTPTaskPanel* pPanel)
	: QWidget(nullptr)
	, m_pParent(pParent)
	, m_pTaskPanel(pPanel)
{}

CHGGraphPropsPanel::~CHGGraphPropsPanel()
{
	if (m_pHost)
	{
		setParent(nullptr);
		delete m_pHost;
		m_pHost = nullptr;
	}
}

BOOL CHGGraphPropsPanel::Create(DWORD, const CRect&, CWnd*, UINT nID)
{
	m_pHost = new QWinWidget(m_pTaskPanel);
	auto* pHostLayout = new QVBoxLayout(m_pHost);
	pHostLayout->setContentsMargins(0, 0, 0, 0);
	pHostLayout->addWidget(this);
	m_pHost->show();
	Init(nID);
	return TRUE;
}

void CHGGraphPropsPanel::Init(int nID)
{
	m_pGroup = m_pTaskPanel->AddGroup(nID);
	m_pGroup->SetCaption(_T("Graph Properties"));
	m_pGroup->SetItemLayout(xtpTaskItemLayoutDefault);

	auto* pLayout = new QVBoxLayout(this);
	pLayout->setContentsMargins(0, 0, 0, 0);
	m_pPropertyTree = new QVarBlockPropertyTree(this);
	m_pPropertyTree->SetUpdateCallback([this](IVariable* pVariable) { OnVarChange(pVariable); });
	pLayout->addWidget(m_pPropertyTree);
	m_pPropItem = m_pGroup->AddControlItem(reinterpret_cast<HWND>(m_pHost->winId()));

	m_varEnabled->SetDescription(_T("Enable/Disable the FlowGraph"));

	m_varMultiPlayer->SetDescription(_T("MultiPlayer Option of the FlowGraph (Default: ServerOnly)"));
	m_varMultiPlayer->AddEnumItem("ServerOnly", (int) CHyperFlowGraph::eMPT_ServerOnly);
	m_varMultiPlayer->AddEnumItem("ClientOnly", (int) CHyperFlowGraph::eMPT_ClientOnly);
	m_varMultiPlayer->AddEnumItem("ClientServer", (int) CHyperFlowGraph::eMPT_ClientServer);

	ResizeProps(true);
	m_pTaskPanel->ExpandGroup(m_pGroup, TRUE);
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
		ResizeProps(true);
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

	ResizeProps(pVB->IsEmpty());
}

void CHGGraphPropsPanel::ResizeProps(bool bHide)
{
	bool bWasExpanded = m_pTaskPanel->IsGroupExpanded(m_pGroup);
	m_pTaskPanel->ExpandGroup(m_pGroup, FALSE);

	CRect rc;
	m_pTaskPanel->GetClientRect(rc);
	// Resize to fit properties.
	const int h = m_pPropertyTree->GetVisibleHeight();
	m_pHost->resize(rc.right, h + 5);
	m_pPropItem->SetControlHandle(reinterpret_cast<HWND>(m_pHost->winId()));
	m_pPropItem->SetVisible(!bHide);
	m_pTaskPanel->Reposition(false);

	m_pTaskPanel->ExpandGroup(m_pGroup, bWasExpanded);
}

void CHGGraphPropsPanel::OnVarChange(IVariable* pVar)
{
	assert(m_pGraph != 0);
#if 0
	CString val;
	pVar->Get(val);
	CryLogAlways("Var %s changed to %s", pVar->GetName(), val.GetString());
#endif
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


CHGSelNodeInfoPanel::CHGSelNodeInfoPanel(CHyperGraphDialog* pParent, CXTPTaskPanel* pPanel)
	: QWidget(nullptr)
	, m_pParent(pParent)
	, m_pTaskPanel(pPanel)
{
}

CHGSelNodeInfoPanel::~CHGSelNodeInfoPanel()
{
	if (m_pHost)
	{
		setParent(nullptr);
		delete m_pHost;
		m_pHost = nullptr;
	}
}

BOOL CHGSelNodeInfoPanel::Create(DWORD, const CRect&, CWnd*, UINT nID)
{
	m_pHost = new QWinWidget(m_pTaskPanel);
	auto* pHostLayout = new QVBoxLayout(m_pHost);
	pHostLayout->setContentsMargins(0, 0, 0, 0);
	pHostLayout->addWidget(this);
	m_pHost->show();
	Init(nID);
	return TRUE;
}

void CHGSelNodeInfoPanel::Init(int nID)
{
	m_pGroup = m_pTaskPanel->AddGroup(nID);
	m_pGroup->SetCaption(_T("Selected Node Info"));
	m_pGroup->SetItemLayout(xtpTaskItemLayoutDefault);

	m_pInfoItem = m_pGroup->AddLinkItem(IDC_NODE_INFO);
	m_pInfoItem->SetCaption("No Node selected.");
	m_pInfoItem->SetType(xtpTaskItemTypeText);

	m_pDescTitleHeaderItem = m_pGroup->AddTextItem(_T("Description:"));
	auto* pLayout = new QVBoxLayout(this);
	pLayout->setContentsMargins(0, 0, 0, 0);
	m_pNodeDescription = new QTextEdit(this);
	m_pNodeDescription->setReadOnly(true);
	m_pNodeDescription->setFixedHeight(60);
	pLayout->addWidget(m_pNodeDescription);
	m_pDescItem = m_pGroup->AddControlItem(reinterpret_cast<HWND>(m_pHost->winId()));
	m_pDescItem->SetVisible(false);
	m_pDescTitleHeaderItem->SetVisible(false);

	m_pTaskPanel->ExpandGroup(m_pGroup, true);
}

void CHGSelNodeInfoPanel::SetNodeInfo(std::vector<CHyperNode*>& nodes)
{
	m_pDescItem->SetVisible(false);
	m_pDescTitleHeaderItem->SetVisible(false);

	if (nodes.size() < 1)
	{
		m_pInfoItem->SetCaption("No Node selected.");
	}
	else if (nodes.size() > 1)
	{
		m_pInfoItem->SetCaption("Multiple Nodes selected.");
	}
	else // (nodes.size() == 1)
	{
		CHyperNode* pNode = nodes[0];
		if (pNode)
		{
			m_pInfoItem->SetCaption(pNode->GetInfoAsString());

			m_pNodeDescription->setPlainText(QString::fromUtf8(pNode->GetDescription()));
			m_pDescItem->SetVisible(true);
			m_pDescTitleHeaderItem->SetVisible(true);
		}
		else
		{
			m_pInfoItem->SetCaption("No info available.");
		}
	}
}
