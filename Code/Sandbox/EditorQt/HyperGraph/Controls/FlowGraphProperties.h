// Copyright 2006-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include "HyperGraph/HyperGraph.h"

#include <Util/Variable.h>

#include <QWidget>

class CHyperGraphDialog;
class CXTPTaskPanel;
class CHyperGraph;
class CHyperFlowGraph;
class QVarBlockPropertyTree;
class QWinWidget;
class QTextEdit;

class CHGGraphPropsPanel : public QWidget
{
public:
	CHGGraphPropsPanel(CHyperGraphDialog* pParent, CXTPTaskPanel* pPanel);
	~CHGGraphPropsPanel() override;

	BOOL Create(DWORD dwStyle, const CRect& rc, CWnd* pParentWnd, UINT nID);

	void SetGraph(CHyperGraph* pGraph);
	void UpdateGraphProperties(CHyperGraph* pGraph);

protected:
	void Init(int nID);
	void FillProps();
	void ResizeProps(bool bHide = false);
	void OnVarChange(IVariable* pVar);

protected:
	CHyperFlowGraph*        m_pGraph{ nullptr };
	CHyperGraphDialog*      m_pParent{ nullptr };
	CXTPTaskPanel*          m_pTaskPanel{ nullptr };
	CXTPTaskPanelGroup*     m_pGroup{ nullptr };
	CXTPTaskPanelGroupItem* m_pPropItem{ nullptr };
	QWinWidget*             m_pHost{ nullptr };
	QVarBlockPropertyTree*  m_pPropertyTree{ nullptr };

	CSmartVariable<bool>    m_varEnabled;
	CSmartVariableEnum<int> m_varMultiPlayer;

	bool                    m_bUpdate{ false };
};

////////////////////////////////////////////////////////////////////////////////

class CHGSelNodeInfoPanel : public QWidget
{
public:
	CHGSelNodeInfoPanel(CHyperGraphDialog* pParent, CXTPTaskPanel* pPanel);
	~CHGSelNodeInfoPanel() override;

	BOOL Create(DWORD dwStyle, const CRect& rc, CWnd* pParentWnd, UINT nID);

	void SetNodeInfo(std::vector<CHyperNode*>& nodes);

protected:
	void Init(int nID);

protected:
	CHyperFlowGraph*        m_pGraph{ nullptr };
	CHyperGraphDialog*      m_pParent{ nullptr };
	CXTPTaskPanel*          m_pTaskPanel{ nullptr };
	CXTPTaskPanelGroup*     m_pGroup{ nullptr };
	CXTPTaskPanelItem*      m_pInfoItem{ nullptr };
	CXTPTaskPanelGroupItem* m_pDescTitleHeaderItem{ nullptr };
	CXTPTaskPanelGroupItem* m_pDescItem{ nullptr };
	QWinWidget*             m_pHost{ nullptr };
	QTextEdit*              m_pNodeDescription{ nullptr };
};
