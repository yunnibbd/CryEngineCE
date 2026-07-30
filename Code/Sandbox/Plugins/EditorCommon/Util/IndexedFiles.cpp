// Copyright 2010-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "IndexedFiles.h"

#include <IEditor.h>
#include <PathUtils.h>

#include <CrySystem/File/ICryPak.h>
#include <CrySystem/ISystem.h>
#include <CryThreading/IThreadManager.h>

#include <cassert>
#include <cstring>
#include <io.h>

namespace
{
bool ScanDirectoryFiles(const string& root, const string& path, const string& fileSpec, CIndexedFiles::FileArray& files)
{
	const string directory = PathUtil::AddBackslash(root + path);
	const string filter = PathUtil::Make(directory, fileSpec);
	ICryPak* pPak = GetIEditor()->GetSystem()->GetIPak();

	_finddata_t foundData = {};
	const intptr_t findHandle = pPak->FindFirst(filter, &foundData);
	if (findHandle == -1)
		return false;

	bool anyFound = false;
	do
	{
		if (foundData.name[0] == '.' || (foundData.attrib & _A_SUBDIR))
			continue;

		CIndexedFiles::FileDesc file;
		file.filename = path + foundData.name;
		file.attrib = foundData.attrib;
		file.size = foundData.size;
		file.time_access = foundData.time_access;
		file.time_create = foundData.time_create;
		file.time_write = foundData.time_write;
		files.push_back(file);
		anyFound = true;
	}
	while (pPak->FindNext(findHandle, &foundData) == 0);
	pPak->FindClose(findHandle);
	return anyFound;
}

int ScanDirectoryRecursive(const string& root, const string& path, const string& fileSpec,
	CIndexedFiles::FileArray& files, bool recursive, bool addDirectories,
	CIndexedFiles::ScanDirectoryUpdateCallback updateCallback)
{
	const string directory = PathUtil::AddBackslash(root + path);
	if (updateCallback)
	{
		string message;
		message.Format("Scanning %s...", directory.c_str());
		if (!updateCallback(message))
			return -1;
	}

	bool anyFound = ScanDirectoryFiles(root, PathUtil::AddBackslash(path), fileSpec, files);
	if (!recursive)
		return anyFound ? 1 : 0;

	ICryPak* pPak = GetIEditor()->GetSystem()->GetIPak();
	_finddata_t foundData = {};
	const intptr_t findHandle = pPak->FindFirst(PathUtil::Make(directory, "*.*"), &foundData);
	if (findHandle == -1)
		return anyFound ? 1 : 0;

	do
	{
		if (foundData.name[0] == '.' || !(foundData.attrib & _A_SUBDIR))
			continue;

		const string childPath = PathUtil::AddBackslash(path + foundData.name);
		if (addDirectories)
		{
			CIndexedFiles::FileDesc directoryEntry;
			directoryEntry.filename = path + foundData.name;
			directoryEntry.attrib = foundData.attrib;
			directoryEntry.size = foundData.size;
			directoryEntry.time_access = foundData.time_access;
			directoryEntry.time_create = foundData.time_create;
			directoryEntry.time_write = foundData.time_write;
			files.push_back(directoryEntry);
		}

		const int result = ScanDirectoryRecursive(root, childPath, fileSpec, files, true, addDirectories, updateCallback);
		if (result == -1)
		{
			pPak->FindClose(findHandle);
			return -1;
		}
		anyFound |= result == 1;
	}
	while (pPak->FindNext(findHandle, &foundData) == 0);
	pPak->FindClose(findHandle);
	return anyFound ? 1 : 0;
}

bool ScanDirectory(const string& root, const string& file, CIndexedFiles::FileArray& files,
	bool recursive, bool addDirectories, CIndexedFiles::ScanDirectoryUpdateCallback updateCallback = nullptr)
{
	const string fileSpec = PathUtil::GetFile(file);
	const string localPath = PathUtil::GetPathWithoutFilename(file);
	return ScanDirectoryRecursive(PathUtil::AddBackslash(root), localPath, fileSpec, files,
		recursive, addDirectories, updateCallback) > 0;
}
}

class CIndexedFiles::CFileIndexingThread : public IThread
{
public:
	CFileIndexingThread() : m_abort(false) {}

	void ThreadEntry() override
	{
		CIndexedFiles::GetDB().Initialize(PathUtil::GetGameFolder(), UpdateCallback);
		CryInterlockedAdd(&CIndexedFiles::s_indexingDone, 1);
	}

	void SignalStopWork() { m_abort = true; }

private:
	static bool UpdateCallback(const string&)
	{
		return !CIndexedFiles::GetFileIndexingThread().m_abort;
	}

	bool m_abort;
};

volatile int CIndexedFiles::s_indexingDone = 0;
CIndexedFiles* CIndexedFiles::s_pIndexedFiles = nullptr;

CIndexedFiles& CIndexedFiles::GetDB()
{
	assert(s_pIndexedFiles && "Call CIndexedFiles::Create before CIndexedFiles::GetDB");
	return *s_pIndexedFiles;
}

bool CIndexedFiles::HasFileIndexingDone()
{
	return s_indexingDone > 0;
}

void CIndexedFiles::Create()
{
	assert(!s_pIndexedFiles);
	s_indexingDone = 0;
	s_pIndexedFiles = new CIndexedFiles;
}

void CIndexedFiles::Destroy()
{
	if (!s_pIndexedFiles)
		return;
	GetFileIndexingThread().SignalStopWork();
	if (gEnv && gEnv->pThreadManager)
		gEnv->pThreadManager->JoinThread(&GetFileIndexingThread(), eJM_Join);
	delete s_pIndexedFiles;
	s_pIndexedFiles = nullptr;
}

void CIndexedFiles::StartFileIndexing()
{
	assert(s_indexingDone == 0 && s_pIndexedFiles);
	if (s_pIndexedFiles && !gEnv->pThreadManager->SpawnThread(&GetFileIndexingThread(), "FileIndexing"))
		CryFatalError("Error spawning FileIndexing thread.");
}

CIndexedFiles::CFileIndexingThread& CIndexedFiles::GetFileIndexingThread()
{
	static CFileIndexingThread thread;
	return thread;
}

void CIndexedFiles::Initialize(const string& path, ScanDirectoryUpdateCallback updateCallback)
{
	m_files.clear();
	m_pathToIndex.clear();
	m_tags.clear();
	m_rootPath = path;
	if (!ScanDirectory(path, "*.*", m_files, true, true, updateCallback))
	{
		m_files.clear();
		return;
	}

	if (updateCallback)
		updateCallback("Parsing & tagging...");
	RebuildPathIndex();
	PrepareTagTable();
}

void CIndexedFiles::AddFile(const FileDesc& file)
{
	assert(m_pathToIndex.find(file.filename) == m_pathToIndex.end());
	m_files.push_back(file);
	m_pathToIndex[file.filename] = static_cast<int>(m_files.size() - 1);
	std::vector<string> tags;
	GetTags(tags, file.filename);
	for (const string& tag : tags)
		m_tags[tag].insert(static_cast<int>(m_files.size() - 1));
}

void CIndexedFiles::RemoveFile(const string& path)
{
	const auto iterator = m_pathToIndex.find(path);
	if (iterator == m_pathToIndex.end())
		return;
	m_files.erase(m_files.begin() + iterator->second);
	RebuildPathIndex();
	PrepareTagTable();
}

void CIndexedFiles::Refresh(const string& path, bool recursive)
{
	FileArray files;
	if (!ScanDirectory(m_rootPath, PathUtil::Make(path, "*.*"), files, recursive, recursive))
		return;
	for (const FileDesc& file : files)
	{
		if (m_pathToIndex.find(file.filename) == m_pathToIndex.end())
			AddFile(file);
	}
}

void CIndexedFiles::GetFilesWithTags(FileArray& files, const std::vector<string>& tags) const
{
	files.clear();
	if (tags.empty())
		return;

	IndexSet candidates;
	for (const auto& tagEntry : m_tags)
	{
		if (strncmp(tagEntry.first.c_str(), tags[0].c_str(), tags[0].length()) == 0)
			candidates.insert(tagEntry.second.begin(), tagEntry.second.end());
	}

	for (size_t tagIndex = 1; tagIndex < tags.size(); ++tagIndex)
	{
		IndexSet filter;
		for (const auto& tagEntry : m_tags)
		{
			if (strncmp(tagEntry.first.c_str(), tags[tagIndex].c_str(), tags[tagIndex].length()) == 0)
				filter.insert(tagEntry.second.begin(), tagEntry.second.end());
		}
		for (auto iterator = candidates.begin(); iterator != candidates.end(); )
		{
			if (filter.find(*iterator) == filter.end())
				iterator = candidates.erase(iterator);
			else
				++iterator;
		}
	}

	files.reserve(candidates.size());
	for (int index : candidates)
		files.push_back(m_files[index]);
}

void CIndexedFiles::GetTags(std::vector<string>& tags, const string& path) const
{
	tags.clear();
	int position = 0;
	for (string tag = path.Tokenize("/\\.", position); !tag.empty(); tag = path.Tokenize("/\\.", position))
		tags.push_back(tag.MakeLower());
}

std::vector<string> CIndexedFiles::PickTagsFromPath(const string& path)
{
	std::vector<string> tags;
	int position = 0;
	for (string tag = path.Tokenize(" ./\\", position); !tag.empty(); tag = path.Tokenize(" ./\\", position))
	{
		if (tag.length() >= 3)
			tags.push_back(tag.MakeLower());
	}
	return tags;
}

void CIndexedFiles::GetTagsOfPrefix(std::vector<string>& tags, const string& prefix) const
{
	tags.clear();
	for (const auto& tagEntry : m_tags)
	{
		if (strncmp(tagEntry.first.c_str(), prefix.c_str(), prefix.length()) == 0)
			tags.push_back(tagEntry.first);
	}
}

void CIndexedFiles::PrepareTagTable()
{
	m_tags.clear();
	std::vector<string> tags;
	for (size_t index = 0; index < m_files.size(); ++index)
	{
		GetTags(tags, m_files[index].filename);
		for (const string& tag : tags)
			m_tags[tag].insert(static_cast<int>(index));
	}
}

void CIndexedFiles::RebuildPathIndex()
{
	m_pathToIndex.clear();
	for (size_t index = 0; index < m_files.size(); ++index)
		m_pathToIndex[m_files[index].filename] = static_cast<int>(index);
}
