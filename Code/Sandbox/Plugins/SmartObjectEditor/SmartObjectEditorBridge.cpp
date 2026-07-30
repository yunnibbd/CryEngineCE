// Copyright 2005-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "SmartObjectEditorBridge.h"

#include "AI/AIManager.h"

#include <IEditorMfcFree.h>

#include <CryAISystem/IAgent.h>
#include <CryAISystem/IAISystem.h>

bool OpenSmartObjectAction(const char* actionName)
{
	return EditorMfcFree::OpenSmartObjectAction(actionName);
}

bool CreateAndOpenSmartObjectAction(string& actionName)
{
	string filename;
	if (!GetIEditor()->GetAIManager()->NewAction(filename))
		return false;

	actionName = PathUtil::GetFileName(filename.c_str());
	return OpenSmartObjectAction(actionName.c_str());
}

std::vector<SSmartObjectTemplateInfo> GetSmartObjectTemplates()
{
	std::vector<SSmartObjectTemplateInfo> result;
	IAIManager* pAIManager = GetIEditor()->GetAIManager();
	if (!pAIManager)
		return result;

	const MapTemplates& templates = pAIManager->GetMapTemplates();
	result.reserve(templates.size());
	for (const auto& entry : templates)
	{
		const CSOTemplate* pTemplate = entry.second;
		if (pTemplate)
			result.push_back({ entry.first, pTemplate->name, pTemplate->description });
	}
	return result;
}
