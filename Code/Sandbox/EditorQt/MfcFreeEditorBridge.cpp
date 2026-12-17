// Copyright 2001-2026 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"

#include <IEditorMfcFree.h>
#include "CryEdit.h"
#include "CryEditDoc.h"
#include "Material/MaterialManager.h"
#include "Material/Material.h"
#include "Objects/ObjectLayerManager.h"
#include "Objects/ObjectLayer.h"
#include <IObjectManager.h>
#include <Objects/BaseObject.h>
#include <PathUtils.h>
#include <QFileInfo>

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

string GetLevelDocumentPath()
{
	const auto* pDocument = GetIEditorImpl()->GetDocument();
	return pDocument ? pDocument->GetPathName() : string();
}

void RequestEditorTick()
{
	if (auto* app = CCryEditApp::GetInstance())
		app->ForceNextIdleProcessing();
}

bool HasUnsavedLevelChanges()
{
	const auto* pDocument = GetIEditorImpl()->GetDocument();
	// The startup placeholder can already have its modified flag set. Match
	// CCryEditDoc::CanClose for a document that has never loaded a level.
	return pDocument && pDocument->IsDocumentReady() && pDocument->HasUnsavedLevelChanges();
}

EOpenLevelResult OpenLevelDocument(const char* absolutePath)
{
	auto* pEditor = GetIEditorImpl();
	auto* pDoc = pEditor->GetDocument();
	if (!pDoc || pDoc->IsLevelBeingLoaded() || pDoc->IsClosing() || pEditor->IsInGameMode()
	    || pEditor->GetGameEngine()->GetSimulationMode())
		return EOpenLevelResult::Busy;
	if (HasUnsavedLevelChanges())
		return EOpenLevelResult::UnsavedChanges;
	if (!absolutePath || !*absolutePath)
		return EOpenLevelResult::Failed;
	const string expected = PathUtil::AbsolutePathToCryPakPath(absolutePath);
	if (!pEditor->IsDocumentReady() || stricmp(expected, pDoc->GetPathName()) != 0)
		pDoc = CCryEditApp::GetInstance()->LoadLevel(absolutePath);
	return pDoc && pEditor->IsDocumentReady() && stricmp(expected, pDoc->GetPathName()) == 0
		? EOpenLevelResult::Opened : EOpenLevelResult::Failed;
}

static CBaseObject* CreateLayerObject(const char* layer, const char* name, const char* geometry, const Matrix34& transform,
                                      const char* className, bool newLayer)
{
	auto* pEditor = GetIEditorImpl();
	auto* pObjects = pEditor->GetObjectManager();
	auto* pLayers = pObjects->GetLayersManager();
	if (!pEditor->IsDocumentReady() || pEditor->IsInGameMode() || pEditor->GetGameEngine()->GetSimulationMode() || pObjects->FindObject(name))
		return nullptr;
	auto* pPrevious = pLayers->GetCurrentLayer();
	auto* pLayer = pLayers->FindLayerByFullName(layer);
	if (newLayer)
	{
		for (const auto* other : pLayers->GetLayers())
			if (stricmp(other->GetName(), layer) == 0)
				return nullptr;
	}
	// The native FBX importer initially creates a white material. A generator
	// can have bound the project's textures after that import completed.
	const string materialName = PathUtil::RemoveExtension(string(geometry));
	if (auto* material = pEditor->GetMaterialManager()->LoadMaterial(materialName, false))
	{
		if (!material->IsModified())
			material->Reload();
	}
	if (!pLayer)
		pLayer = pLayers->CreateLayer(layer);
	if (!pLayer || !pLayer->IsVisible() || pLayer->IsFrozen() || pLayer->GetLayerType() != eObjectLayerType_Layer)
		return nullptr;
	pLayers->SetCurrentLayer(pLayer);
	auto* pObject = pObjects->NewObject(className, nullptr, geometry);
	if (pPrevious)
		pLayers->SetCurrentLayer(pPrevious);
	if (pObject)
	{
		pObject->SetName(name);
		pObject->SetWorldTM(transform);
	}
	return pObject;
}

CBaseObject* CreateBrushOnLayer(const char* layer, const char* name, const char* geometry, const Matrix34& transform)
{
	return CreateLayerObject(layer, name, geometry, transform, "Brush", false);
}

CBaseObject* CreateModelOnNewLayer(const char* layer, const char* name, const char* geometry, const Matrix34& transform)
{
	const char* extension = PathUtil::GetExt(geometry);
	if (!extension || (stricmp(extension, "cgf") && stricmp(extension, "cdf")))
		return nullptr;
	const char* className = stricmp(extension, "cdf") == 0 ? "EntityWithAnimatedMeshComponent" : "Brush";
	return CreateLayerObject(layer, name, geometry, transform, className, true);
}

bool SaveNewObjectLayer(CBaseObject* pObject)
{
	if (!pObject || !pObject->GetLayer() || !GetIEditorImpl()->IsDocumentReady())
		return false;
	auto* objects = GetIEditorImpl()->GetObjectManager();
	auto* layers = objects->GetLayersManager();
	auto* layer = layers->FindLayer(pObject->GetLayer()->GetGUID());
	if (!layer || layer->GetParentIObjectLayer() || layer->GetChildCount())
		return false;
	const QString path = QString::fromUtf8(layer->GetLayerFilepath().c_str());
	CBaseObjectsArray contents;
	objects->GetObjects(contents, layer);
	if (contents.size() != 1 || contents.front() != pObject || QFileInfo::exists(path))
		return false;
	layers->SaveLayer(layer);
	return QFileInfo::exists(path);
}

bool QueryLayerModified(IObjectLayer* layer, bool& modified)
{
	auto* editor = GetIEditorImpl();
	auto* doc = editor->GetDocument();
	if (!layer || !doc || !doc->IsDocumentReady() || doc->IsLevelBeingLoaded() || doc->IsClosing()
	    || editor->IsInGameMode() || editor->GetGameEngine()->GetSimulationMode())
		return false;
	auto* current = editor->GetObjectManager()->GetLayersManager()->FindLayer(layer->GetGUID());
	if (!current || current != layer)
		return false;
	modified = current->IsModified();
	return true;
}

bool ReloadObjectLayer(IObjectLayer* layer, bool discardModified)
{
	bool modified = false;
	if (!QueryLayerModified(layer, modified) || (modified && !discardModified) || layer->IsFolder()
	    || layer->GetParentIObjectLayer() || layer->GetChildCount())
		return false;
	auto* manager = GetIEditorImpl()->GetObjectManager()->GetLayersManager();
	const CryGUID target = layer->GetGUID();
	auto* previous = manager->GetCurrentLayer();
	if (!previous || !manager->CanModifyLayers() || manager->FindLayer(target)->GetLayerType() != eObjectLayerType_Layer)
		return false;
	const CryGUID active = previous->GetGUID();
	const bool reloaded = manager->ReloadLayer(layer);
	// ReloadLayer destroys the previous object and selects the replacement.
	if (auto* restore = manager->FindLayer(active))
		manager->SetCurrentLayer(restore);
	return reloaded && manager->FindLayer(target) != nullptr;
}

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
