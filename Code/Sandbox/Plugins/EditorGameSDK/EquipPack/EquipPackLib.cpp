// Copyright 2004-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "EquipPackLib.h"
#include "EquipPack.h"

#include <CrySandbox/IEditorGame.h>
#include <CryString/CryPath.h>
#include <CrySystem/File/ICryPak.h>
#include <CrySystem/XML/IXml.h>
#include <IEditorMfcFree.h>

#include "UIEnumsDatabase.h"

#define EQUIPMENTPACKS_PATH "/Libs/EquipmentPacks/"

CEquipPackLib CEquipPackLib::s_rootEquips;

CEquipPackLib::CEquipPackLib()
{
}

CEquipPackLib::~CEquipPackLib()
{
	Reset();
}

CEquipPack* CEquipPackLib::CreateEquipPack(const string& name)
{
	TEquipPackMap::iterator iter = m_equipmentPacks.find(name);
	if (iter != m_equipmentPacks.end())
		return 0;

	CEquipPack* pPack = new CEquipPack(this);
	if (!pPack)
		return 0;
	pPack->SetName(name);
	m_equipmentPacks.insert(TEquipPackMap::value_type(name, pPack));

	UpdateEnumDatabase();

	return pPack;
}

// currently we ignore the bDeleteFromDisk.
// will have to be manually removed via Source control
bool CEquipPackLib::RemoveEquipPack(const string& name, bool /* bDeleteFromDisk */)
{
	TEquipPackMap::iterator iter = m_equipmentPacks.find(name);
	if (iter == m_equipmentPacks.end())
		return false;
	delete iter->second;
	m_equipmentPacks.erase(iter);
	UpdateEnumDatabase();

	return true;
}

CEquipPack* CEquipPackLib::FindEquipPack(const string& name)
{
	TEquipPackMap::iterator iter = m_equipmentPacks.find(name);
	if (iter == m_equipmentPacks.end())
		return 0;
	return iter->second;
}

bool CEquipPackLib::RenameEquipPack(const string& name, const string& newName)
{
	TEquipPackMap::iterator iter = m_equipmentPacks.find(name);
	if (iter == m_equipmentPacks.end() || newName.IsEmpty())
		return false;
	if (name == newName)
		return true;
	if (m_equipmentPacks.find(newName) != m_equipmentPacks.end())
		return false;

	CEquipPack* pPack = iter->second;
	const auto inserted = m_equipmentPacks.insert(TEquipPackMap::value_type(newName, pPack));
	if (!inserted.second)
		return false;

	pPack->SetName(newName);
	m_equipmentPacks.erase(iter);

	UpdateEnumDatabase();

	return true;
}

bool CEquipPackLib::LoadLibs(bool bExportToGame)
{
	IEquipmentSystemInterface* pESI = EditorMfcFree::GetEquipmentSystem();
	if (bExportToGame && pESI)
	{
		pESI->DeleteAllEquipmentPacks();
	}

	string path = PathUtil::GetGameFolder() + EQUIPMENTPACKS_PATH;
	std::vector<string> files;
	ICryPak* pCryPak = GetIEditor()->GetSystem()->GetIPak();
	_finddata_t findData;
	const intptr_t findHandle = pCryPak->FindFirst(PathUtil::Make(path, "*.xml"), &findData);
	if (findHandle != -1)
	{
		do
		{
			if (!(findData.attrib & _A_SUBDIR) && findData.name[0] != '.')
				files.emplace_back(findData.name);
		}
		while (pCryPak->FindNext(findHandle, &findData) >= 0);
		pCryPak->FindClose(findHandle);
	}

	for (const string& file : files)
	{
		string filename = path;
		filename += file;
		// CryLogAlways("Filename '%s'", filename);

		XmlNodeRef node = XmlHelpers::LoadXmlFromFile(filename);
		if (node == 0)
		{
			CryWarning(VALIDATOR_MODULE_EDITOR, VALIDATOR_WARNING, "CEquipPackLib:LoadLibs: Cannot load pack from file '%s'", filename.GetString());
			continue;
		}

		if (node->isTag("EquipPack") == false)
		{
			CryWarning(VALIDATOR_MODULE_EDITOR, VALIDATOR_WARNING, "CEquipPackLib:LoadLibs: File '%s' is not an equipment pack. Skipped.", filename.GetString());
			continue;
		}

		XmlString packName;
		if (!node->getAttr("name", packName))
			packName = "Unnamed";

		CEquipPack* pPack = CreateEquipPack(packName);
		if (pPack == 0)
			continue;
		pPack->Load(node);
		pPack->SetModified(false);

		if (bExportToGame && pESI)
		{
			pESI->LoadEquipmentPack(node);
		}
	}

	return true;
}

bool CEquipPackLib::SaveLibs(bool bExportToGame)
{
	IEquipmentSystemInterface* pESI = EditorMfcFree::GetEquipmentSystem();
	if (bExportToGame && pESI)
	{
		pESI->DeleteAllEquipmentPacks();
	}

	string libsPath = PathUtil::GetGameFolder() + EQUIPMENTPACKS_PATH;
	if (!libsPath.IsEmpty())
		gEnv->pCryPak->MakeDir(libsPath);

	for (TEquipPackMap::iterator iter = m_equipmentPacks.begin(); iter != m_equipmentPacks.end(); ++iter)
	{
		CEquipPack* pPack = iter->second;
		XmlNodeRef packNode = XmlHelpers::CreateXmlNode("EquipPack");
		pPack->Save(packNode);
		if (pPack->IsModified())
		{
			string path(libsPath);
			path += iter->second->GetName();
			path += ".xml";
			bool bOK = XmlHelpers::SaveXmlNode(packNode, path.GetString());
			if (bOK)
				pPack->SetModified(false);
		}
		if (bExportToGame && pESI)
		{
			pESI->LoadEquipmentPack(packNode);
		}
	}
	return true;
}

void CEquipPackLib::Serialize(XmlNodeRef& xmlNode, bool bLoading, bool bResetWhenLoad)
{
	if (!xmlNode)
		return;
	if (bLoading)
	{
		if (bResetWhenLoad)
			Reset();
		XmlNodeRef equipXMLNode = xmlNode->findChild("EquipPacks");
		if (equipXMLNode)
		{
			for (int i = 0; i < equipXMLNode->getChildCount(); ++i)
			{
				XmlNodeRef node = equipXMLNode->getChild(i);
				if (node->isTag("EquipPack") == false)
					continue;
				XmlString packName;
				if (!node->getAttr("name", packName))
				{
					CryLog("Warning: Unnamed EquipPack found !");
					packName = "Unnamed";
					node->setAttr("name", packName);
				}
				CEquipPack* pCurPack = CreateEquipPack(packName);
				if (!pCurPack)
				{
					CryLog("Warning: Unable to create EquipPack %s !", packName.GetString());
					continue;
				}
				pCurPack->Load(node);
				pCurPack->SetModified(false);
				if (IEquipmentSystemInterface* pEquipmentSystem = EditorMfcFree::GetEquipmentSystem())
					pEquipmentSystem->LoadEquipmentPack(node);
			}
		}
	}
	else
	{
		XmlNodeRef equipXMLNode = xmlNode->newChild("EquipPacks");
		for (TEquipPackMap::iterator iter = m_equipmentPacks.begin(); iter != m_equipmentPacks.end(); ++iter)
		{
			XmlNodeRef packNode = equipXMLNode->newChild("EquipPack");
			iter->second->Save(packNode);
		}
	}
}

void CEquipPackLib::Reset()
{
	for (TEquipPackMap::iterator iter = m_equipmentPacks.begin(); iter != m_equipmentPacks.end(); ++iter)
	{
		delete iter->second;
	}
	m_equipmentPacks.clear();
}

void CEquipPackLib::UpdateEnumDatabase()
{
	CUIEnumsDatabase* enumDB = GetIEditor()->GetUIEnumsDatabase();

	std::vector<string> equipmentItems;

	for (auto iter = m_equipmentPacks.begin(); iter != m_equipmentPacks.end(); ++iter)
	{
		equipmentItems.push_back(iter->first);
	}

	enumDB->SetEnumStrings("SandboxEquipmentDatabase", equipmentItems);
}

void CEquipPackLib::ExportToGame()
{
	IEquipmentSystemInterface* pESI = EditorMfcFree::GetEquipmentSystem();
	if (pESI)
	{
		pESI->DeleteAllEquipmentPacks();
		for (TEquipPackMap::iterator iter = m_equipmentPacks.begin(); iter != m_equipmentPacks.end(); ++iter)
		{
			XmlNodeRef packNode = XmlHelpers::CreateXmlNode("EquipPack");
			iter->second->Save(packNode);
			pESI->LoadEquipmentPack(packNode);
		}
	}
}
