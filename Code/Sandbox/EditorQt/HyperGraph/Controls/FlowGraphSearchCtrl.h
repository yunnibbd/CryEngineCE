// Copyright 2006-2021 Crytek GmbH / Crytek Group. All rights reserved.


#pragma once

#include "HyperGraph/FlowGraph.h"

#include <QTreeWidget>
#include <QWidget>
#include <deque>

class QCheckBox;
class QComboBox;
class CFlowGraphSearchResultsCtrl;
class CHyperGraphDialog;


class CFlowGraphSearchOptions
{
public:
	enum EFindLocation
	{
		eFL_Current = 0,
		eFL_AIActions,
		eFL_CustomActions,
		eFL_Entities,
		eFL_All
	};

	enum EFindSpecial
	{
		eFLS_None = 0,
		eFLS_NoEntity,
		eFLS_NoLinks,
		eFLS_Approved,
		eFLS_Advanced,
		eFLS_Debug,
		//eFLS_Legacy,
		//eFLS_WIP,
		//eFLS_NoCategory,
		eFLS_Obsolete,
	};

public:
	static CFlowGraphSearchOptions* GetSearchOptions();

	void                            Serialize(bool bLoading); // serialize to/from registry

public:
	BOOL        m_bIncludePorts{ FALSE };
	BOOL        m_bIncludeValues{ FALSE };
	BOOL        m_bIncludeEntities{ FALSE };
	BOOL        m_bIncludeIDs{ FALSE };
	BOOL        m_bExactMatch{ FALSE };
	string      m_strFind;
	int         m_LookinIndex{ eFL_Current };
	int         m_findSpecial{ eFLS_None };

	std::deque<string> m_lstFindHistory;

protected:
	CFlowGraphSearchOptions();
	CFlowGraphSearchOptions(const CFlowGraphSearchOptions&);
};

//////////////////////////////////////////////////////////////////////////
class CFlowGraphSearchCtrl : public QWidget
{
public:
	explicit CFlowGraphSearchCtrl(CHyperGraphDialog* pDialog, QWidget* pParent = nullptr);

	// called from CHyperGraphDialog...
	void SetResultsCtrl(CFlowGraphSearchResultsCtrl* pCtrl);
	void FocusSearchInput();

	void Find(const string& searchString, bool bSetTextOnly = false, bool bSelectFirst = false, bool bTempExactMatch = false);

	struct Result
	{
		Result(CHyperFlowGraph* pGraph, HyperNodeID nodeId, const string& context)
		{
			m_pGraph = pGraph;
			m_nodeId = nodeId;
			m_context = context;
		}
		CHyperFlowGraph* m_pGraph;
		HyperNodeID      m_nodeId;
		string           m_context;
	};
	typedef std::vector<Result> ResultVec;

protected:
	void UpdateOptions();
	void SyncOptionsFromUi();
	void SyncUiFromOptions();
	void DoTheFind(ResultVec& vec);
	void FindAll(bool bSelectFirst = false);

protected:
	QComboBox*                   m_pLookIn = nullptr;
	QComboBox*                   m_pFind = nullptr;
	QComboBox*                   m_pSpecial = nullptr;
	QCheckBox*                   m_pIncludePorts = nullptr;
	QCheckBox*                   m_pIncludeValues = nullptr;
	QCheckBox*                   m_pIncludeEntities = nullptr;
	QCheckBox*                   m_pIncludeIds = nullptr;
	CFlowGraphSearchResultsCtrl* m_pResultsCtrl;
	CHyperGraphDialog*           m_pDialog;
};

class CFlowGraphSearchResultsCtrl : public QTreeWidget
{
public:
	explicit CFlowGraphSearchResultsCtrl(CHyperGraphDialog* pDialog, QWidget* pParent = nullptr);

	void SetResults(const CFlowGraphSearchCtrl::ResultVec& results);
	void SelectFirstResult();
	void ShowSelectedResult();

protected:
	CHyperGraphDialog* m_pDialog;
};
