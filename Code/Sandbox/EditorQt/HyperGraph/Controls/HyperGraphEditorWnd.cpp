// Copyright 2005-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "HyperGraphEditorWnd.h"

#include <ILevelSystem.h>
#include <CryAISystem/IAgent.h>
#include <CryAISystem/IAISystem.h>
#include <CryAISystem/IAIAction.h>
#include <CryAction/ICustomActions.h>

#include <CryGame/IGameFramework.h>

#include <CryFlowGraph/IFlowGraphModuleManager.h>

#include "AI/AIManager.h"
#include "UI/UIManager.h"
#include "CustomActions/CustomActionsEditorManager.h"
#include "Material/MaterialFXGraphMan.h"

#include "GameEngine.h"
#include "LogFile.h"

#include "HyperGraph/HyperGraphManager.h"
#include "HyperGraph/FlowGraphManager.h"
#include "HyperGraph/FlowGraph.h"
#include "HyperGraph/FlowGraphNode.h"
#include "HyperGraph/FlowGraphPreferences.h"
#include "HyperGraph/FlowGraphVariables.h"
#include "HyperGraph/FlowGraphModuleManager.h"

#include "HyperGraph/Nodes/CommentNode.h"
#include "HyperGraph/Nodes/CommentBoxNode.h"
#include "HyperGraph/Nodes/BlackBoxNode.h"

#include "HyperGraphEditorNodeList.h"
#include "HyperGraphEditorBridge.h"
#include "FlowGraphProperties.h"
#include "FlowGraphSearchCtrl.h"
#include "FlowGraphDebuggerEditor.h"
#include "FlowGraphModuleDialogs.h"
#include "FlowGraphTokensDialogs.h"
#include "FlowGraphTokensCtrl.h"

#include "QtViewPane.h"
#include "EditorFramework/PersonalizationManager.h"
#include "Dialogs/GenericSelectItemDialog.h"
#include "Dialogs/QStringDialog.h"
#include "Dialogs/QStringDialog.h"
#include "Controls/QuestionDialog.h"
#include "FileDialogs/SystemFileDialog.h"
#include "QT/Widgets/QVarBlockPropertyTree.h"
#include "Util/FileUtil.h"

#include "Objects/EntityObject.h"
#include "Objects/PrefabObject.h"
#include "Commands/CommandManager.h"

#include <QCollapsibleFrame.h>
#include <QAction>
#include <QActionGroup>
#include <QDialogButtonBox>
#include <QFrame>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMenuBar>
#include <QPoint>
#include <QCursor>
#include <QScrollArea>
#include <QSplitter>
#include <QToolBar>
#include <QVBoxLayout>

#define GRAPH_FILE_FILTER                 "Graph XML Files (*.xml)|*.xml"

namespace {
const char* g_EntitiesFolderName = "Entities";
const char* g_AIActionsFolderName = "AI Actions";
const char* g_UIActionsFolderName = "UI Actions";
const char* g_CustomActionsFolderName = "Custom Actions";
const char* g_FGModulesFolderName = "FG Modules";
const char* g_MaterialFXFolderName = "Material FX";

CHyperGraphDialog* GetHyperGraphEditorDialog(bool openIfNeeded)
{
	IPane* pPane = GetIEditorImpl()->FindDockable("Flow Graph");
	if (!pPane && openIfNeeded)
		pPane = GetIEditorImpl()->CreateDockable("Flow Graph");
	if (!pPane)
		return nullptr;

	if (openIfNeeded)
		GetIEditorImpl()->RaiseDockable(pPane);
	return qobject_cast<CHyperGraphDialog*>(pPane->GetWidget());
}

}

CHyperGraphDialog* OpenHyperGraphEditor(IHyperGraph* pGraph)
{
	CHyperGraphDialog* pDialog = GetHyperGraphEditorDialog(true);
	if (!pDialog)
		return nullptr;

	pDialog->SetGraph(static_cast<CHyperGraph*>(pGraph));
	return pDialog;
}

void SetHyperGraphEditorEventProcessing(bool active, bool refreshGraphTree)
{
	if (CHyperGraphDialog* pDialog = GetHyperGraphEditorDialog(false))
		pDialog->SetIgnoreEvents(!active, refreshGraphTree);
}

void SetCurrentHyperGraphInEditor(CHyperGraph* pGraph)
{
	if (CHyperGraphDialog* pDialog = GetHyperGraphEditorDialog(false))
		pDialog->GetGraphView()->SetGraph(pGraph);
}

void OpenHyperGraphTokenEditor()
{
	if (CHyperGraphDialog* pDialog = GetHyperGraphEditorDialog(false))
		pDialog->OpenGraphTokenEditor();
}

void FindHyperGraphTokenUsages(const char* tokenName)
{
	CHyperGraphDialog* pDialog = GetHyperGraphEditorDialog(false);
	if (!pDialog)
		return;

	CFlowGraphSearchCtrl* pSearch = pDialog->GetSearchControl();
	if (!pSearch)
		return;

	CFlowGraphSearchOptions* pOptions = CFlowGraphSearchOptions::GetSearchOptions();
	pOptions->m_bIncludeValues = true;
	pOptions->m_findSpecial = CFlowGraphSearchOptions::eFLS_None;
	pOptions->m_LookinIndex = CFlowGraphSearchOptions::eFL_All;
	pSearch->Find(tokenName, false, false, true);
}

void FindHyperGraphPrefabUsages(const char* prefabName)
{
	CHyperGraphDialog* pDialog = GetHyperGraphEditorDialog(true);
	if (!pDialog)
		return;

	CFlowGraphSearchCtrl* pSearch = pDialog->GetSearchControl();
	if (!pSearch)
		return;

	CFlowGraphSearchOptions* pOptions = CFlowGraphSearchOptions::GetSearchOptions();
	pOptions->m_bIncludeValues = true;
	pOptions->m_findSpecial = CFlowGraphSearchOptions::eFLS_None;
	pOptions->m_LookinIndex = CFlowGraphSearchOptions::eFL_All;
	pSearch->Find(prefabName, false, true, true);
}

bool DetachCurrentHyperGraphAIAction(string& actionName)
{
	CHyperGraphDialog* pDialog = GetHyperGraphEditorDialog(false);
	if (!pDialog)
		return false;

	CHyperGraph* pGraph = pDialog->GetGraphView()->GetGraph();
	IAIAction* pAction = pGraph ? pGraph->GetAIAction() : nullptr;
	if (!pAction)
		return false;

	actionName = pAction->GetName();
	pDialog->GetGraphView()->SetGraph(nullptr);
	return true;
}

bool DetachCurrentHyperGraphCustomAction(string& actionName)
{
	CHyperGraphDialog* pDialog = GetHyperGraphEditorDialog(false);
	if (!pDialog)
		return false;

	CHyperGraph* pGraph = pDialog->GetGraphView()->GetGraph();
	ICustomAction* pAction = pGraph ? pGraph->GetCustomAction() : nullptr;
	if (!pAction)
		return false;

	actionName = pAction->GetCustomActionGraphName();
	pDialog->GetGraphView()->SetGraph(nullptr);
	return true;
}

IFlowGraph* GetCurrentHyperGraphFlowGraph()
{
	CHyperGraphDialog* pDialog = GetHyperGraphEditorDialog(false);
	CHyperGraph* pGraph = pDialog ? pDialog->GetGraphView()->GetGraph() : nullptr;
	return pGraph && pGraph->IsFlowGraph() ? static_cast<CHyperFlowGraph*>(pGraph)->GetIFlowGraph() : nullptr;
}

void CenterHyperGraphViewAroundNode(CFlowNode* pNode)
{
	if (CHyperGraphDialog* pDialog = GetHyperGraphEditorDialog(false))
	{
		if (CHyperGraphView* pView = pDialog->GetGraphView())
		{
			pView->CenterViewAroundNode(pNode, false, 0.95f);
			pView->setFocus(Qt::OtherFocusReason);
		}
	}
}

void ClearHyperGraphEditorBreakpoints()
{
	if (CHyperGraphDialog* pDialog = GetHyperGraphEditorDialog(false))
	{
		pDialog->ClearBreakpoints();
		if (CHyperGraphView* pView = pDialog->GetGraphView())
			pView->InvalidateView(true);
	}
}

void NotifyHyperGraphViewSelectionChanged()
{
	if (CHyperGraphDialog* pDialog = GetHyperGraphEditorDialog(false))
		pDialog->OnViewSelectionChange();
}

void SendHyperGraphEditorCommand(unsigned int commandId)
{
	if (CHyperGraphDialog* pDialog = GetHyperGraphEditorDialog(false))
		pDialog->GetGraphView()->HandleCommand(commandId);
}

//////////////////////////////////////////////////////////////////////////
// CHyperGraphDialog

REGISTER_VIEWPANE_FACTORY(CHyperGraphDialog, "Flow Graph", "Game", true)

//////////////////////////////////////////////////////////////////////////
CHyperGraphDialog::CHyperGraphDialog(QWidget* pParent)
	: CDockableEditor(pParent)
	, m_isTitleBarVisible(true)
	, m_pTitleBar(nullptr)
	, m_pComponentsReportCtrl(nullptr)
	, m_componentsViewMask(EFLN_APPROVED | EFLN_ADVANCED | EFLN_DEBUG)
	, m_pSearchOptionsView(nullptr)
	, m_pSearchResultsCtrl(nullptr)
	, m_pBreakpointsTreeCtrl(nullptr)
	, m_pPropertiesHost(nullptr)
	, m_pPropertiesTree(nullptr)
	, m_pSelectedInputsFrame(nullptr)
	, m_pSelectedNodeInfoFrame(nullptr)
	, m_pGraphPropertiesFrame(nullptr)
	, m_pGraphTokensFrame(nullptr)
	, m_pSelNodeInfo(nullptr)
	, m_pGraphProperties(nullptr)
	, m_pGraphTokens(nullptr)
	, m_pMainSplitter(nullptr)
	, m_pLeftSplitter(nullptr)
	, m_pRightSplitter(nullptr)
	, m_pPlayAction(nullptr)
	, m_pStopAction(nullptr)
	, m_pDebugAction(nullptr)
	, m_pStepAction(nullptr)
	, m_pNavGraph(nullptr)
	, m_bIgnoreObjectEvents(false)
{
	CRY_PROFILE_FUNCTION(PROFILE_LOADING_ONLY);

	GetIEditorImpl()->RegisterNotifyListener(this);
	GetIEditorImpl()->GetObjectManager()->signalObjectsChanged.Connect(this, &CHyperGraphDialog::OnObjectEvent);

	GetIEditorImpl()->GetFlowGraphManager()->AddListener(this);

	m_pFlowGraphDebugger = GetIFlowGraphDebuggerPtr();

	BuildInterface();
}

CHyperGraphDialog::~CHyperGraphDialog()
{
	SavePersonalization();
	CFlowGraphSearchOptions::GetSearchOptions()->Serialize(false);
	m_view.SetPropertyTree(nullptr);

	if (GetIEditorImpl()->GetFlowGraphManager())
		GetIEditorImpl()->GetFlowGraphManager()->RemoveListener(this);

	GetIEditorImpl()->GetObjectManager()->signalObjectsChanged.DisconnectObject(this);
	GetIEditorImpl()->UnregisterNotifyListener(this);
}

void CHyperGraphDialog::SavePersonalization()
{
	CPersonalizationManager* pPersonalizationManager = GetIEditorImpl()->GetPersonalizationManager();
	if (pPersonalizationManager)
	{
		pPersonalizationManager->SetProperty("FlowGraph", "Components Mask", m_componentsViewMask);
		pPersonalizationManager->SetProperty("FlowGraph", "Show Title Bar", m_isTitleBarVisible);
	}
}

void CHyperGraphDialog::LoadPersonalization()
{
	CPersonalizationManager* pPersonalizationManager = GetIEditorImpl()->GetPersonalizationManager();
	if (pPersonalizationManager)
	{
		QVariant qValue;
		qValue = pPersonalizationManager->GetProperty("FlowGraph", "Components Mask");
		m_componentsViewMask = qValue.isValid() ? qValue.toUInt() : (EFLN_APPROVED | EFLN_ADVANCED | EFLN_DEBUG);
		qValue = pPersonalizationManager->GetProperty("FlowGraph", "Show Title Bar");
		m_isTitleBarVisible = qValue.isValid() ? qValue.toBool() : true;
	}
}

void CHyperGraphDialog::BuildInterface()
{
	LoadPersonalization();
	CFlowGraphSearchOptions::GetSearchOptions()->Serialize(true);
	m_view.SetComponentViewMask(m_componentsViewMask);

	auto* pRootLayout = new QVBoxLayout;
	pRootLayout->setContentsMargins(0, 0, 0, 0);
	pRootLayout->setSpacing(0);
	BuildMenusAndToolbar(pRootLayout);

	m_pTitleBar = new QLabel(this);
	m_pTitleBar->setContentsMargins(6, 2, 6, 2);
	m_pTitleBar->setVisible(m_isTitleBarVisible);
	pRootLayout->addWidget(m_pTitleBar);

	m_pMainSplitter = new QSplitter(Qt::Horizontal, this);
	m_pLeftSplitter = new QSplitter(Qt::Vertical, m_pMainSplitter);
	m_pRightSplitter = new QSplitter(Qt::Vertical, m_pMainSplitter);

	CreateRightPane();
	CreateLeftPane();
	m_view.setParent(m_pMainSplitter);
	m_pMainSplitter->insertWidget(1, &m_view);
	m_view.Initialize();
	m_pMainSplitter->setSizes({ 260, 720, 300 });
	m_pLeftSplitter->setSizes({ 420, 260 });
	m_pRightSplitter->setSizes({ 360, 180, 180, 160 });
	pRootLayout->addWidget(m_pMainSplitter, 1);
	SetContent(pRootLayout);
	UpdateTitle(nullptr);
}

void CHyperGraphDialog::BuildMenusAndToolbar(QVBoxLayout* pRootLayout)
{
	auto addAction = [this](QMenu* pMenu, const QString& text, const QKeySequence& shortcut, auto callback)
	{
		QAction* pAction = pMenu->addAction(text);
		pAction->setShortcut(shortcut);
		connect(pAction, &QAction::triggered, this, callback);
		return pAction;
	};

	auto* pMenuBar = new QMenuBar(this);
	QMenu* pFileMenu = pMenuBar->addMenu(tr("File"));
	addAction(pFileMenu, tr("New Graph"), QKeySequence::New, [this]() { OnFileNew(); });
	addAction(pFileMenu, tr("Save All External Graphs"), QKeySequence::Save, [this]() { OnFileSaveAllExternal(); });
	addAction(pFileMenu, tr("Import..."), QKeySequence(), [this]() { OnFileImport(); });
	addAction(pFileMenu, tr("Export..."), QKeySequence(), [this]() { OnFileExport(); });

	QMenu* pEditMenu = pMenuBar->addMenu(tr("Edit"));
	addAction(pEditMenu, tr("Undo"), QKeySequence::Undo, [this]() { OnUndo(); });
	addAction(pEditMenu, tr("Redo"), QKeySequence::Redo, [this]() { OnRedo(); });
	addAction(pEditMenu, tr("Find"), QKeySequence::Find, [this]() { OnFind(); });

	QMenu* pToolsMenu = pMenuBar->addMenu(tr("Tools"));
	addAction(pToolsMenu, tr("Edit Graph Tokens..."), QKeySequence(), [this]() { OnEditGraphTokens(); });
	addAction(pToolsMenu, tr("Edit Module Ports..."), QKeySequence(), [this]() { OnEditModuleInputsOutputs(); });

	QMenu* pDebugMenu = pMenuBar->addMenu(tr("Debug"));
	m_pPlayAction = addAction(pDebugMenu, tr("Play"), QKeySequence(Qt::Key_F5), [this]() { OnPlay(); });
	m_pStopAction = addAction(pDebugMenu, tr("Stop"), QKeySequence(Qt::SHIFT | Qt::Key_F5), [this]() { OnStop(); });
	m_pDebugAction = addAction(pDebugMenu, tr("Enable Debugging"), QKeySequence(), [this]() { OnToggleDebug(); });
	m_pDebugAction->setCheckable(true);
	addAction(pDebugMenu, tr("Erase Debug Display"), QKeySequence(), [this]() { OnEraseDebug(); });
	m_pStepAction = addAction(pDebugMenu, tr("Step"), QKeySequence(Qt::Key_F10), [this]() { OnStep(); });

	pRootLayout->addWidget(pMenuBar);
	auto* pToolBar = new QToolBar(this);
	pToolBar->setIconSize(QSize(16, 16));
	pToolBar->addAction(m_pPlayAction);
	pToolBar->addAction(m_pStopAction);
	pToolBar->addAction(m_pDebugAction);
	pToolBar->addAction(m_pStepAction);
	pRootLayout->addWidget(pToolBar);
}

//////////////////////////////////////////////////////////////////////////
void CHyperGraphDialog::CreateRightPane()
{
	m_pPropertiesHost = new QWidget(m_pRightSplitter);
	auto* pPropertiesLayout = new QVBoxLayout(m_pPropertiesHost);
	pPropertiesLayout->setContentsMargins(0, 0, 0, 0);

	m_pSelectedInputsFrame = new QCollapsibleFrame(QObject::tr("Selected Node Inputs"), m_pPropertiesHost);
	m_pPropertiesTree = new QVarBlockPropertyTree(m_pSelectedInputsFrame);
	m_pSelectedInputsFrame->SetWidget(m_pPropertiesTree);
	m_pSelectedInputsFrame->SetCollapsed(true);
	pPropertiesLayout->addWidget(m_pSelectedInputsFrame);

	m_pSelectedNodeInfoFrame = new QCollapsibleFrame(QObject::tr("Selected Node Info"), m_pPropertiesHost);
	m_pSelNodeInfo = new CHGSelNodeInfoPanel(this, m_pSelectedNodeInfoFrame);
	m_pSelectedNodeInfoFrame->SetWidget(m_pSelNodeInfo);
	pPropertiesLayout->addWidget(m_pSelectedNodeInfoFrame);

	m_pGraphPropertiesFrame = new QCollapsibleFrame(QObject::tr("Graph Properties"), m_pPropertiesHost);
	m_pGraphProperties = new CHGGraphPropsPanel(this, m_pGraphPropertiesFrame);
	m_pGraphPropertiesFrame->SetWidget(m_pGraphProperties);
	pPropertiesLayout->addWidget(m_pGraphPropertiesFrame);

	m_pGraphTokensFrame = new QCollapsibleFrame(QObject::tr("Graph Tokens"), m_pPropertiesHost);
	m_pGraphTokens = new CFlowGraphTokensCtrl(this, m_pGraphTokensFrame);
	m_pGraphTokensFrame->SetWidget(m_pGraphTokens);
	pPropertiesLayout->addWidget(m_pGraphTokensFrame);
	pPropertiesLayout->addStretch();

	m_view.SetPropertyTree(m_pPropertiesTree);

	auto* pPropertiesScroll = new QScrollArea(m_pRightSplitter);
	pPropertiesScroll->setWidgetResizable(true);
	pPropertiesScroll->setFrameShape(QFrame::NoFrame);
	pPropertiesScroll->setWidget(m_pPropertiesHost);
	m_pRightSplitter->addWidget(pPropertiesScroll);

	m_pSearchOptionsView = new CFlowGraphSearchCtrl(this, m_pRightSplitter);
	m_pRightSplitter->addWidget(m_pSearchOptionsView);
	m_pSearchResultsCtrl = new CFlowGraphSearchResultsCtrl(this, m_pRightSplitter);
	m_pRightSplitter->addWidget(m_pSearchResultsCtrl);

	// set the results control for the search control
	m_pSearchOptionsView->SetResultsCtrl(m_pSearchResultsCtrl);

	m_pBreakpointsTreeCtrl = new CBreakpointsTreeCtrl(this, m_pRightSplitter);
	m_pRightSplitter->addWidget(m_pBreakpointsTreeCtrl);
}

void CHyperGraphDialog::CreateLeftPane()
{
	auto* pComponentsHost = new QWidget(m_pLeftSplitter);
	auto* pComponentsLayout = new QVBoxLayout(pComponentsHost);
	pComponentsLayout->setContentsMargins(6, 6, 6, 6);
	pComponentsLayout->addWidget(new QLabel(QObject::tr("Search keyword:"), pComponentsHost));
	auto* pSearchEdit = new QLineEdit(pComponentsHost);
	pSearchEdit->setClearButtonEnabled(true);
	pComponentsLayout->addWidget(pSearchEdit);
	pComponentsLayout->addWidget(new QLabel(QObject::tr("Reference:"), pComponentsHost));
	m_pComponentsReportCtrl = new CHyperGraphComponentsReportCtrl(pComponentsHost);
	m_pComponentsReportCtrl->SetDialog(this);
	m_pComponentsReportCtrl->SetComponentFilterMask(m_componentsViewMask);
	m_pComponentsReportCtrl->Reload();
	pComponentsLayout->addWidget(m_pComponentsReportCtrl, 1);
	QObject::connect(pSearchEdit, &QLineEdit::textChanged, m_pComponentsReportCtrl,
	                 [this](const QString& keyword) { m_pComponentsReportCtrl->SetSearchKeyword(keyword); });
	m_pLeftSplitter->addWidget(pComponentsHost);

	auto* pGraphsHost = new QWidget(m_pLeftSplitter);
	auto* pGraphsLayout = new QVBoxLayout(pGraphsHost);
	pGraphsLayout->setContentsMargins(0, 0, 0, 0);
	m_graphsTreeCtrl.setParent(pGraphsHost);
	pGraphsLayout->addWidget(&m_graphsTreeCtrl);
	m_pLeftSplitter->addWidget(pGraphsHost);
	m_graphsTreeCtrl.EnableMultiSelect(TRUE); // some operations support multiple selected graphs, such as Delete or Disable All
	QObject::connect(&m_graphsTreeCtrl, &QTreeWidget::itemSelectionChanged, &m_graphsTreeCtrl, [this]()
	{
		OnGraphsSelChanged();
	});
	QObject::connect(&m_graphsTreeCtrl, &QTreeWidget::customContextMenuRequested, &m_graphsTreeCtrl, [this](const QPoint&)
	{
		OnGraphsRightClick();
	});
	QObject::connect(&m_graphsTreeCtrl, &QTreeWidget::itemDoubleClicked, &m_graphsTreeCtrl, [this](QTreeWidgetItem*, int)
	{
		OnGraphsDblClick();
	});
	m_graphsTreeCtrl.FullReload();
}

/////////////////////////////////////////////////////////////////////////
void CHyperGraphDialog::OnViewSelectionChange()
{
	if (!m_pPropertiesTree)
		return;

	std::vector<CHyperNode*> nodes;
	m_view.GetSelectedNodes(nodes);
	m_pSelNodeInfo->SetNodeInfo(nodes);

	if (m_pSelectedInputsFrame)
		m_pSelectedInputsFrame->SetCollapsed(false);

}

//////////////////////////////////////////////////////////////////////////
void CHyperGraphDialog::PrepareLevelUnload()
{
	SetGraph(nullptr);
	m_graphsTreeCtrl.PrepareLevelUnload();
	m_graphList.clear();
}

void CHyperGraphDialog::SetGraph(CHyperGraph* pGraph)
{
	if (m_view.GetGraph() == pGraph)
		return;

	m_view.SetGraph(pGraph);
	m_graphsTreeCtrl.SetCurrentGraph(pGraph);
	m_pGraphProperties->SetGraph(pGraph);
	m_pGraphTokens->SetGraph(pGraph);
	UpdateTitle(pGraph);

	// graph navigation history
	if (pGraph != 0)
	{
		std::list<CHyperGraph*>::iterator iter = std::find(m_graphList.begin(), m_graphList.end(), pGraph);
		if (iter != m_graphList.end())
		{
			m_graphIterCur = iter;
		}
		else
		{
			// maximum entry 20
			while (m_graphList.size() > 20)
			{
				m_graphList.pop_front();
			}
			m_graphIterCur = m_graphList.insert(m_graphList.end(), pGraph);
		}
	}
	else
		m_graphIterCur = m_graphList.end();
}

CHyperGraph* CHyperGraphDialog::GetGraph() const
{
	return m_view.GetGraph();
}

//////////////////////////////////////////////////////////////////////////
void CHyperGraphDialog::NewGraph()
{
	CHyperGraph* pGraph = static_cast<CHyperGraph*>(GetIEditorImpl()->GetFlowGraphManager()->CreateGraph());

	if (pGraph)
		pGraph->AddRef();

	SetGraph(pGraph);
}

void CHyperGraphDialog::OnFileNew()
{
	NewGraph();
}

//////////////////////////////////////////////////////////////////////////
void CHyperGraphDialog::OnFileSaveAllExternal()
{
	for (std::list<CHyperGraph*>::iterator iter = m_graphList.begin(); iter != m_graphList.end(); ++iter)
	{
		CHyperGraph* pGraph = *iter;

		if (pGraph->IsFlowGraph())
		{
			CHyperFlowGraph* pFlowGraph = static_cast<CHyperFlowGraph*>(pGraph);
			IFlowGraph::EFlowGraphType type = pFlowGraph->GetIFlowGraph()->GetType();
			const bool bIsEntityGraph = (type == IFlowGraph::eFGT_Default) && (pFlowGraph->GetEntity() != nullptr);

			if (!bIsEntityGraph && pFlowGraph->IsModified())
			{
				SaveGraph(pGraph);
			}
		}
	}
}

//////////////////////////////////////////////////////////////////////////
void CHyperGraphDialog::SaveGraph(CHyperGraph* pGraph /*, bool bCopyToFile*/)
{
	if (!pGraph)
		return;

	string filename = PathUtil::ReplaceExtension(pGraph->GetFilename(), ".xml");
	if (pGraph->GetFilename().empty())
	{
		ExportGraph(pGraph);
	}
	else
	{
		if (pGraph->IsFlowGraph())
		{
			bool bSuccess = false;
			CHyperFlowGraph* pFlowGraph = static_cast<CHyperFlowGraph*>(pGraph);
			if (pFlowGraph->GetIFlowGraph()->GetType() == IFlowGraph::eFGT_Module)
			{
				bSuccess = GetIEditorImpl()->GetFlowGraphModuleManager()->SaveModuleGraph(pFlowGraph);
			}
			else
			{
				bSuccess = pGraph->Save(filename);
			}

			if (bSuccess)
			{
				string logMessage;
				logMessage.Format("Saved graph '%s' to '%s'", pGraph->GetName(), filename);
				CLogFile::WriteLine(logMessage.c_str());
			}
			else
			{
				CryWarning(VALIDATOR_MODULE_EDITOR, VALIDATOR_ERROR, "Failed to save graph '%s' to '%s'", pGraph->GetName(), filename);
			}
		}

		// After saving custom action graph, flag it so in-memory copy in CCustomActionManager will be reloaded from xml
		ICustomAction* pCustomAction = pGraph->GetCustomAction();
		if (pCustomAction)
		{
			pCustomAction->Invalidate();
		}
	}
}

//////////////////////////////////////////////////////////////////////////
void CHyperGraphDialog::ExportGraph(CHyperGraph* pGraph)
{
	if (!pGraph)
	{
		Warning("Please first select a FlowGraph to export");
		return;
	}

	string filename = string(pGraph->GetName()) + ".xml";
	string dir = PathUtil::GetPathWithoutFilename(filename);
	if (CFileUtil::SelectSaveFile(GRAPH_FILE_FILTER, "xml", dir, filename))
	{
		if (pGraph->Save(filename.c_str()))
		{
			string logMessage;
			logMessage.Format("Successfully exported graph '%s' to '%s'", pGraph->GetName(), filename);
			CLogFile::WriteLine(logMessage.c_str());
		}
		else
		{
			Warning("problem exporting graph '%s'", pGraph->GetName());
		}
	}
}

//////////////////////////////////////////////////////////////////////////
void CHyperGraphDialog::ExportGraphSelection()
{
	CHyperGraph* pGraph = m_view.GetGraph();
	if (!pGraph)
		return;

	std::vector<CHyperNode*> nodes;
	if (!m_view.GetSelectedNodes(nodes))
	{
		Warning("You must have selected graph nodes to export");
		return;
	}

	string filename = string(pGraph->GetName()) + ".xml";
	string dir = PathUtil::GetPathWithoutFilename(filename);
	if (CFileUtil::SelectSaveFile(GRAPH_FILE_FILTER, "xml", dir, filename))
	{
		CScopedWaitCursor wait;
		CHyperGraphSerializer serializer(pGraph, 0);

		for (int i = 0; i < nodes.size(); i++)
		{
			CHyperNode* pNode = nodes[i];
			serializer.SaveNode(pNode, true);
		}

		if (nodes.size() > 0)
		{
			XmlNodeRef node = XmlHelpers::CreateXmlNode("Graph");
			serializer.Serialize(node, false);

			if (!XmlHelpers::SaveXmlNode(node, filename))
			{
				Warning("FlowGraph not saved to file '%s'", filename.GetString());
			}
		}
	}
}

//////////////////////////////////////////////////////////////////////////
void CHyperGraphDialog::OnFileNewGlobalFGModule()
{
	NewFGModule();
}

void CHyperGraphDialog::OnFileNewLevelFGModule()
{
	if (GetIEditorImpl()->GetGameEngine()->IsLevelLoaded())
	{
		NewFGModule(false);
	}
}

void CHyperGraphDialog::NewFGModule(bool bGlobal /*=true*/)
{
	string filename;
	CEditorFlowGraphModuleManager* pModuleManager = GetIEditorImpl()->GetFlowGraphModuleManager();

	if (!pModuleManager)
		return;

	if (pModuleManager->NewModule(filename, bGlobal))
	{
		IFlowGraphPtr pModuleGraph = pModuleManager->GetModuleFlowGraph(PathUtil::GetFileName(filename));
		if (pModuleGraph)
		{
			CFlowGraphManager* pManager = GetIEditorImpl()->GetFlowGraphManager();
			CHyperFlowGraph* pFlowGraph = pManager->FindGraph(pModuleGraph);
			assert(pFlowGraph);
			if (pFlowGraph)
			{
				pFlowGraph->GetIFlowGraph()->SetType(IFlowGraph::eFGT_Module);
				pManager->OpenView(pFlowGraph);
			}
		}
		else
		{
			SetGraph(nullptr);
		}
	}
}

//////////////////////////////////////////////////////////////////////////
void CHyperGraphDialog::OnFileNewAction()
{
	string filename;
	if (GetIEditorImpl()->GetAI()->NewAction(filename))
	{
		IAIAction* pAction = gEnv->pAISystem->GetAIActionManager()->GetAIAction(PathUtil::GetFileName(filename.GetString()));
		if (pAction)
		{
			CFlowGraphManager* pManager = GetIEditorImpl()->GetFlowGraphManager();
			CHyperFlowGraph* pFlowGraph = pManager->FindGraphForAction(pAction);
			assert(pFlowGraph);
			if (pFlowGraph)
			{
				pFlowGraph->GetIFlowGraph()->SetType(IFlowGraph::eFGT_AIAction);
				pManager->OpenView(pFlowGraph);
			}
		}
		else
		{
			SetGraph(nullptr);
		}
	}
}

//////////////////////////////////////////////////////////////////////////
void CHyperGraphDialog::OnEditGraphTokens()
{
	if (CHyperGraph* pGraph = m_view.GetGraph())
	{
		if (pGraph->IsFlowGraph())
		{
			CHyperFlowGraph* pFlowGraph = (CHyperFlowGraph*)pGraph;
			IFlowGraph* pIFlowGraph = pFlowGraph->GetIFlowGraph();
			if (pIFlowGraph)
			{
				// get latest tokens from graph
				size_t tokenCount = pIFlowGraph->GetGraphTokenCount();
				TTokens newTokens;
				newTokens.reserve(tokenCount);
				for (size_t i = 0; i < tokenCount; ++i)
				{
					const IFlowGraph::SGraphToken* graphToken = pIFlowGraph->GetGraphToken(i);
					STokenData newToken;
					newToken.name = graphToken->name.c_str();
					newToken.type = graphToken->type;
					newTokens.push_back(newToken);
				}

				CFlowGraphTokensDlg dlg;
				dlg.SetTokenData(newTokens);

				if (dlg.exec() != QDialog::Accepted)
					return;

				// get token list from dialog, set on graph
				TTokens tokens = dlg.GetTokenData();

				pIFlowGraph->RemoveGraphTokens();

				tokenCount = tokens.size();
				for (size_t i = 0; i < tokenCount; ++i)
				{
					IFlowGraph::SGraphToken graphToken;
					graphToken.name = tokens[i].name.c_str();
					graphToken.type = tokens[i].type;

					pIFlowGraph->AddGraphToken(graphToken);
				}

				m_pGraphTokens->UpdateGraphProperties(pGraph);
				pGraph->SetModified(true);

				pFlowGraph->SendNotifyEvent(nullptr, EHG_GRAPH_TOKENS_UPDATED);
			}
		}
	}
}

//////////////////////////////////////////////////////////////////////////
void CHyperGraphDialog::OnEditModuleInputsOutputs()
{
	if (CHyperGraph* pGraph = m_view.GetGraph())
	{
		if (pGraph->IsFlowGraph())
		{
			CHyperFlowGraph* pFlowGraph = static_cast<CHyperFlowGraph*>(pGraph);

			if (pFlowGraph->GetIFlowGraph()->GetType() == IFlowGraph::eFGT_Module)
			{
				IFlowGraphModule* pModule = gEnv->pFlowSystem->GetIModuleManager()->GetModule(pGraph->GetName());

				if (pModule)
				{
					CFlowGraphEditModuleDlg dlg(pModule);
					dlg.exec();
				}
			}
		}
	}
}

//////////////////////////////////////////////////////////////////////////
void CHyperGraphDialog::OnFileNewUIAction()
{
	string filename;
	if (gEnv->pFlashUI && GetIEditorImpl()->GetUIManager()->NewUIAction(filename))
	{
		IUIAction* pUIAction = gEnv->pFlashUI->GetUIAction(PathUtil::GetFileName(filename.c_str()));
		if (pUIAction)
		{
			CFlowGraphManager* pManager = GetIEditorImpl()->GetFlowGraphManager();
			CHyperFlowGraph* pFlowGraph = pManager->FindGraphForUIAction(pUIAction);
			assert(pFlowGraph);
			if (pFlowGraph)
				pManager->OpenView(pFlowGraph);
		}
		else
			SetGraph(NULL);
	}
}

//////////////////////////////////////////////////////////////////////////
void CHyperGraphDialog::OnFileNewCustomAction()
{
	string filename;
	if (GetIEditorImpl()->GetCustomActionManager()->NewCustomAction(filename))
	{
		ICustomActionManager* pCustomActionManager = gEnv->pGameFramework->GetICustomActionManager();
		CRY_ASSERT(pCustomActionManager != NULL);
		if (!pCustomActionManager)
			return;

		ICustomAction* pCustomAction = pCustomActionManager->GetCustomActionFromLibrary(PathUtil::GetFileName((const char*)filename));
		if (pCustomAction)
		{
			CFlowGraphManager* pFlowGraphManager = GetIEditorImpl()->GetFlowGraphManager();
			CHyperFlowGraph* pFlowGraph = pFlowGraphManager->FindGraphForCustomAction(pCustomAction);
			assert(pFlowGraph);
			if (pFlowGraph)
				pFlowGraphManager->OpenView(pFlowGraph);
		}
		else
			SetGraph(NULL);
	}
}

//////////////////////////////////////////////////////////////////////////
void CHyperGraphDialog::OnFileNewMatFXGraph()
{
	string filename;
	CHyperGraph* pGraph = NULL;
	if (GetIEditorImpl()->GetMatFxGraphManager()->NewMaterialFx(filename, &pGraph))
	{
		GetIEditorImpl()->GetFlowGraphManager()->OpenView(pGraph);
	}
	else
	{
		SetGraph(NULL);
	}
}

//////////////////////////////////////////////////////////////////////////
void CHyperGraphDialog::OnFileImport()
{
	CHyperGraph* pGraph = m_view.GetGraph();
	if (!pGraph)
	{
		Warning("Please first create a FlowGraph to which to import");
		return;
	}

	string filename;
	// if (CFileUtil::SelectSingleFile( EFILE_TYPE_ANY,filename,GRAPH_FILE_FILTER )) // game dialog
	if (CFileUtil::SelectFile(GRAPH_FILE_FILTER, "", filename))   // native dialog
	{
		CScopedWaitCursor wait;
		bool ok = m_view.GetGraph()->Import(filename.c_str());
		if (!ok)
		{
			Warning("Cannot import file '%s'.\nMake sure the file is actually a FlowGraph XML File.", filename.c_str());
		}
		m_view.InvalidateView(true);
	}
}

//////////////////////////////////////////////////////////////////////////
void CHyperGraphDialog::OnFileExport()
{
	ExportGraph(m_view.GetGraph());
}

//////////////////////////////////////////////////////////////////////////
bool CHyperGraphDialog::OnFind()
{
	if (!m_pSearchOptionsView)
		return false;
	m_pSearchOptionsView->setVisible(true);
	m_pSearchOptionsView->FocusSearchInput();
	return true;
}

//////////////////////////////////////////////////////////////////////////
void CHyperGraphDialog::OnComponentsViewToggle(uint32 flag)
{
	const uint32 validFlags = EFLN_APPROVED | EFLN_ADVANCED | EFLN_DEBUG | EFLN_OBSOLETE;
	if ((flag & validFlags) == 0)
		return;
	m_componentsViewMask ^= flag;
	SavePersonalization();
	m_pComponentsReportCtrl->SetComponentFilterMask(m_componentsViewMask);
	m_pComponentsReportCtrl->Reload();
	m_view.SetComponentViewMask(m_componentsViewMask);
}

void CHyperGraphDialog::OnDebugFlowgraphTypeToggle(uint32 typeValue)
{
	if (!m_pFlowGraphDebugger)
		return;

	const IFlowGraph::EFlowGraphType type = static_cast<IFlowGraph::EFlowGraphType>(typeValue);

	const bool ignored = m_pFlowGraphDebugger->IsFlowgraphTypeIgnored(type);
	m_pFlowGraphDebugger->IgnoreFlowgraphType(type, !ignored);
}

void CHyperGraphDialog::CreateNodeFromList(const string& nodeClass, const QPoint& globalPosition)
{
	const QPoint localPosition = m_view.mapFromGlobal(globalPosition);
	if (m_view.rect().contains(localPosition))
	{
		m_view.CreateNode(nodeClass, SEditorPoint(localPosition.x(), localPosition.y()));
	}
}

//////////////////////////////////////////////////////////////////////////
void CHyperGraphDialog::OnPlay()
{
	if (m_pFlowGraphDebugger)
		m_pFlowGraphDebugger->EnableStepMode(false);

	GetIEditorImpl()->GetFlowGraphDebuggerEditor()->ResumeGame();
	if (m_pPlayAction)
		m_pPlayAction->setChecked(true);
}

//////////////////////////////////////////////////////////////////////////
void CHyperGraphDialog::OnStop()
{
	GetIEditorImpl()->GetGameEngine()->EnableFlowSystemUpdate(false);
	if (m_pPlayAction)
		m_pPlayAction->setChecked(false);
}

//////////////////////////////////////////////////////////////////////////
void CHyperGraphDialog::OnToggleDebug()
{
	ICVar* pToggle = gEnv->pConsole->GetCVar("fg_iEnableFlowgraphNodeDebugging");
	if (pToggle)
	{
		pToggle->Set((pToggle->GetIVal() > 0) ? 0 : 1);
		if (m_pDebugAction)
			m_pDebugAction->setChecked(pToggle->GetIVal() > 0);
	}
}

//////////////////////////////////////////////////////////////////////////
void CHyperGraphDialog::OnEraseDebug()
{
	std::list<CHyperGraph*>::iterator iter = m_graphList.begin();
	for (; iter != m_graphList.end(); ++iter)
	{
		CHyperGraph* pGraph = *iter;
		if (pGraph && pGraph->IsNodeActivationModified())
		{
			pGraph->ClearDebugPortActivation();

			IHyperGraphEnumerator* pEnum = pGraph->GetNodesEnumerator();
			for (IHyperNode* pINode = pEnum->GetFirst(); pINode; pINode = pEnum->GetNext())
			{
				CHyperNode* pNode = (CHyperNode*)pINode;
				pNode->Invalidate(true, false);
			}
			pEnum->Release();
		}
	}
}

//////////////////////////////////////////////////////////////////////////
void CHyperGraphDialog::OnPause()
{
}

//////////////////////////////////////////////////////////////////////////
void CHyperGraphDialog::OnStep()
{
	if (m_pFlowGraphDebugger)
	{
		if (m_pFlowGraphDebugger->BreakpointHit())
		{
			m_pFlowGraphDebugger->EnableStepMode(true);
			GetIEditorImpl()->GetFlowGraphDebuggerEditor()->ResumeGame();
		}
	}
}

void CHyperGraphDialog::DisableGraph(CHyperFlowGraph* pFlowGraph, bool bEnable)
{
	if (pFlowGraph)
	{
		pFlowGraph->SetEnabled(bEnable);

		UpdateGraphProperties(pFlowGraph);

		m_graphsTreeCtrl.UpdateGraphLabel(pFlowGraph);
	}
}

//////////////////////////////////////////////////////////////////////////
void CHyperGraphDialog::OnGraphsRightClick()
{
	TDTreeItems chTreeItems;

	const QPoint screenPoint = QCursor::pos();

	m_graphsTreeCtrl.GetSelectedItems(chTreeItems);

	// If no item is selected, we will try to select the item under the cursor.
	if (chTreeItems.empty())
	{
		TreeItem pCurrentItem = m_graphsTreeCtrl.ItemAtGlobalPosition(screenPoint);
		if (pCurrentItem)
		{
			m_graphsTreeCtrl.SelectItem(pCurrentItem);
			chTreeItems.push_back(pCurrentItem);
		}
		else
		{
			// If no item was under the cursos, there is nothing to be done here.
			return;
		}
	}

	QMenu menu;

	if (CreateContextMenu(menu, chTreeItems))
	{
		if (QAction* pAction = menu.exec(screenPoint))
			ProcessMenu(pAction->data().toInt(), chTreeItems);
	}
}

//////////////////////////////////////////////////////////////////////////
void CHyperGraphDialog::EnableItems(TreeItem pItem, bool bEnable, bool bRecurse)
{
	TreeItem pChildItem = m_graphsTreeCtrl.GetChildItem(pItem);
	while (pChildItem != nullptr)
	{
		if (m_graphsTreeCtrl.ItemHasChildren(pChildItem))
			EnableItems(pChildItem, bEnable, bRecurse);

		CHyperGraph* pGraph = m_graphsTreeCtrl.GetItemData(pChildItem);
		if (pGraph)
		{
			CHyperFlowGraph* pFlowGraph = pGraph->IsFlowGraph() ? static_cast<CHyperFlowGraph*>(pGraph) : 0;
			assert(pFlowGraph);
			if (pFlowGraph)
			{
				DisableGraph(pFlowGraph, bEnable);
			}
		}
		pChildItem = m_graphsTreeCtrl.GetNextSiblingItem(pChildItem);
	}
}

void CHyperGraphDialog::RenameFlowGraph(CHyperFlowGraph* pFlowGraph, const string& newName)
{
	if (pFlowGraph)
	{
		m_graphsTreeCtrl.RenameGraphItem(m_graphsTreeCtrl.GetGraphItem(pFlowGraph), newName.c_str());
		pFlowGraph->SetName(newName);
		if (m_view.GetGraph() == pFlowGraph)
		{
			UpdateTitle(pFlowGraph);
		}
	}
}

void CHyperGraphDialog::RemoveGraph(CHyperGraph* pGraph)
{
	if (!pGraph)
		return;

	// remove graph from the tree list and navigation history.
	m_graphsTreeCtrl.DeleteGraphItem(pGraph);
	stl::find_and_erase(m_graphList, pGraph);
	// clear the view and properties if this was the active graph.
	if (m_view.GetGraph() == pGraph)
	{
		SetGraph(nullptr);
	}
}

//////////////////////////////////////////////////////////////////////////
void CHyperGraphDialog::OnGraphsDblClick()
{
	CEntityObject* pOwnerEntity = 0;
	CHyperGraph* pGraph = 0;

	TreeItem pItem = m_graphsTreeCtrl.currentItem();
	if (pItem)
	{
		pGraph = m_graphsTreeCtrl.GetItemData(pItem);
		if (pGraph)
		{
			pOwnerEntity = ((CHyperFlowGraph*)pGraph)->GetEntity();
		}
		if (pOwnerEntity)
		{
			CUndo undo("Select Object(s)");
			GetIEditorImpl()->GetObjectManager()->SelectObject(pOwnerEntity);
		}
	}
}

//////////////////////////////////////////////////////////////////////////
void CHyperGraphDialog::OnGraphsSelChanged()
{
	CHyperGraph* pGraph = m_graphsTreeCtrl.GetItemData(m_graphsTreeCtrl.currentItem());
	if (pGraph)
	{
		SetGraph(pGraph);
	}
}

//////////////////////////////////////////////////////////////////////////
void CHyperGraphDialog::ShowResultsPane(bool bShow, bool bFocus)
{
	if (!m_pSearchResultsCtrl)
		return;

	m_pSearchResultsCtrl->setVisible(bShow);
	if (bShow && bFocus)
		m_pSearchResultsCtrl->setFocus(Qt::OtherFocusReason);
}

//////////////////////////////////////////////////////////////////////////
void CHyperGraphDialog::OnEditorNotifyEvent(EEditorNotifyEvent event)
{
	switch (event)
	{
	case eNotify_OnClearLevelContents:
		m_bIgnoreObjectEvents = true;
		PrepareLevelUnload();
		break;
	case eNotify_OnBeginSceneOpen:
	case eNotify_OnBeginUndoRedo:
		m_bIgnoreObjectEvents = true;
		m_graphsTreeCtrl.SetIgnoreReloads(true);
		break;

	case eNotify_OnEndSceneOpen:
	case eNotify_OnEndUndoRedo:
		m_bIgnoreObjectEvents = false;
		m_graphsTreeCtrl.SetIgnoreReloads(false);
		m_graphsTreeCtrl.FullReload();
		break;
	case eNotify_OnEnableFlowSystemUpdate:
	case eNotify_OnDisableFlowSystemUpdate:
		{
			m_view.UpdateFrozen();
		}
		break;
	}
}

void CHyperGraphDialog::OnObjectEvent(const std::vector<CBaseObject*>& objects, const CObjectEvent& eventObj)
{
	if (m_bIgnoreObjectEvents)
		return;

	for (const CBaseObject* pObject : objects)
	{
		if (!pObject)
			continue;

		switch (eventObj.m_type)
		{
		case OBJECT_ON_ATTACHED:
		{
			if (dynamic_cast<const CEntityObject*>(pObject))
			{
				if (CHyperFlowGraph* pFlowGraph = static_cast<const CEntityObject*>(pObject)->GetFlowGraph())
				{
					if (CPrefabObject* pPrefab = (CPrefabObject*)pObject->GetPrefab())
					{
						GetIEditorImpl()->GetFlowGraphManager()->SendNotifyEvent(EHG_GRAPH_OWNER_CHANGE, pFlowGraph);
					}
					else // group
					{
						string newName;
						newName.Format("[%s] %s", pObject->GetGroup()->GetName(), pObject->GetName());
						RenameFlowGraph(pFlowGraph, newName);
					}
				}
			}
		}
		break;
		case OBJECT_ON_DETACHED:
		{
			if (dynamic_cast<const CEntityObject*>(pObject))
			{
				if (CHyperFlowGraph* pFlowGraph = static_cast<const CEntityObject*>(pObject)->GetFlowGraph())
				{
					if (CPrefabObject* pPrefab = (CPrefabObject*)pObject->GetPrefab())
					{
						GetIEditorImpl()->GetFlowGraphManager()->SendNotifyEvent(EHG_GRAPH_OWNER_CHANGE, pFlowGraph);
					}
					else // group
					{
						string newName = pObject->GetName();
						RenameFlowGraph(pFlowGraph, newName);
					}
				}
			}
		}
		break;
		case OBJECT_ON_GROUP_OPEN:
			{
				// add all graphs from the prefab entities that have containers
				if (dynamic_cast<const CPrefabObject*>(pObject))
				{
					m_graphsTreeCtrl.SetRedraw(false);
					const CPrefabObject* pPrefabObject = static_cast<const CPrefabObject*>(pObject);
					std::vector<CBaseObject*> prefabDescendants;
					pPrefabObject->GetAllPrefabFlagedDescendants(prefabDescendants);
					for (size_t i = 0, numChildren = prefabDescendants.size(); i < numChildren; ++i)
					{
						if (dynamic_cast<const CEntityObject*>(prefabDescendants[i]))
						{
							CBaseObject* pEntityObject = prefabDescendants[i];
							CHyperFlowGraph* pFlowGraph = static_cast<CEntityObject*>(pEntityObject)->GetFlowGraph();
							if (pFlowGraph)
							{
								m_graphsTreeCtrl.AddGraphToTree(pFlowGraph, false);
								m_graphsTreeCtrl.EnsureVisible(m_graphsTreeCtrl.GetGraphItem(pFlowGraph));
							}
						}
					}
					m_graphsTreeCtrl.SetRedraw(true);
					m_graphsTreeCtrl.Invalidate();
				}
			}
			break;
		case OBJECT_ON_GROUP_CLOSE:
			{
				// remove all graphs from the prefab entities that have containers
				if (dynamic_cast<const CPrefabObject*>(pObject))
				{
					std::vector<CBaseObject*> prefabDescendants;
					pObject->GetAllPrefabFlagedDescendants(prefabDescendants);
					for (size_t i = 0, numChildren = prefabDescendants.size(); i < numChildren; ++i)
					{
						if (dynamic_cast<const CEntityObject*>(prefabDescendants[i]))
						{
							CBaseObject* pEntityObject = prefabDescendants[i];
							CHyperFlowGraph* pFlowGraph = static_cast<const CEntityObject*>(pEntityObject)->GetFlowGraph();
							if (pFlowGraph)
							{
								RemoveGraph(pFlowGraph);
							}
						}
					}
				}
			}
			break;
		case OBJECT_ON_RENAME:
			{
				if (dynamic_cast<const CEntityObject*>(pObject))
				{
					CHyperFlowGraph* pFlowGraph = static_cast<const CEntityObject*>(pObject)->GetFlowGraph();
					string newName = pObject->GetName();
					RenameFlowGraph(pFlowGraph, newName);
				}
				else if (dynamic_cast<const CPrefabObject*>(pObject))
				{
					const CPrefabObject* pPrefabObject = static_cast<const CPrefabObject*>(pObject);
					if (pPrefabObject->IsOpen())
					{
						std::vector<CBaseObject*> prefabDescendants;
						pPrefabObject->GetAllPrefabFlagedDescendants(prefabDescendants);
						for (size_t i = 0, numChildren = prefabDescendants.size(); i < numChildren; ++i)
						{
							if (dynamic_cast<const CEntityObject*>(prefabDescendants[i]))
							{
								CBaseObject* pEntityObject = prefabDescendants[i];
								CHyperFlowGraph* pFlowGraph = static_cast<const CEntityObject*>(pEntityObject)->GetFlowGraph();
								if (pFlowGraph)
								{
									string newName = pObject->GetName();
									m_graphsTreeCtrl.RenameParentFolder(m_graphsTreeCtrl.GetGraphItem(pFlowGraph), newName.c_str());
									if (m_view.GetGraph() == pFlowGraph)
									{
										UpdateTitle(pFlowGraph);
									}
									continue;
								}
							}
						}
					}
				}
				else if (dynamic_cast<const CGroup*>(pObject))
				{
					TBaseObjects descendants;
					pObject->GetAllDescendants(descendants);
					for (size_t i = 0, numChildren = descendants.size(); i < numChildren; ++i)
					{
						if (dynamic_cast<const CEntityObject*>(descendants[i].get()))
						{
							CBaseObject* pEntityObject = descendants[i];
							CHyperFlowGraph* pFlowGraph = static_cast<const CEntityObject*>(pEntityObject)->GetFlowGraph();

							if (!pFlowGraph)
								continue;

							string newName;
							newName.Format("[%s] %s", pObject->GetName(), pEntityObject->GetName());
							m_graphsTreeCtrl.RenameGraphItem(m_graphsTreeCtrl.GetGraphItem(pFlowGraph), newName.c_str());
						}
					}
				}
			}
			break;
		}
	}
}

void CHyperGraphDialog::OnHyperGraphManagerEvent(EHyperGraphEvent event, IHyperGraph* pGraph, IHyperNode* pNode)
{
	if (m_bIgnoreObjectEvents)
		return;

	switch (event)
	{
	case EHG_GRAPH_REMOVED:
		RemoveGraph(static_cast<CHyperGraph*>(pGraph));
		break;
	case EHG_GRAPH_UPDATE_FROZEN:
		m_view.UpdateFrozen();
		break;
	case EHG_GRAPH_CLEAR_SELECTION:
		m_view.ClearSelection();
		m_view.InvalidateView(true);
		break;
	case EHG_GRAPH_INVALIDATE:
		m_view.InvalidateView(true);
		break;
	}
}

void CHyperGraphDialog::SetIgnoreEvents(bool bIgnore, bool bRefresh)
{
	CRY_PROFILE_FUNCTION(PROFILE_LOADING_ONLY);

	if (m_bIgnoreObjectEvents != bIgnore)
	{
		m_bIgnoreObjectEvents = bIgnore;
		m_graphsTreeCtrl.SetIgnoreReloads(bIgnore);
		m_view.SetIgnoreHyperGraphEvents(bIgnore);
	}

	if (bRefresh)
	{
		m_graphsTreeCtrl.FullReload();
		m_pComponentsReportCtrl->Reload();
		m_pBreakpointsTreeCtrl->FillBreakpoints();
		m_pGraphProperties->UpdateGraphProperties(m_view.GetGraph());
		m_pGraphTokens->UpdateGraphProperties(m_view.GetGraph());
	}
}

void CHyperGraphDialog::UpdateGraphProperties(CHyperGraph* pGraph)
{
	m_pGraphProperties->UpdateGraphProperties(pGraph);
	m_pGraphTokens->UpdateGraphProperties(pGraph);

	pGraph->SendNotifyEvent(nullptr, EHG_GRAPH_PROPERTIES_CHANGED);
}

void CHyperGraphDialog::UpdateTitle(CHyperGraph* pGraph)
{
	string title;
	GetGraphPrettyName(pGraph, title, false);
	if (m_pTitleBar)
		m_pTitleBar->setText(QString::fromUtf8(title.c_str()));
}

//////////////////////////////////////////////////////////////////////////
void CHyperGraphDialog::OnNavForward()
{
	UpdateNavHistory();

	if (m_pNavGraph != 0)
	{
		SetGraph(m_pNavGraph);
		m_pNavGraph = 0;
	}
	else if (m_graphList.size() > 0 && m_graphIterCur != --m_graphList.end() && m_graphIterCur != m_graphList.end())
	{
		std::list<CHyperGraph*>::iterator iter = m_graphIterCur;
		++iter;
		CHyperGraph* pGraph = *(iter);
		SetGraph(pGraph);
	}
}

//////////////////////////////////////////////////////////////////////////
void CHyperGraphDialog::OnNavBack()
{
	UpdateNavHistory();

	if (m_pNavGraph != 0)
	{
		SetGraph(m_pNavGraph);
		m_pNavGraph = 0;
	}
	else if (m_graphList.size() > 0 && m_graphIterCur != m_graphList.begin())
	{
		std::list<CHyperGraph*>::iterator iter = m_graphIterCur;
		--iter;
		CHyperGraph* pGraph = *(iter);
		SetGraph(pGraph);
	}
}

void CHyperGraphDialog::OnUndo()
{
	GetIEditorImpl()->GetIUndoManager()->Undo();
}

void CHyperGraphDialog::OnRedo()
{
	GetIEditorImpl()->GetIUndoManager()->Redo();
}

void CHyperGraphDialog::OnSave()
{
	GetIEditorImpl()->GetCommandManager()->Execute("general.save_level");
}

void CHyperGraphDialog::UpdateNavHistory()
{
	// early return, when history is empty anyway [loading...]
	if (m_graphList.empty())
		return;

	CFlowGraphManager* pMgr = GetIEditorImpl()->GetFlowGraphManager();
	const size_t fgCount = pMgr->GetFlowGraphCount();
	std::set<CHyperGraph*> graphs;
	for (size_t i = 0; i < fgCount; ++i)
	{
		graphs.insert(pMgr->GetFlowGraph(i));
	}

	// validate history
	bool adjustCur = false;
	std::list<CHyperGraph*>::iterator iter = m_graphList.begin();
	while (iter != m_graphList.end())
	{
		CHyperGraph* pGraph = *iter;
		if (graphs.find(pGraph) == graphs.end())
		{
			// remove graph from history
			std::list<CHyperGraph*>::iterator toDelete = iter;
			++iter;
			if (m_graphIterCur == toDelete)
				adjustCur = true;

			m_graphList.erase(toDelete);
		}
		else
		{
			++iter;
		}
	}

	// adjust current iterator in case the current graph got deleted
	if (adjustCur)
	{
		m_graphIterCur = m_graphList.end();
	}
}

//////////////////////////////////////////////////////////////////////////
bool CHyperGraphDialog::CreateContextMenu(QMenu& menu, TDTreeItems& rchSelectedItems)
{
	enum EMenuFlags
	{
		eGraphValid = 0,
		eGraphEnabled,
		eIsOwnedByEntity,
		eIsAssociatedToFlowGraph,
		eIsEntitySubFolder,
		eIsEntitySubFolderOrFolder,
		eIsModule,
		eIsModuleFolder,
		eIsDebuggingEnabled,
		eTotalEMenuFlags,
	};

	bool aboMenuFlags[eTotalEMenuFlags];

	memset(aboMenuFlags, 1, sizeof(bool) * eTotalEMenuFlags);

	bool boIsEnabled(false);
	int nTotalTreeItems(0);
	int nCurrentTreeItem(0);

	nTotalTreeItems = rchSelectedItems.size();
	for (nCurrentTreeItem = 0; nCurrentTreeItem < nTotalTreeItems; ++nCurrentTreeItem)
	{
		TreeItem& rhCurrentTreeItem = rchSelectedItems[nCurrentTreeItem];
		if (!IsGraphEnabled(rhCurrentTreeItem, boIsEnabled))
		{
			aboMenuFlags[eGraphValid] = false;
		}
		else if (nCurrentTreeItem == 0)
		{
			aboMenuFlags[eGraphEnabled] = boIsEnabled;
		}
		else
		{
			if (aboMenuFlags[eGraphEnabled] != boIsEnabled)
			{
				aboMenuFlags[eGraphValid] = false;
			}
		}

		if (!IsOwnedByAnEntity(rhCurrentTreeItem))
		{
			aboMenuFlags[eIsOwnedByEntity] = false;
		}

		if (!IsGraphType(rhCurrentTreeItem, IFlowGraph::eFGT_Module))
		{
			aboMenuFlags[eIsModule] = false;
		}

		if (!IsAssociatedToFlowGraph(rhCurrentTreeItem))
		{
			aboMenuFlags[eIsAssociatedToFlowGraph] = false;
		}

		if (!IsAnEntitySubFolder(rhCurrentTreeItem))
		{
			aboMenuFlags[eIsEntitySubFolder] = false;
		}

		if (!IsAnEntityFolderOrSubFolder(rhCurrentTreeItem))
		{
			aboMenuFlags[eIsEntitySubFolderOrFolder] = false;
		}

		if (!IsEnabledForDebugging(rhCurrentTreeItem))
		{
			aboMenuFlags[eIsDebuggingEnabled] = false;
		}

		const string itemName = m_graphsTreeCtrl.GetItemText(rhCurrentTreeItem);
		if (itemName != g_FGModulesFolderName)
		{
			aboMenuFlags[eIsModuleFolder] = false;
		}
	}

	auto addAction = [&menu](const char* text, int commandId, bool enabled = true)
	{
		QAction* pAction = menu.addAction(QObject::tr(text));
		pAction->setData(commandId);
		pAction->setEnabled(enabled);
	};

	if (aboMenuFlags[eIsModuleFolder])
	{
		addAction("New Global FG Module", ID_GRAPHS_NEW_GLOBAL_MODULE);
		addAction("New Level FG Module", ID_GRAPHS_NEW_LEVEL_MODULE);
	}

	if (aboMenuFlags[eGraphValid])
	{
		if (!aboMenuFlags[eIsModule])
		{
			addAction(aboMenuFlags[eGraphEnabled] ? "Enable" : "Disable", ID_GRAPHS_ENABLE);
			menu.addSeparator();
		}

		// we can only rename the custom graphs found in Files node
		if (!aboMenuFlags[eIsOwnedByEntity])
		{
			// Save Graph
			addAction("Save Graph", ID_GRAPHS_SAVE_GRAPH, m_view.GetGraph()->IsModified());

			// Rename Graph (non-module only)
			if (!aboMenuFlags[eIsModule])
			{
				addAction("Rename Graph", ID_GRAPHS_RENAME_GRAPH);
			}

			// Discard Graph
			menu.addSeparator();
			addAction("Discard Changes", ID_GRAPHS_DISCARD_GRAPH, m_view.GetGraph()->IsModified());

			// Edit Module I/O ports
			if (aboMenuFlags[eIsModule])
			{
				addAction("Edit Module Ports", ID_TOOLS_EDITMODULE);
			}

			if (!aboMenuFlags[eIsModule])
				menu.addSeparator();
		}
	}

	if (aboMenuFlags[eIsOwnedByEntity])
	{
		addAction("Select Entity", ID_GRAPHS_SELECT_ENTITY);
		menu.addSeparator();
	}

	// Delete Graph
	if (aboMenuFlags[eGraphValid])
	{
		addAction("Delete Graph", ID_GRAPHS_REMOVE_GRAPH);
		menu.addSeparator();
	}

	if (aboMenuFlags[eIsAssociatedToFlowGraph] && !aboMenuFlags[eIsModule])
	{
		addAction("Change Folder", ID_GRAPHS_CHANGE_FOLDER);
	}

	if (aboMenuFlags[eIsEntitySubFolder])
	{
		// Renaming does not make sense in batch considering the current usage of the interface.
		if (rchSelectedItems.size() == 1)
		{
			addAction("Rename Folder", ID_GRAPHS_RENAME_FOLDER);
		}
	}

	if (aboMenuFlags[eIsEntitySubFolderOrFolder])
	{
		addAction("Enable All", ID_GRAPHS_ENABLE_ALL);
		addAction("Disable All", ID_GRAPHS_DISABLE_ALL);
	}

	if (aboMenuFlags[eGraphValid])
	{
		menu.addSeparator();
		addAction("Export Graph", ID_GRAPHS_EXPORT);
		addAction("Export Selection", ID_GRAPHS_EXPORTSELECTION, m_view.GetGraph()->IsSelectedAny());
		menu.addSeparator();
		addAction("Enable Debugging", ID_GRAPHS_ENABLE_DEBUGGING, aboMenuFlags[eIsDebuggingEnabled]);
		addAction("Disable Debugging", ID_GRAPHS_DISABLE_DEBUGGING, !aboMenuFlags[eIsDebuggingEnabled]);
	}

	addAction("Reload Graph List", ID_GRAPHS_RELOAD);

	return true;
}
//////////////////////////////////////////////////////////////////////////
void CHyperGraphDialog::ProcessMenu(int nMenuOption, TDTreeItems& rchSelectedItem)
{
	string currentGroupName;

	CEntityObject* pOwnerEntity = nullptr;
	CHyperGraph* pGraph = nullptr;
	CHyperFlowGraph* pFlowGraph = nullptr;

	std::vector<CEntityObject*> cSelectedEntities;
	std::vector<CHyperGraph*> cSelectedGraphs;

	int nTotalSelectedItems(0);
	int nCurrentSelectedItem(0);

	nTotalSelectedItems = rchSelectedItem.size();
	for (nCurrentSelectedItem = 0; nCurrentSelectedItem < nTotalSelectedItems; ++nCurrentSelectedItem)
	{
		TreeItem& rhCurrentSelectedItem = rchSelectedItem[nCurrentSelectedItem];

		pGraph = (CHyperGraph*)m_graphsTreeCtrl.GetItemData(rhCurrentSelectedItem);
		if (pGraph)
			pFlowGraph = pGraph->IsFlowGraph() ? static_cast<CHyperFlowGraph*>(pGraph) : nullptr;

		if (pFlowGraph)
		{
			pOwnerEntity = pFlowGraph->GetEntity();
		}

		currentGroupName = m_graphsTreeCtrl.GetItemText(rhCurrentSelectedItem);

		switch (nMenuOption)
		{
		case ID_GRAPHS_RELOAD:
			{
				m_graphsTreeCtrl.FullReload();
			}
			break;
		case ID_GRAPHS_ENABLE_ALL:
		case ID_GRAPHS_DISABLE_ALL:
			{
				bool enabled(nMenuOption == ID_GRAPHS_ENABLE_ALL);
				m_graphsTreeCtrl.SetRedraw(false);
				EnableItems(rhCurrentSelectedItem, enabled, true);
				m_graphsTreeCtrl.SetRedraw(true);
			}
			break;
		case ID_GRAPHS_RENAME_FOLDER:
			{
				CFlowGraphManager* const pFlowGraphManager = GetIEditorImpl()->GetFlowGraphManager();

				bool bIsAction = false;
				std::set<string> groupsSet;
				pFlowGraphManager->GetAvailableGroups(groupsSet, bIsAction);

				string groupName;
				bool bDoNew = true;
				bool bChange = false;

				if (groupsSet.size() > 0)
				{
					std::vector<string> groups;
					groups.reserve(groupsSet.size());
					for (const string& group : groupsSet)
						groups.emplace_back(group);

					CGenericSelectItemDialog gtDlg;
					if (bIsAction == false)
						gtDlg.SetTitle(_T("Choose New Group for the Flow Graph"));
					else
						gtDlg.SetTitle(_T("Choose Group for the AIAction Graph"));

					gtDlg.PreSelectItem(currentGroupName);
					gtDlg.SetItems(groups);
					gtDlg.AllowNew(true);
					switch (gtDlg.DoModal())
					{
					case IDOK:
						groupName = gtDlg.GetSelectedItem();
						bChange = true;
						bDoNew = false;
						break;
					case IDNEW:
						// bDoNew  = true; // is true anyway
						break;
					default:
						bDoNew = false;
						break;
					}
				}

				if (bDoNew)
				{
					QStringDialog dlg(bIsAction == false ?
					                  _T("Enter Group Name for the Flow Graph") :
					                  _T("Enter Group Name for the AIAction Graph"));
					dlg.SetString(currentGroupName.c_str());
					if (dlg.exec() == QDialog::Accepted)
					{
						bChange = true;
						groupName = dlg.GetString();
					}
				}

				if (bChange && groupName != currentGroupName)
				{
					m_graphsTreeCtrl.RenameFolder(rhCurrentSelectedItem, groupName.c_str());
					if (m_view.GetGraph() == pFlowGraph)
					{
						UpdateTitle(pFlowGraph);
					}
				}
			}
			break;

		case ID_GRAPHS_SELECT_ENTITY:
			{
				if (pOwnerEntity)
				{
					CUndo undo("Select Object(s)");
					if (nCurrentSelectedItem == 0)
					{
						GetIEditorImpl()->GetObjectManager()->ClearSelection();
					}
					GetIEditorImpl()->GetObjectManager()->AddObjectToSelection(pOwnerEntity);
				}
			}
			break;
		case ID_GRAPHS_NEW_GLOBAL_MODULE:
			{
				OnFileNewGlobalFGModule();
			}
			break;
		case ID_GRAPHS_NEW_LEVEL_MODULE:
			{
				OnFileNewLevelFGModule();
			}
			break;
		case ID_TOOLS_EDITMODULE:
			{
				OnEditModuleInputsOutputs();
			}
			break;
		case ID_GRAPHS_SAVE_GRAPH:
			{
				SaveGraph(pGraph);
			}
			break;

		case ID_GRAPHS_DISCARD_GRAPH:
			{
				string logMessage;
				logMessage.Format("Do you want to discard all changes on graph '%s'?", pGraph->GetName());
				if (pGraph->IsModified()
				    && CQuestionDialog::SQuestion(QObject::tr("Flowgraph"), QString::fromUtf8(logMessage.c_str())) == QDialogButtonBox::Yes)
				{
					if (!pGraph->Reload(true))
					{
						Warning("$4Problem discarding changes in graph '%s'. Does the file '%s' exist?", pGraph->GetName(), pGraph->GetFilename().c_str());
					}
				}
			}
			break;
		case ID_GRAPHS_REMOVE_GRAPH:
			{
				// add all graphs to be processed in bulk with the last item
				if (pGraph)
				{
					cSelectedGraphs.push_back(pGraph);
				}
				// last item - present dialog to confirm and apply to all items in cSelectedGraphs
				if (nCurrentSelectedItem == nTotalSelectedItems - 1 && !cSelectedGraphs.empty())
				{
					string str = "Delete Graph(s)?\n";
					size_t displayGraphCount = MIN(cSelectedGraphs.size(), 17);
					for (size_t i = 0; i < displayGraphCount; ++i)
					{
						str += (const char*)cSelectedGraphs[i]->GetName();
						str += "\n";
					}
					if (displayGraphCount < cSelectedEntities.size())
					{
						str += "...";
					}

					if (CQuestionDialog::SQuestion(QObject::tr("Confirm"), QString::fromUtf8(str.c_str()),
					                                QDialogButtonBox::Ok | QDialogButtonBox::Cancel,
					                                QDialogButtonBox::Cancel) == QDialogButtonBox::Ok)
					{
						CUndo undo("Delete Entity Graph(s)");
						for (size_t i = 0, graphCount = cSelectedGraphs.size(); i < graphCount; ++i)
						{
							CHyperFlowGraph* pFlowGraph = static_cast<CHyperFlowGraph*>(cSelectedGraphs[i]);
							if (pFlowGraph)
							{
								// update the tree list and navigation history. clear the view and properties if this was the active graph.
								RemoveGraph(pFlowGraph);

								bool bIsModule = (pFlowGraph->GetIFlowGraph()->GetType() == IFlowGraph::eFGT_Module);
								if (bIsModule)
								{
									if (IFlowGraphModuleManager* pModuleManager = gEnv->pFlowSystem->GetIModuleManager())
										pModuleManager->DeleteModuleXML(pFlowGraph->GetName());
								}

								CEntityObject* pGraphEntity = pFlowGraph->GetEntity();
								if (pGraphEntity)
								{
									pGraphEntity->RemoveFlowGraph();
								}

								if (!bIsModule && !pGraphEntity)
									SAFE_RELEASE(pFlowGraph);
							}
						}
					}
				}
			}
			break;

		case ID_GRAPHS_EXPORT:
			{
				ExportGraph(pGraph);
			}
			break;

		case ID_GRAPHS_EXPORTSELECTION:
			{
				ExportGraphSelection();
			}
			break;

		case ID_GRAPHS_ENABLE:
			{
				if (pFlowGraph)
				{
					// Toggle enabled status of graph.
					DisableGraph(pFlowGraph, !pFlowGraph->IsEnabled());
				}
			}
			break;
		case ID_GRAPHS_RENAME_GRAPH:
			{
				if (pFlowGraph)
				{
					string renameMessage = "Edit Flow Graph name";
					// show the dialog to input new name
					QStringDialog dlg(QString::fromLocal8Bit(renameMessage.c_str()));
					dlg.SetString(pFlowGraph->GetName());

					// if all OK, rename it
					if (QDialog::Accepted == dlg.exec())
					{
						if (dlg.GetString().empty())
						{
							CQuestionDialog::SWarning(QObject::tr(""), QObject::tr("You supplied an empty name, no change was made"));
							break;
						}

						// rename flowgraph
						pFlowGraph->SetName(dlg.GetString().c_str());
						m_graphsTreeCtrl.UpdateGraphLabel(pFlowGraph);
						UpdateTitle(pFlowGraph);
					}
				}
			}
			break;
		case ID_GRAPHS_CHANGE_FOLDER:
			{
				// currently nested folders are not supported, so only graph items can change folder
				// add all graphs to be processed in bulk with the last item.
				if (pGraph)
				{
					cSelectedGraphs.push_back(pGraph);
				}

				// last item - present dialog to choose the new folder to apply to all items in cSelectedGraphs
				if (nCurrentSelectedItem == nTotalSelectedItems - 1)
				{
					if (pFlowGraph) // GetAvailableGroups
					{
						CFlowGraphManager* const pFlowGraphManager = (CFlowGraphManager*)pFlowGraph->GetManager();
						bool bIsAction = pFlowGraph->GetAIAction();
						std::set<string> groupsSet;
						pFlowGraphManager->GetAvailableGroups(groupsSet, bIsAction);

						string groupName;
						bool bDoNew = true;
						bool bChange = false;

						if (groupsSet.size() > 0)
						{
							std::vector<string> groups;
							groups.reserve(groupsSet.size());
							for (const string& group : groupsSet)
								groups.emplace_back(group);

							CGenericSelectItemDialog gtDlg;
							if (bIsAction == false)
								gtDlg.SetTitle(_T("Choose Group for the Flow Graph(s)"));
							else
								gtDlg.SetTitle(_T("Choose Group for the AIAction Graph(s)"));

							gtDlg.PreSelectItem(pFlowGraph->GetGroupName());
							gtDlg.SetItems(groups);
							gtDlg.AllowNew(true);
							switch (gtDlg.DoModal())
							{
							case IDOK:
								groupName = gtDlg.GetSelectedItem();
								bChange = true;
								bDoNew = false;
								break;
							case IDNEW:
								// bDoNew  = true; // is true anyway
								break;
							default:
								bDoNew = false;
								break;
							}
						}

						if (bDoNew)
						{
							QStringDialog dlg(bIsAction == false ?
							                  _T("Enter Group Name for the Flow Graph(s)") :
							                  _T("Enter Group Name for the AIAction Graph(s)"));
							dlg.SetString(pFlowGraph->GetGroupName().c_str());
							if (dlg.exec() == QDialog::Accepted)
							{
								bChange = true;
								groupName = dlg.GetString();
							}
						}

						// actually moving all selected graphs to pre-existing or new 'groupname'
						if (bChange)
						{
							size_t nTotalSelectedGraphs = cSelectedGraphs.size();
							for (size_t i = 0; i < nTotalSelectedGraphs; ++i)
							{
								// graph needs to be of the same type than the last selected graph
								if (pFlowGraph && cSelectedGraphs[i]->IsFlowGraph())
								{
									CHyperFlowGraph* pSelectedGraph = static_cast<CHyperFlowGraph*>(cSelectedGraphs[i]);
									if (pSelectedGraph->GetIFlowGraph()->GetType() == pFlowGraph->GetIFlowGraph()->GetType())
									{
									if (pSelectedGraph->GetGroupName() != groupName)
									{
										pSelectedGraph->SetGroupName(groupName.c_str());
										}
									}
								}
							}
						}
					}
				}
			}
			break;

		case ID_GRAPHS_ENABLE_DEBUGGING:
			{
				if (pFlowGraph && m_pFlowGraphDebugger)
				{
					m_pFlowGraphDebugger->RemoveIgnoredFlowgraph(pFlowGraph->GetIFlowGraph());
				}
			}
			break;
		case ID_GRAPHS_DISABLE_DEBUGGING:
			{
				if (pFlowGraph && m_pFlowGraphDebugger)
				{
					m_pFlowGraphDebugger->AddIgnoredFlowgraph(pFlowGraph->GetIFlowGraph());
				}
			}
			break;
		}
	}
}

//////////////////////////////////////////////////////////////////////////
bool CHyperGraphDialog::IsAnEntityFolderOrSubFolder(TreeItem pSelectedItem)
{
	TreeItem pParentItem = nullptr;
	string strGroupName;

	if (IsAssociatedToFlowGraph(pSelectedItem))
	{
		return false;
	}

	pParentItem = m_graphsTreeCtrl.GetParentItem(pSelectedItem);
	strGroupName = m_graphsTreeCtrl.GetItemText(pSelectedItem);

	if (
	  (strGroupName == g_EntitiesFolderName)
	  ||
	  (pParentItem != nullptr && m_graphsTreeCtrl.GetItemText(pParentItem) == g_EntitiesFolderName)
	  )
	{
		return true;
	}

	return false;
}
//////////////////////////////////////////////////////////////////////////
bool CHyperGraphDialog::IsAnEntitySubFolder(TreeItem pSelectedItem)
{
	TreeItem pParentItem = nullptr;
	string strGroupName;

	if (IsAssociatedToFlowGraph(pSelectedItem))
	{
		return false;
	}

	pParentItem = m_graphsTreeCtrl.GetParentItem(pSelectedItem);
	strGroupName = m_graphsTreeCtrl.GetItemText(pParentItem);

	if (pParentItem != nullptr &&
	    (strGroupName != g_AIActionsFolderName) && // I think this would never happen togheter with the other condition...
	    (strGroupName != g_FGModulesFolderName)
	    )
	{
		return true;
	}

	return false;
}
//////////////////////////////////////////////////////////////////////////
bool CHyperGraphDialog::IsGraphEnabled(TreeItem pSelectedItem, bool& boIsEnabled)
{
	CHyperGraph* pGraph = 0;
	CHyperFlowGraph* pFlowGraph = 0;

	pGraph = m_graphsTreeCtrl.GetItemData(pSelectedItem);
	if (pGraph)
	{
		pFlowGraph = pGraph->IsFlowGraph() ? static_cast<CHyperFlowGraph*>(pGraph) : 0;
	}

	if (pFlowGraph)
	{
		if (pFlowGraph->GetAIAction() == 0 && pFlowGraph->GetUIAction() == 0)
		{
			if (!pGraph->IsEnabled())
			{
				boIsEnabled = true;
			}
			else
			{
				boIsEnabled = false;
			}
			return true;
		}
	}

	return false;
}

bool CHyperGraphDialog::IsGraphType(TreeItem pSelectedItem, IFlowGraph::EFlowGraphType type)
{
	CHyperGraph* pGraph = 0;
	CHyperFlowGraph* pFlowGraph = 0;

	pGraph = m_graphsTreeCtrl.GetItemData(pSelectedItem);
	if (pGraph)
	{
		pFlowGraph = pGraph->IsFlowGraph() ? static_cast<CHyperFlowGraph*>(pGraph) : 0;
	}

	if (pFlowGraph)
	{
		return pFlowGraph->GetIFlowGraph()->GetType() == type;
	}
	return false;
}

bool CHyperGraphDialog::IsEnabledForDebugging(TreeItem pSelectedItem)
{
	if (!m_pFlowGraphDebugger)
		return false;

	if (CHyperGraph* pHypergraph = m_graphsTreeCtrl.GetItemData(pSelectedItem))
	{
		if (pHypergraph->IsFlowGraph())
		{
			CHyperFlowGraph* pFlowgraph = static_cast<CHyperFlowGraph*>(pHypergraph);

			return m_pFlowGraphDebugger->IsFlowgraphIgnored(pFlowgraph->GetIFlowGraph()) || m_pFlowGraphDebugger->IsFlowgraphTypeIgnored(pFlowgraph->GetIFlowGraph()->GetType());
		}
	}

	return false;
}

//////////////////////////////////////////////////////////////////////////
bool CHyperGraphDialog::IsOwnedByAnEntity(TreeItem pSelectedItem)
{
	CHyperGraph* pGraph = 0;
	CHyperFlowGraph* pFlowGraph = 0;
	CEntityObject* pOwnerEntity = 0;

	pGraph = m_graphsTreeCtrl.GetItemData(pSelectedItem);
	if (pGraph)
	{
		pFlowGraph = pGraph->IsFlowGraph() ? static_cast<CHyperFlowGraph*>(pGraph) : 0;
	}

	if (pFlowGraph)
	{
		pOwnerEntity = pFlowGraph->GetEntity();
		if (pOwnerEntity)
		{
			return true;
		}
	}
	return false;
}
//////////////////////////////////////////////////////////////////////////
bool CHyperGraphDialog::IsAssociatedToFlowGraph(TreeItem pSelectedItem)
{
	CHyperGraph* pGraph = m_graphsTreeCtrl.GetItemData(pSelectedItem);

	if (pGraph)
	{
		return pGraph->IsFlowGraph();
	}

	return false;
}

void CHyperGraphDialog::ShowBreakpointItem(const SBreakpointItem& breakpointItem)
{
	CHyperFlowGraph* pFlowGraph = GetIEditorImpl()->GetFlowGraphManager()->FindGraph(breakpointItem.flowgraph);
	if (!pFlowGraph)
		return;

	switch (breakpointItem.type)
	{
	case SBreakpointItem::eIT_Graph:
		SetGraph(pFlowGraph);
		m_view.FitFlowGraphToView();
		break;
	case SBreakpointItem::eIT_Node:
	case SBreakpointItem::eIT_Port:
		SetGraph(pFlowGraph);
		if (CFlowNode* pNode = pFlowGraph->FindFlowNode(breakpointItem.addr.node))
		{
			m_view.CenterViewAroundNode(pNode);
			pFlowGraph->UnselectAll();
			pNode->SetSelected(true);
		}
		break;
	}
}

void CHyperGraphDialog::GetGraphPrettyName(CHyperGraph* pGraph, string& computedName, bool shortVersion)
{
	if (pGraph)
	{
		if (!pGraph->IsFlowGraph())
			computedName = pGraph->GetName();
		else
		{
			CHyperFlowGraph* pFlowGraph = static_cast<CHyperFlowGraph*>(pGraph);
			if (pFlowGraph->GetIFlowGraph()->GetType() == IFlowGraph::eFGT_Default)
			{
				CEntityObject* pEntity = pFlowGraph->GetEntity();
				if (pEntity)
				{
					if (pEntity->IsPartOfPrefab())
					{
						if (CPrefabObject* pPrefab = (CPrefabObject*)pEntity->GetPrefab())
						{
							computedName.Format("[Prefab] %s : %s : ", pPrefab->GetPrefabItem()->GetFullName(), pPrefab->GetName().c_str());
						}
					}
					else
					{
						computedName.Format("[Entity] ");
						if (!shortVersion && !pFlowGraph->GetGroupName().empty())
						{
							const string tmp = computedName;
							computedName.Format("%s%s : ", tmp.c_str(), pFlowGraph->GetGroupName().c_str());
						}
					}
				}
				else
				{
					computedName.Format("[Files] ");
				}
				const string tmp = computedName;
				computedName.Format("%s%s", tmp.c_str(), pFlowGraph->GetName());
			}
			else
			{
				computedName = pFlowGraph->GetIFlowGraph()->GetDebugName();
			}
		}

		if (!shortVersion && !pGraph->GetFilename().empty())
		{
			const string tmp = computedName;
			computedName.Format("%s   (%s)", tmp.c_str(), pGraph->GetFilename().c_str());
		}
	}
}
