// Copyright 2010-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include "EditorCommonAPI.h"

#include <CryMemory/STLPoolAllocator.h>
#include <CryString/CryString.h>

#include <ctime>
#include <map>
#include <set>
#include <vector>

class EDITOR_COMMON_API CIndexedFiles
{
public:
	struct FileDesc
	{
		string       filename;
		unsigned int attrib = 0;
		time_t       time_create = 0;
		time_t       time_access = 0;
		time_t       time_write = 0;
		int64        size = 0;
	};

	using FileArray = std::vector<FileDesc>;
	using ScanDirectoryUpdateCallback = bool (*)(const string& message);

	static CIndexedFiles& GetDB();
	static bool HasFileIndexingDone();
	static void Create();
	static void Destroy();
	static void StartFileIndexing();
	static std::vector<string> PickTagsFromPath(const string& path);

	void Initialize(const string& path, ScanDirectoryUpdateCallback updateCallback = nullptr);
	void AddFile(const FileDesc& file);
	void RemoveFile(const string& path);
	void Refresh(const string& path, bool recursive = true);
	void GetFilesWithTags(FileArray& files, const std::vector<string>& tags) const;
	void GetTagsOfPrefix(std::vector<string>& tags, const string& prefix) const;
	uint32 GetTotalCount() const { return static_cast<uint32>(m_files.size()); }

private:
	class CFileIndexingThread;
	static CFileIndexingThread& GetFileIndexingThread();

	void GetTags(std::vector<string>& tags, const string& path) const;
	void PrepareTagTable();
	void RebuildPathIndex();

	FileArray             m_files;
	std::map<string, int> m_pathToIndex;
#ifdef _DEBUG
	using IndexSet = std::set<int, std::less<int>>;
	using TagTable = std::map<string, IndexSet, std::less<string>>;
#else
	using IndexSet = std::set<int, std::less<int>, stl::STLPoolAllocator<int>>;
	using TagTable = std::map<string, IndexSet, std::less<string>, stl::STLPoolAllocator<std::pair<const string, IndexSet>>>;
#endif
	TagTable m_tags;
	string   m_rootPath;

	static volatile int  s_indexingDone;
	static CIndexedFiles* s_pIndexedFiles;
};
