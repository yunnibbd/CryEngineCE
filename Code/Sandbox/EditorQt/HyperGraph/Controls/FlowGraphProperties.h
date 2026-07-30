// Copyright 2006-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include "HyperGraph/HyperGraph.h"

#include <Util/Variable.h>

#include <QWidget>

class CHyperGraphDialog;
class CHyperGraph;
class CHyperFlowGraph;
class QLabel;
class QVarBlockPropertyTree;
class QTextEdit;

class CHGGraphPropsPanel : public QWidget
{
public:
	CHGGraphPropsPanel(CHyperGraphDialog* pParent, QWidget* pWidgetParent = nullptr);

	void SetGraph(CHyperGraph* pGraph);
	void UpdateGraphProperties(CHyperGraph* pGraph);

protected:
	void FillProps();
	void OnVarChange(IVariable* pVar);

protected:
	CHyperFlowGraph*        m_pGraph{ nullptr };
	CHyperGraphDialog*      m_pParent{ nullptr };
	QVarBlockPropertyTree*  m_pPropertyTree{ nullptr };

	CSmartVariable<bool>    m_varEnabled;
	CSmartVariableEnum<int> m_varMultiPlayer;

	bool                    m_bUpdate{ false };
};

////////////////////////////////////////////////////////////////////////////////

class CHGSelNodeInfoPanel : public QWidget
{
public:
	CHGSelNodeInfoPanel(CHyperGraphDialog* pParent, QWidget* pWidgetParent = nullptr);

	void SetNodeInfo(std::vector<CHyperNode*>& nodes);

protected:
protected:
	CHyperGraphDialog* m_pParent{ nullptr };
	QLabel*            m_pInfoLabel{ nullptr };
	QLabel*            m_pDescriptionLabel{ nullptr };
	QTextEdit*         m_pNodeDescription{ nullptr };
};
