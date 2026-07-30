// Copyright 2004-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "stdafx.h"
#include "XmlArchive.h"
#include "Util/EditorBinaryArchive.h"
#include "Util/PakFile.h"
#include "QtUtil.h"
#include <IEditor.h>
#include <QDir>
#include <QFile>

bool CXmlArchive::Load(const string& file)
{
	bLoading = true;

	QFile dataFile(QtUtil::ToQString(file));
	if (!dataFile.open(QIODevice::ReadOnly))
	{
		CryLog("Warning: Loading of %s failed", (const char*)file);
		return false;
	}
	CEditorBinaryArchive ar(dataFile, CEditorBinaryArchive::Mode::Load);

	string str;
	ar >> str;

	try
	{
		pNamedData->Serialize(ar);
	}
	catch (...)
	{
		CryLog("Error: Can't load xml file: '%s'! File corrupted. Binary file possibly was corrupted by Source Control if it was marked like text format.", (const char*)file);
		return false;
	}

	root = XmlHelpers::LoadXmlFromBuffer(str.data(), str.length());
	if (!root)
	{
		CryLog("Warning: Loading of %s failed", (const char*)file);
	}

	if (root)
	{ 
		return true;
	}

	return false;
}

void CXmlArchive::Save(const string& file)
{
	if (!root)
	{
		return;
	}

	string filename(file);
	if (GetIEditor()->GetConsoleVar("ed_lowercasepaths"))
		filename = filename.MakeLower();

	// We can not use ICryPak::MakeDir here because it uses its own "lowercase" logic, which can conflict with "ed_lowercasepaths".
	QDir dir;
	dir.mkpath(QtUtil::ToQString(PathUtil::GetPathWithoutFilename(file.c_str())));

	bLoading = false;

	QFile dataFile(QtUtil::ToQString(filename));
	if (!dataFile.open(QIODevice::WriteOnly | QIODevice::Truncate))
	{
		CryLog("Warning: Saving of %s failed", filename.GetBuffer());
		return;
	}
	CEditorBinaryArchive ar(dataFile, CEditorBinaryArchive::Mode::Store);

	_smart_ptr<IXmlStringData> pXmlStrData = root->getXMLData(5000000);

	string str = pXmlStrData->GetString();
	ar << str;

	pNamedData->Serialize(ar);
}

bool CXmlArchive::SaveToPak(const string& levelPath, CPakFile& pakFile)
{
	CRY_PROFILE_FUNCTION(PROFILE_LOADING_ONLY);
	_smart_ptr<IXmlStringData> pXmlStrData = root->getXMLData(5000000);

	// Save xml file.
	string xmlFilename = "Level.editor_xml";
	pakFile.UpdateFile(xmlFilename, (void*)pXmlStrData->GetString(), pXmlStrData->GetStringLength());

	CryLog("Saving pak file %s", (const char*)pakFile.GetArchive()->GetFullPath());

	pNamedData->Save(pakFile);
	return true;
}

bool CXmlArchive::LoadFromPak(const string& levelPath)
{
	string xmlFilename = levelPath + "Level.editor_xml";
	root = XmlHelpers::LoadXmlFromFile(xmlFilename);
	if (!root)
	{
		return false;
	}

	return pNamedData->Load(levelPath);
}

bool CXmlArchive::SaveToFile(const string& filepath)
{
	CRY_PROFILE_FUNCTION(PROFILE_LOADING_ONLY);

	if (!root->saveToFile(filepath))
	{
		return false;
	}

	pNamedData->Save(PathUtil::GetPathWithoutFilename(filepath));
	return true;
}

bool CXmlArchive::LoadFromFile(const string& filepath)
{
	root = XmlHelpers::LoadXmlFromFile(filepath);
	if (!root)
	{
		return false;
	}

	return pNamedData->Load(PathUtil::GetPathWithoutFilename(filepath));
}
