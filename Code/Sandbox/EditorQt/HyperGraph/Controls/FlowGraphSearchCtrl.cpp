// Copyright 2006-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "FlowGraphSearchCtrl.h"

#include <CryAISystem/IAIAction.h>
#include "Util/CryMemFile.h"          // CCryMemFile

#include "HyperGraph/FlowGraphManager.h"
#include "HyperGraph/FlowGraphHelpers.h"
#include "HyperGraph/FlowGraphNode.h"
#include "HyperGraph/Nodes/CommentNode.h"
#include "HyperGraphEditorWnd.h"
#include "IEditorImpl.h"

#include "Objects/EntityObject.h"

#include <QCheckBox>
#include <QComboBox>
#include <QFormLayout>
#include <QHash>
#include <QHeaderView>
#include <QKeyEvent>
#include <QLineEdit>
#include <QPushButton>
#include <QTreeWidgetItem>
#include <QVBoxLayout>

#define MAX_HISTORY_ENTRIES 20

CFlowGraphSearchOptions* CFlowGraphSearchOptions::GetSearchOptions()
{
	static CFlowGraphSearchOptions options;
	return &options;
}

CFlowGraphSearchOptions::CFlowGraphSearchOptions(const CFlowGraphSearchOptions& other)
{
	assert(0);
}

CFlowGraphSearchOptions::CFlowGraphSearchOptions()
{
	this->m_strFind = "";
	this->m_bIncludePorts = FALSE;
	this->m_bIncludeValues = FALSE;
	this->m_bIncludeEntities = FALSE;
	this->m_bIncludeIDs = FALSE;
	this->m_bExactMatch = FALSE;      // not serialized!
	this->m_LookinIndex = eFL_Current;
	this->m_findSpecial = eFLS_None;
}

void CFlowGraphSearchOptions::Serialize(bool bLoading)
{
	CXTRegistryManager regMgr;
	CString str;
	const CString strSection = _T("FlowGraphSearchHistory");

	if (!bLoading)
	{
		regMgr.WriteProfileInt(strSection, _T("IncludePorts"), m_bIncludePorts);
		regMgr.WriteProfileInt(strSection, _T("IncludeValues"), m_bIncludeValues);
		regMgr.WriteProfileInt(strSection, _T("IncludeEntities"), m_bIncludeEntities);
		regMgr.WriteProfileInt(strSection, _T("IncludeIDs"), m_bIncludeIDs);
		regMgr.WriteProfileInt(strSection, _T("LookIn"), m_LookinIndex);
		regMgr.WriteProfileInt(strSection, _T("Special"), m_findSpecial);
		regMgr.WriteProfileString(strSection, _T("LastFind"), m_strFind);
		regMgr.WriteProfileInt(strSection, _T("Count"), m_lstFindHistory.GetCount());
		POSITION pos = m_lstFindHistory.GetHeadPosition();
		int i = 0;
		while (pos)
		{
			str.Format(_T("Item%i"), i);
			regMgr.WriteProfileString(strSection, str, m_lstFindHistory.GetNext(pos));
			++i;
		}
	}
	else
	{
		m_bIncludePorts = regMgr.GetProfileInt(strSection, _T("IncludePorts"), FALSE);
		m_bIncludeValues = regMgr.GetProfileInt(strSection, _T("IncludeValues"), FALSE);
		m_bIncludeEntities = regMgr.GetProfileInt(strSection, _T("IncludeEntities"), FALSE);
		m_bIncludeIDs = regMgr.GetProfileInt(strSection, _T("IncludeIDs"), FALSE);
		m_strFind = regMgr.GetProfileString(strSection, _T("LastFind"), "");
		m_lstFindHistory.RemoveAll();
		m_LookinIndex = regMgr.GetProfileInt(strSection, _T("LookIn"), eFL_Current);
		m_findSpecial = regMgr.GetProfileInt(strSection, _T("Special"), eFLS_None);
		int count = regMgr.GetProfileInt(strSection, _T("Count"), 0);
		for (int i = 0; i < count; ++i)
		{
			str.Format(_T("Item%i"), i);
			CString item = regMgr.GetProfileString(strSection, str, "");
			if (item.IsEmpty())
				break;
			m_lstFindHistory.AddTail(item);
		}
	}
}

namespace
{
enum
{
	SearchResultItemType = QTreeWidgetItem::UserType + 1
};

QString ToQString(const CString& value)


{
	return QString::fromLocal8Bit(value.GetString());
}

CString ToCString(const QString& value)


{
	return CString(value.toLocal8Bit().constData());
}

void AddComboHistory(QComboBox& combo, const CString& text, CStringList& history)


{
	if (text.IsEmpty())
		return;

	const QString itemText = ToQString(text);
	if (combo.findText(itemText) < 0)
	{
		combo.insertItem(0, itemText);
		history.AddHead(text);
		while (history.GetCount() > MAX_HISTORY_ENTRIES)
			history.RemoveTail();
		while (combo.count() > MAX_HISTORY_ENTRIES)
			combo.removeItem(combo.count() - 1);
	}
}

void RestoreCombo(QComboBox& combo, CStringList& history)


{
	POSITION position = history.GetHeadPosition();
	int count = 0;
	while (position && count < MAX_HISTORY_ENTRIES)
	{
		combo.addItem(ToQString(history.GetNext(position)));
		++count;
	}
}

const CString& GetFlowGraphName(CHyperFlowGraph* pGraph)


{
	static CString name;
	CEntityObject* pEntity = pGraph->GetEntity();
	IAIAction* pAiAction = pGraph->GetAIAction();
	name = pGraph->GetGroupName();
	if (!name.IsEmpty())
		name += ":";
	if (pEntity)
	{
		name += pEntity->GetName();
	}
	else if (pAiAction)
	{
		name += pAiAction->GetName();
	}
	else
	{
		name += pGraph->GetName();
	}
	return name;
}

class CFlowGraphSearchResultItem final : public QTreeWidgetItem
{
public:
	CFlowGraphSearchResultItem(QTreeWidgetItem* pParent, CHyperFlowGraph* pGraph, HyperNodeID nodeId, const CString& context)
		: QTreeWidgetItem(pParent, SearchResultItemType)
		, m_pGraph(pGraph)
		, m_nodeId(nodeId)
	{
		CHyperNode* pNode = static_cast<CHyperNode*>(pGraph->FindNode(nodeId));
		if (pNode)
		{
			CString node = pNode->GetTitle();
			node.AppendFormat("  (ID=%d)", nodeId);
			setText(1, ToQString(node));
		}
		setText(2, ToQString(context));
	}

	CHyperFlowGraph* m_pGraph = nullptr;
	HyperNodeID m_nodeId = 0;
};
}

CFlowGraphSearchCtrl::CFlowGraphSearchCtrl(CHyperGraphDialog* pDialog, QWidget* pParent)
	: QWidget(pParent)
	, m_pResultsCtrl(nullptr)
	, m_pDialog(pDialog)
{
	auto* pLayout = new QVBoxLayout(this);
	pLayout->setContentsMargins(6, 6, 6, 6);

	auto* pForm = new QFormLayout();
	m_pFind = new QComboBox(this);
	m_pFind->setEditable(true);
	RestoreCombo(*m_pFind, CFlowGraphSearchOptions::GetSearchOptions()->m_lstFindHistory);
	pForm->addRow(tr("Find:"), m_pFind);

	m_pLookIn = new QComboBox(this);
	m_pLookIn->addItems({ tr("Current"), tr("AI Actions"), tr("Custom Actions"), tr("Entities"), tr("All FlowGraphs") });
	pForm->addRow(tr("Look in:"), m_pLookIn);

	m_pSpecial = new QComboBox(this);
	m_pSpecial->addItems({ tr("---"), tr("No Entity"), tr("No Links"), tr("Cat: Approved"),
	                      tr("Cat: Advanced"), tr("Cat: Debug"), tr("Cat: Obsolete") });
	pForm->addRow(tr("Special:"), m_pSpecial);
	pLayout->addLayout(pForm);

	m_pIncludePorts = new QCheckBox(tr("Include ports"), this);
	m_pIncludeValues = new QCheckBox(tr("Include values"), this);
	m_pIncludeEntities = new QCheckBox(tr("Include entities"), this);
	m_pIncludeIds = new QCheckBox(tr("Include IDs"), this);
	pLayout->addWidget(m_pIncludePorts);
	pLayout->addWidget(m_pIncludeValues);
	pLayout->addWidget(m_pIncludeEntities);
	pLayout->addWidget(m_pIncludeIds);

	auto* pFindAll = new QPushButton(tr("Find All"), this);
	pLayout->addWidget(pFindAll);
	pLayout->addStretch();

	connect(pFindAll, &QPushButton::clicked, this, [this]() { FindAll(false); });
	connect(m_pFind->lineEdit(), &QLineEdit::returnPressed, this, [this]() { FindAll(false); });
	connect(m_pLookIn, qOverload<int>(&QComboBox::currentIndexChanged), this, [this](int) { UpdateOptions(); });
	connect(m_pSpecial, qOverload<int>(&QComboBox::currentIndexChanged), this, [this](int) { UpdateOptions(); });
	for (QCheckBox* pCheckBox : { m_pIncludePorts, m_pIncludeValues, m_pIncludeEntities, m_pIncludeIds })
		connect(pCheckBox, &QCheckBox::toggled, this, [this](bool) { SyncOptionsFromUi(); });

	SyncUiFromOptions();
	UpdateOptions();
}

//////////////////////////////////////////////////////////////////////////
uint32 Option2Cat(CFlowGraphSearchOptions::EFindSpecial o)
{
	switch (o)
	{
	case CFlowGraphSearchOptions::eFLS_Approved:
		return EFLN_APPROVED;
	case CFlowGraphSearchOptions::eFLS_Advanced:
		return EFLN_ADVANCED;
	case CFlowGraphSearchOptions::eFLS_Debug:
		return EFLN_DEBUG;
	//case CFlowGraphSearchOptions::eFLS_Legacy:
	//	return EFLN_LEGACY;
	//case CFlowGraphSearchOptions::eFLS_WIP:
	//	return EFLN_WIP;
	case CFlowGraphSearchOptions::eFLS_Obsolete:
		return EFLN_OBSOLETE;
	default:
		return EFLN_DEBUG;
	}
}

//////////////////////////////////////////////////////////////////////////
class CFinder
{
	struct Matcher
	{
		enum Method
		{
			SLOPPY = 0,
			EXACT_MATCH,
		};

		bool operator()(const char* a, const char* b) const
		{
			switch (m)
			{
			default:
			case SLOPPY:
				return strstri(a, b) != 0;
				break;
			case EXACT_MATCH:
				return strcmp(a, b) == 0;
				break;
			}
		}
		Matcher(Method m) : m(m) {}
		Method m;
	};

public:
	CFinder(CFlowGraphSearchOptions* pOptions, CFlowGraphSearchCtrl::ResultVec& resultVec)
		: m_pOptions(pOptions),
		m_resultVec(resultVec),
		m_matcher(pOptions->m_bExactMatch ? Matcher::EXACT_MATCH : Matcher::SLOPPY)
	{
		m_cat = Option2Cat((CFlowGraphSearchOptions::EFindSpecial) m_pOptions->m_findSpecial);
	}

	bool Accept(CHyperFlowGraph* pFG, CHyperNode* pNode, HyperNodeID id)
	{
		switch (m_pOptions->m_LookinIndex)
		{
		case CFlowGraphSearchOptions::eFL_AIActions:
			if (pFG->GetAIAction() == 0)
				return false;
			break;
		case CFlowGraphSearchOptions::eFL_CustomActions:
			if (pFG->GetCustomAction() == 0)
				return false;
			break;
		case CFlowGraphSearchOptions::eFL_Entities:
			if (pFG->GetEntity() == 0)
				return false;
			break;
		}

		const Matcher& matches = m_matcher; // only for nice wording "matches"

		CString context;
		const CString& nodeName = pNode->GetTitle();

		// check if it's an special editor node
		if (pNode->IsEditorSpecialNode())
		{
			if (m_pOptions->m_findSpecial == CFlowGraphSearchOptions::eFLS_None)
			{
				if (matches(nodeName.GetString(), m_pOptions->m_strFind.GetString()) != 0)
				{
					context.Format("%s: %s (ID=%d)", pNode->GetClassName(), nodeName.GetString(), id);
					m_resultVec.push_back(CFlowGraphSearchCtrl::Result(pFG, id, context));
					return true;
				}
			}
			return false;
		}

		// we can be sure it is a normal node.
		CFlowNode* pFlowNode = static_cast<CFlowNode*>(pNode);

		if (m_pOptions->m_findSpecial == CFlowGraphSearchOptions::eFLS_None)
		{
			if (matches(nodeName.GetString(), m_pOptions->m_strFind.GetString()) != 0)
			{
				context.Format("Node: %s (ID=%d)", nodeName.GetString(), id);
				m_resultVec.push_back(CFlowGraphSearchCtrl::Result(pFG, id, context));
			}

			if (m_pOptions->m_bIncludeIDs)
			{
				char ids[32];
				cry_sprintf(ids, "(ID=%d)", id);
				if (matches(ids, m_pOptions->m_strFind.GetString()) != 0)
				{
					context.Format("Node: %s (ID=%d)", nodeName.GetString(), id);
					m_resultVec.push_back(CFlowGraphSearchCtrl::Result(pFG, id, context));
				}
			}

			if (m_pOptions->m_bIncludeEntities)
			{
				CEntityObject* pEntity = pFlowNode->GetEntity();
				if (pEntity != 0 && matches(pEntity->GetName(), m_pOptions->m_strFind.GetString()) != 0)
				{
					context.Format("Entity: %s", pEntity->GetName());
					m_resultVec.push_back(CFlowGraphSearchCtrl::Result(pFG, id, context));
				}
			}

			if (m_pOptions->m_bIncludePorts)
			{
				const CHyperNode::Ports& inputs = *pNode->GetInputs();
				for (int i = 0; i < inputs.size(); ++i)
				{
					if (inputs[i].pVar != 0 && (matches(inputs[i].pVar->GetHumanName(), m_pOptions->m_strFind.GetString()) != 0))
					{
						context.Format("InPort: %s", inputs[i].pVar->GetHumanName());
						m_resultVec.push_back(CFlowGraphSearchCtrl::Result(pFG, id, context));
					}
				}
				const CHyperNode::Ports& outputs = *pNode->GetOutputs();
				for (int i = 0; i < outputs.size(); ++i)
				{
					if (outputs[i].pVar != 0 && (matches(outputs[i].pVar->GetHumanName(), m_pOptions->m_strFind.GetString()) != 0))
					{
						context.Format("OutPort: %s", outputs[i].pVar->GetHumanName());
						m_resultVec.push_back(CFlowGraphSearchCtrl::Result(pFG, id, context));
					}
				}
			}
			if (m_pOptions->m_bIncludeValues)
			{
				// check port values
				CString val;
				CVarBlock* pVarBlock = pNode->GetInputsVarBlock();
				if (pVarBlock != 0)
				{
					for (int i = 0; i < pVarBlock->GetNumVariables(); ++i)
					{
						IVariable* pVar = pVarBlock->GetVariable(i);
						pVar->Get(val);
						if (matches(val.GetString(), m_pOptions->m_strFind.GetString()) != 0)
						{
							context.Format("Value: %s=%s", pVar->GetHumanName(), val.GetString());
							m_resultVec.push_back(CFlowGraphSearchCtrl::Result(pFG, id, context));
						}
					}
					delete pVarBlock;
				}
			}
		}
		else
		{
			// special find (category or NoEntity)
			if (m_pOptions->m_findSpecial == CFlowGraphSearchOptions::eFLS_NoEntity)
			{
				if (pNode->CheckFlag(EHYPER_NODE_ENTITY))
				{
					bool bEntityPortConnected = false;
					if (pNode->GetInputs() && (*pNode->GetInputs())[0].nConnected != 0)
						bEntityPortConnected = true;

					bool valid = (pNode->CheckFlag(EHYPER_NODE_ENTITY_VALID) ||
					              pNode->CheckFlag(EHYPER_NODE_GRAPH_ENTITY) ||
					              pNode->CheckFlag(EHYPER_NODE_GRAPH_ENTITY2) ||
					              bEntityPortConnected);
					if (!valid)
					{
						context.Format("No TargetEntity");
						m_resultVec.push_back(CFlowGraphSearchCtrl::Result(pFG, id, context));
					}
				}
			}
			// special find (NoLinks), not that fast
			else if (m_pOptions->m_findSpecial == CFlowGraphSearchOptions::eFLS_NoLinks)
			{
				bool bConnected = false;
				for (int pass = 0; pass < 2; ++pass)
				{
					CHyperNode::Ports* pPorts = pass == 0 ? pNode->GetInputs() : pNode->GetOutputs();
					for (int i = 0; i < pPorts->size(); ++i)
					{
						if ((*pPorts)[i].nConnected != 0)
						{
							bConnected = true;
							break;
						}
					}
					if (bConnected)
						break;
				}
				if (bConnected == false)
				{
					context.Format("No Links");
					m_resultVec.push_back(CFlowGraphSearchCtrl::Result(pFG, id, context));
				}
			}
			else
			{
				// category
				if (pFlowNode->GetCategory() == m_cat)
				{
					context.Format("Category: %s", pFlowNode->GetCategoryName());
					m_resultVec.push_back(CFlowGraphSearchCtrl::Result(pFG, id, context));
				}
			}
		}
		return false;
	}

protected:
	CFlowGraphSearchOptions*         m_pOptions;
	CFlowGraphSearchCtrl::ResultVec& m_resultVec;
	Matcher                          m_matcher;
	uint32                           m_cat;
};

//////////////////////////////////////////////////////////////////////////
void CFlowGraphSearchCtrl::DoTheFind(ResultVec& vec)
{
	CFlowGraphSearchOptions* pOptions = CFlowGraphSearchOptions::GetSearchOptions();
	CFinder finder(pOptions, vec);

	if (pOptions->m_LookinIndex == CFlowGraphSearchOptions::eFL_Current)
	{
		CHyperFlowGraph* pFG = (CHyperFlowGraph*) m_pDialog->GetGraphView()->GetGraph();
		if (!pFG)
			return;

		IHyperGraphEnumerator* pEnum = pFG->GetNodesEnumerator();
		for (IHyperNode* pINode = pEnum->GetFirst(); pINode != 0; pINode = pEnum->GetNext())
		{
			finder.Accept(pFG, (CHyperNode*) pINode, pINode->GetId());
		}
		pEnum->Release();
	}
	else
	{
		CFlowGraphManager* pFGMgr = GetIEditorImpl()->GetFlowGraphManager();
		size_t numFG = pFGMgr->GetFlowGraphCount();
		for (size_t i = 0; i < numFG; ++i)
		{
			CHyperFlowGraph* pFG = pFGMgr->GetFlowGraph(i);
			IHyperGraphEnumerator* pEnum = pFG->GetNodesEnumerator();
			for (IHyperNode* pINode = pEnum->GetFirst(); pINode != 0; pINode = pEnum->GetNext())
			{
				finder.Accept(pFG, (CHyperNode*) pINode, pINode->GetId());
			}
			pEnum->Release();
		}
	}
}

void CFlowGraphSearchCtrl::FindAll(bool bSelectFirst)
{
	assert(m_pResultsCtrl != 0);

	// update search options
	SyncOptionsFromUi();
	CFlowGraphSearchOptions* pOptions = CFlowGraphSearchOptions::GetSearchOptions();

	// add search string to history
	AddComboHistory(*m_pFind, pOptions->m_strFind, pOptions->m_lstFindHistory);

	// perform search
	ResultVec resultVec;
	DoTheFind(resultVec);

	// update result control
	m_pResultsCtrl->SetResults(resultVec);

	// force showing of results pane if we found something
	m_pDialog->ShowResultsPane(true, resultVec.size() != 0);

	if (bSelectFirst)
	{
		m_pResultsCtrl->SelectFirstResult();
		m_pResultsCtrl->ShowSelectedResult();
	}

	CFlowGraphSearchOptions::GetSearchOptions()->Serialize(false);

	// keep focus if no results
	// if (resultVec.size () == 0)
	//	GotoDlgCtrl(&m_cmbFind);
}

//////////////////////////////////////////////////////////////////////////
void CFlowGraphSearchCtrl::SyncOptionsFromUi()
{
	CFlowGraphSearchOptions* pOptions = CFlowGraphSearchOptions::GetSearchOptions();
	pOptions->m_strFind = ToCString(m_pFind->currentText());
	pOptions->m_LookinIndex = m_pLookIn->currentIndex();
	pOptions->m_findSpecial = m_pSpecial->currentIndex();
	pOptions->m_bIncludePorts = m_pIncludePorts->isChecked();
	pOptions->m_bIncludeValues = m_pIncludeValues->isChecked();
	pOptions->m_bIncludeEntities = m_pIncludeEntities->isChecked();
	pOptions->m_bIncludeIDs = m_pIncludeIds->isChecked();
	pOptions->Serialize(false);
}

void CFlowGraphSearchCtrl::SyncUiFromOptions()
{
	const CFlowGraphSearchOptions* pOptions = CFlowGraphSearchOptions::GetSearchOptions();
	m_pFind->setEditText(ToQString(pOptions->m_strFind));
	m_pLookIn->setCurrentIndex(pOptions->m_LookinIndex);
	m_pSpecial->setCurrentIndex(pOptions->m_findSpecial);
	m_pIncludePorts->setChecked(pOptions->m_bIncludePorts != FALSE);
	m_pIncludeValues->setChecked(pOptions->m_bIncludeValues != FALSE);
	m_pIncludeEntities->setChecked(pOptions->m_bIncludeEntities != FALSE);
	m_pIncludeIds->setChecked(pOptions->m_bIncludeIDs != FALSE);
}

//////////////////////////////////////////////////////////////////////////
void CFlowGraphSearchCtrl::UpdateOptions()
{
	SyncOptionsFromUi();
	const bool enable = CFlowGraphSearchOptions::GetSearchOptions()->m_findSpecial == CFlowGraphSearchOptions::eFLS_None;
	m_pFind->setEnabled(enable);
	m_pIncludePorts->setEnabled(enable);
	m_pIncludeValues->setEnabled(enable);
	m_pIncludeEntities->setEnabled(enable);
	m_pIncludeIds->setEnabled(enable);
}

// called from CHyperGraphDialog...
void CFlowGraphSearchCtrl::SetResultsCtrl(CFlowGraphSearchResultsCtrl* pCtrl)
{
	m_pResultsCtrl = pCtrl;
}

void CFlowGraphSearchCtrl::FocusSearchInput()
{
	m_pFind->setFocus(Qt::ShortcutFocusReason);
	if (m_pFind->lineEdit())
		m_pFind->lineEdit()->selectAll();
}

//////////////////////////////////////////////////////////////////////////
void CFlowGraphSearchCtrl::Find(const CString& searchString, bool bSetTextOnly, bool bSelectFirst, bool bTempExactMatch)
{
	CFlowGraphSearchOptions::GetSearchOptions()->m_strFind = searchString;
	CFlowGraphSearchOptions::GetSearchOptions()->m_bExactMatch = bTempExactMatch ? TRUE : FALSE;
	SyncUiFromOptions();
	UpdateOptions();
	if (bSetTextOnly == false)
	{
		FindAll(bSelectFirst);
	}
	CFlowGraphSearchOptions::GetSearchOptions()->m_bExactMatch = FALSE;
}

//////////////////////////////////////////////////////////////////////////
// CFlowGraphSearchResultsCtrl
//////////////////////////////////////////////////////////////////////////

CFlowGraphSearchResultsCtrl::CFlowGraphSearchResultsCtrl(CHyperGraphDialog* pDialog, QWidget* pParent)
	: QTreeWidget(pParent)
	, m_pDialog(pDialog)
{
	setColumnCount(3);
	setHeaderLabels({ tr("Graph"), tr("Node"), tr("Context") });
	setSelectionMode(QAbstractItemView::SingleSelection);
	setSelectionBehavior(QAbstractItemView::SelectRows);
	setRootIsDecorated(true);
	setUniformRowHeights(true);
	setSortingEnabled(true);
	header()->setSectionsMovable(true);
	header()->setSectionResizeMode(QHeaderView::Interactive);
	header()->resizeSection(0, 180);
	header()->resizeSection(1, 220);
	header()->setStretchLastSection(true);

	connect(this, &QTreeWidget::itemActivated, this, [this](QTreeWidgetItem*, int) { ShowSelectedResult(); });
}

void CFlowGraphSearchResultsCtrl::SetResults(const CFlowGraphSearchCtrl::ResultVec& results)
{
	setUpdatesEnabled(false);
	setSortingEnabled(false);
	clear();

	QHash<QString, QTreeWidgetItem*> graphItems;
	for (const CFlowGraphSearchCtrl::Result& result : results)
	{
		const QString graphName = ToQString(GetFlowGraphName(result.m_pGraph));
		QTreeWidgetItem* pGraphItem = graphItems.value(graphName, nullptr);
		if (!pGraphItem)
		{
			pGraphItem = new QTreeWidgetItem(this);
			pGraphItem->setText(0, graphName);
			setFirstItemColumnSpanned(pGraphItem, true);
			pGraphItem->setFlags(Qt::ItemIsEnabled);
			QFont groupFont = pGraphItem->font(0);
			groupFont.setBold(true);
			pGraphItem->setFont(0, groupFont);
			graphItems.insert(graphName, pGraphItem);
		}
		new CFlowGraphSearchResultItem(pGraphItem, result.m_pGraph, result.m_nodeId, result.m_context);
	}

	expandAll();
	setSortingEnabled(true);
	setUpdatesEnabled(true);
}

void CFlowGraphSearchResultsCtrl::SelectFirstResult()
{
	for (int index = 0; index < topLevelItemCount(); ++index)
	{
		QTreeWidgetItem* pGraphItem = topLevelItem(index);
		if (pGraphItem && pGraphItem->childCount() > 0)
		{
			setCurrentItem(pGraphItem->child(0));
			scrollToItem(pGraphItem->child(0));
			return;
		}
	}
}

//////////////////////////////////////////////////////////////////////////
void CFlowGraphSearchResultsCtrl::ShowSelectedResult()
{
	QTreeWidgetItem* pCurrent = currentItem();
	if (pCurrent && pCurrent->type() == SearchResultItemType)
	{
		auto* pResult = static_cast<CFlowGraphSearchResultItem*>(pCurrent);
		// make sure graph still exists
		CFlowGraphManager* pFGMgr = GetIEditorImpl()->GetFlowGraphManager();
		size_t numFG = pFGMgr->GetFlowGraphCount();
		for (size_t i = 0; i < numFG; ++i)
		{
			CHyperFlowGraph* pGraph = pFGMgr->GetFlowGraph(i);
			if (pGraph == pResult->m_pGraph)
			{
				m_pDialog->SetGraph(pResult->m_pGraph);
				CHyperNode* pNode = static_cast<CHyperNode*>(pResult->m_pGraph->FindNode(pResult->m_nodeId));
				if (pNode)
				{
					m_pDialog->GetGraphView()->ShowAndSelectNode(pNode, true);
				}
				break;
			}
		}
	}
}
