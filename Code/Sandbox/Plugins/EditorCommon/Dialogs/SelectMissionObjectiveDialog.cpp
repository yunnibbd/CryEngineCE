// Copyright 2006-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "SelectMissionObjectiveDialog.h"

#include <IEditor.h>
#include <IResourceSelectorHost.h>
#include <PathUtils.h>

#include <CryString/UnicodeFunctions.h>
#include <CrySystem/File/ICryPak.h>
#include <CrySystem/ILocalizationManager.h>
#include <CrySystem/ISystem.h>

#include <QDialog>
#include <io.h>

namespace
{
bool FileExists(const char* path)
{
	_finddata_t foundData = {};
	ICryPak* pPak = GetIEditor()->GetSystem()->GetIPak();
	const intptr_t findHandle = pPak->FindFirst(path, &foundData);
	if (findHandle == -1)
		return false;
	pPak->FindClose(findHandle);
	return (foundData.attrib & _A_SUBDIR) == 0;
}
}

CSelectMissionObjectiveDialog::CSelectMissionObjectiveDialog(QWidget* pParent)
	: CGenericSelectItemDialog(pParent)
{
}

bool CSelectMissionObjectiveDialog::OnInitDialog()
{
	SetTitle("Select MissionObjective");
	SetMode(eMODE_TREE);
	ShowDescription(true);
	return CGenericSelectItemDialog::OnInitDialog();
}

void CSelectMissionObjectiveDialog::GetItems(std::vector<SItem>& outItems)
{
	string path = PathUtil::GetGameFolder() + "/Libs/UI/";
	if (!FileExists("Libs/UI/Objectives_global.xml") && FileExists("Libs/UI/Objectives_new.xml"))
	{
		CryWarning(VALIDATOR_MODULE_GAME, VALIDATOR_WARNING,
			"File 'Objectives_new.xml' is deprecated and should be renamed to 'Objectives_global.xml'");
		path += "Objectives_new.xml";
	}
	else
	{
		path += "Objectives_global.xml";
	}
	GetItemsInternal(outItems, path.c_str(), false);

	string xmlPath = PathUtil::Make(GetIEditor()->GetLevelPath(), "LevelData");
	xmlPath = PathUtil::Make(xmlPath, "Objectives.xml");
	GetItemsInternal(outItems, xmlPath.c_str(), true);
}

void CSelectMissionObjectiveDialog::GetItemsInternal(std::vector<SItem>& outItems, const char* path, bool isOptional)
{
	if (isOptional && !FileExists(path))
		return;

	XmlNodeRef missionObjectives = GetISystem()->LoadXmlFromFile(path);
	if (!missionObjectives)
	{
		if (!isOptional)
			CryWarning(VALIDATOR_MODULE_EDITOR, VALIDATOR_ERROR, "Error while loading MissionObjective file '%s'", path);
		return;
	}

	for (int tag = 0; tag < missionObjectives->getChildCount(); ++tag)
	{
		XmlNodeRef mission = missionObjectives->getChild(tag);
		const char* levelName = nullptr;
		if (!mission->getAttr("name", &levelName))
			levelName = mission->getTag();

		for (int index = 0; index < mission->getChildCount(); ++index)
		{
			XmlNodeRef objectiveNode = mission->getChild(index);
			string id = levelName;
			id += ".";
			id += objectiveNode->getTag();

			const char* attribute = nullptr;
			const char* objective = nullptr;
			const char* text = nullptr;
			if (objectiveNode->getAttributeByIndex(0, &attribute, &objective)
				&& objectiveNode->getAttributeByIndex(1, &attribute, &text))
			{
				m_objMap[id] = { objective, text };
				SItem item;
				item.name = id;
				outItems.push_back(item);
			}
			else if (!isOptional)
			{
				CryWarning(VALIDATOR_MODULE_EDITOR, VALIDATOR_ERROR, "Error while loading MissionObjective file '%s'", path);
				return;
			}
		}
	}
}

void CSelectMissionObjectiveDialog::ItemSelected()
{
	const auto iter = m_objMap.find(m_selectedItem);
	if (iter == m_objMap.end())
	{
		SetDescriptionText("<No Objective Selected>");
		return;
	}

	string objectiveText = iter->second.shortText;
	if (!objectiveText.empty() && objectiveText[0] == '@')
	{
		SLocalizedInfoGame localizedInfo;
		const bool found = gEnv->pSystem->GetLocalizationManager()->GetLocalizedInfoByKey(objectiveText.c_str() + 1, localizedInfo);
		string description = "Label: ";
		description += objectiveText;
		if (found)
		{
			description += "\r\nPlain Text: ";
			description += localizedInfo.sUtf8TranslatedText;
		}
		objectiveText = description;
	}
	SetDescriptionText(objectiveText);
}

namespace
{
SResourceSelectionResult ShowMissionObjectiveDialog(const SResourceSelectorContext&, const char* previousValue)
{
	CSelectMissionObjectiveDialog dialog;
	dialog.PreSelectItem(previousValue);
	const bool accepted = dialog.DoModal() == QDialog::Accepted;
	SResourceSelectionResult result{ accepted, previousValue };
	if (accepted)
		result.selectedResource = dialog.GetSelectedItem().c_str();
	return result;
}

REGISTER_RESOURCE_SELECTOR("Missions", ShowMissionObjectiveDialog, "icons:General/Folder_Tinted.ico")
}
