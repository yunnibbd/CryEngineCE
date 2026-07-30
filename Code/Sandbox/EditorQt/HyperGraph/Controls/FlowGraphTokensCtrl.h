// Copyright 2012-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include "HyperGraph/FlowGraph.h"

#include <Util/Variable.h>

#include <QWidget>

class CHyperGraphDialog;
class CHyperGraph;
class QVarBlockPropertyTree;

//! Read-only display of graph tokens in the right-hand properties panel.
class CFlowGraphTokensCtrl : public QWidget
{
public:
	CFlowGraphTokensCtrl(CHyperGraphDialog* pParent, QWidget* pWidgetParent = nullptr);
	void SetGraph(CHyperGraph* pGraph);
	void UpdateGraphProperties(CHyperGraph* pGraph);

protected:
	void FillProps();
	CSmartVariableEnum<string> CreateVariable(const char* name, EFlowDataTypes type);

	CHyperFlowGraph*        m_pGraph = nullptr;
	QVarBlockPropertyTree*  m_pPropertyTree = nullptr;
};
