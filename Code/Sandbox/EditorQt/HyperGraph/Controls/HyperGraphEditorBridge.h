// Copyright 2005-2026 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

class CHyperGraph;
class CHyperGraphDialog;
class CFlowNode;
struct IHyperGraph;
struct IFlowGraph;

// Narrow boundary between the HyperGraph model/manager and the legacy editor
// frame. The implementation belongs to HyperGraphEditorWnd.cpp until that
// frame is replaced by its Qt counterpart.
CHyperGraphDialog* OpenHyperGraphEditor(IHyperGraph* pGraph);
void SetHyperGraphEditorEventProcessing(bool active, bool refreshGraphTree);
void SetCurrentHyperGraphInEditor(CHyperGraph* pGraph);
void OpenHyperGraphTokenEditor();
void FindHyperGraphTokenUsages(const char* tokenName);
void FindHyperGraphPrefabUsages(const char* prefabName);
bool DetachCurrentHyperGraphAIAction(string& actionName);
bool DetachCurrentHyperGraphCustomAction(string& actionName);
IFlowGraph* GetCurrentHyperGraphFlowGraph();
void CenterHyperGraphViewAroundNode(CFlowNode* pNode);
void ClearHyperGraphEditorBreakpoints();
void NotifyHyperGraphViewSelectionChanged();
void SendHyperGraphEditorCommand(unsigned int commandId);
