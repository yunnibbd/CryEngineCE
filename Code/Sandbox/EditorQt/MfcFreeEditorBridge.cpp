// Copyright 2001-2026 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"

#include <IEditorMfcFree.h>

#include "GameEngine.h"
#include "GameExporter.h"
#include "HyperGraph/FlowGraph.h"
#include "HyperGraph/FlowGraphManager.h"
#include "IEditorImpl.h"
#include "ViewManager.h"
#include "Viewport.h"

#include <CryAISystem/IAIAction.h>
#include <CryAISystem/IAISystem.h>

namespace EditorMfcFree
{

IEquipmentSystemInterface* GetEquipmentSystem()
{
	CEditorImpl* const pEditor = GetIEditorImpl();
	CGameEngine* const pGameEngine = pEditor ? pEditor->GetGameEngine() : nullptr;
	return pGameEngine ? pGameEngine->GetIEquipmentSystemInterface() : nullptr;
}

void UnregisterDeprecatedPropertyEditor(int propertyType)
{
	CEditorImpl* const pEditor = GetIEditorImpl();
	if (!pEditor)
		return;

	std::function<bool(const string&, string&)> emptyHandler;
	pEditor->RegisterDeprecatedPropertyEditor(propertyType, emptyHandler);
}

bool OpenSmartObjectAction(const char* actionName)
{
	if (!actionName || !*actionName || !gEnv->pAISystem)
		return false;

	IAIAction* pAction = gEnv->pAISystem->GetAIActionManager()->GetAIAction(actionName);
	if (!pAction)
		return false;

	CFlowGraphManager* pManager = GetIEditor()->GetFlowGraphManager();
	CHyperFlowGraph* pFlowGraph = pManager ? pManager->FindGraphForAction(pAction) : nullptr;
	if (!pFlowGraph)
		return false;

	pManager->OpenView(pFlowGraph);
	return true;
}

bool TryGetCurrentGameExportContext(string& levelPakPath, CPakFile*& pPakFile)
{
	pPakFile = nullptr;
	CGameExporter* const pExporter = CGameExporter::GetCurrentExporter();
	if (!pExporter)
		return false;

	SLevelPakHelper& levelPak = pExporter->GetLevelPack();
	levelPakPath = levelPak.m_sPath;
	pPakFile = &levelPak.m_pakFile;
	return true;
}

bool TryGetGameViewportViewTM(Matrix34& viewTM)
{
	CEditorImpl* const pEditor = GetIEditorImpl();
	CViewManager* const pViewManager = pEditor ? pEditor->GetViewManager() : nullptr;
	const CViewport* const pViewport = pViewManager ? pViewManager->GetGameViewport() : nullptr;
	if (!pViewport)
		return false;

	viewTM = pViewport->GetViewTM();
	return true;
}

bool TryGetActiveViewportViewTM(Matrix34& viewTM)
{
	CEditorImpl* const pEditor = GetIEditorImpl();
	CViewManager* const pViewManager = pEditor ? pEditor->GetViewManager() : nullptr;
	const CViewport* const pViewport = pViewManager ? pViewManager->GetActiveViewport() : nullptr;
	if (!pViewport)
		return false;

	viewTM = pViewport->GetViewTM();
	return true;
}

bool SetActiveViewportViewTM(const Matrix34& viewTM)
{
	CEditorImpl* const pEditor = GetIEditorImpl();
	CViewManager* const pViewManager = pEditor ? pEditor->GetViewManager() : nullptr;
	CViewport* const pViewport = pViewManager ? pViewManager->GetActiveViewport() : nullptr;
	if (!pViewport)
		return false;

	pViewport->SetViewTM(viewTM);
	return true;
}

bool AddGameViewportPostRenderer(IPostRenderer* pPostRenderer)
{
	if (!pPostRenderer)
		return false;

	CEditorImpl* const pEditor = GetIEditorImpl();
	CViewManager* const pViewManager = pEditor ? pEditor->GetViewManager() : nullptr;
	CViewport* const pViewport = pViewManager ? pViewManager->GetGameViewport() : nullptr;
	if (!pViewport)
		return false;

	pViewport->AddPostRenderer(pPostRenderer);
	return true;
}

bool RemoveGameViewportPostRenderer(IPostRenderer* pPostRenderer)
{
	if (!pPostRenderer)
		return false;

	CEditorImpl* const pEditor = GetIEditorImpl();
	CViewManager* const pViewManager = pEditor ? pEditor->GetViewManager() : nullptr;
	if (!pViewManager)
		return false;

	// The viewport that accepted the renderer may no longer be the current game
	// viewport. Search all live viewports so plugin shutdown removes the callback
	// from its actual owner before the plugin code is unloaded.
	bool removed = false;
	const int viewCount = pViewManager->GetViewCount();
	for (int viewIndex = 0; viewIndex < viewCount; ++viewIndex)
	{
		if (CViewport* const pViewport = pViewManager->GetView(viewIndex))
			removed = pViewport->RemovePostRenderer(pPostRenderer) || removed;
	}

	return removed;
}

} // namespace EditorMfcFree
