// Copyright 2004-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include "dll_string.h"
#include "FileSystem/FileSystem_FileFilter.h"
#include "FileDialogs/ExtensionFilter.h"
#include <CryCore/functor.h>
#include <CryCore/Containers/CryArray.h>
#include <CryString/StringUtils.h>
#include <set>
#include <vector>

class CDynamicPopupMenu;
class QWidget;

//! File types used for File Open dialogs
enum ECustomFileType
{
	EFILE_TYPE_ANY,
	EFILE_TYPE_GEOMETRY,
	EFILE_TYPE_TEXTURE,
	EFILE_TYPE_SOUND,
	EFILE_TYPE_GEOMCACHE,
	EFILE_TYPE_XML,
	EFILE_TYPE_MATERIAL,
	EFILE_TYPE_LAST,
};

class CFileUtil
{
public:
	struct FileDesc
	{
		string       filename;
		unsigned int attrib;
		time_t       time_create; //! -1 for FAT file systems
		time_t       time_access; //! -1 for FAT file systems
		time_t       time_write;
		int64        size;
	};
	enum ETextFileType
	{
		FILE_TYPE_SCRIPT,
		FILE_TYPE_SHADER,
		FILE_TYPE_BSPACE,
	};

	enum ECopyTreeResult
	{
		ETREECOPYOK,
		ETREECOPYFAIL,
		ETREECOPYUSERCANCELED,
		ETREECOPYUSERDIDNTCOPYSOMEITEMS,
	};

	enum EColumnType
	{
		COLUMN_TYPE_FILELIST = 0,
		COLUMN_TYPE_DATE,
		COLUMN_TYPE_SIZE
	};

	typedef std::vector<FileDesc>                       FileArray;
	typedef bool (*                                     ScanDirectoryUpdateCallBack)(const string& msg);
	typedef Functor1<const char*>                       SelectSingleFileChangeCallback;
	typedef FileSystem::SFileFilter::FileFilterCallback FileFilterCallback;

	static bool ScanDirectory(const string& path, const string& fileSpec, FileArray& files, bool recursive = true, bool addDirAlso = false, ScanDirectoryUpdateCallBack updateCB = NULL, bool bSkipPaks = false);

	static void ShowInExplorer(const string& path);

	static bool CompileLuaFile(const char* luaFilename);
	static bool ExtractFile(string& file, bool bMsgBoxAskForExtraction = true, const char* pDestinationFilename = NULL);
	static void EditTextFile(const char* txtFile, int line = 0, ETextFileType fileType = FILE_TYPE_SCRIPT, bool bUseGameFolder = true);
	static void EditTextureFile(const char* txtureFile, bool bUseGameFolder);
	static bool EditMayaFile(const char* mayaFile, const bool bExtractFromPak, const bool bUseGameFolder);
	static bool EditFile(const char* filePath, const bool bExtrackFromPak, const bool bUseGameFolder);

	//! dcc filename calculation and extraction sub-routines
	static bool CalculateDccFilename(const string& assetFilename, string& dccFilename);

	//! Reformat a legacy pipe-delimited file filter for Qt file dialogs.
	static void FormatFilterString(string& filter);

	static void GetFilterFromCustomFileType(string& filter, ECustomFileType fileType);

	//! Open file selection dialog.
	static bool SelectFile(const string& fileSpec, const string& searchFolder, string& fullFileName);
	//! Open file selection dialog.
	static bool SelectFiles(const string& fileSpec, const string& searchFolder, std::vector<string>& files);

	//! Display OpenFile dialog and allow to select multiple files.
	//! @return true if selected, false if canceled.
	//! @outputFile Inputs and Outputs filename.
	static bool SelectSingleFile(ECustomFileType fileType, string& outputFile, const string& filter = "", const string& initialDir = "", const string& baseDir = "", const FileFilterCallback& fileFilterFunc = FileFilterCallback());
	static bool SelectSingleFile(QWidget* pParent, ECustomFileType fileType, string& outputFile, const string& filter = "", const string& initialDir = "", const string& baseDir = "", const FileFilterCallback& fileFilterFunc = FileFilterCallback());

	//! Display OpenFile dialog and allow to select multiple files.
	//! @return true if selected, false if canceled.
	static bool SelectMultipleFiles(ECustomFileType fileType, std::vector<string>& files, const string& filter = "", const string& initialDir = "", const string& baseDir = "", const FileFilterCallback& fileFilterFunc = FileFilterCallback());

	static bool SelectSaveFile(const char* fileFilter, const char* defaulExtension, const char* startFolder, string& fileName);

	//! If file is read-only ask user if he wants to overwrite it.
	//! If yes file is deleted.
	//! @return True if file was deleted.
	static bool OverwriteFile(const string& filename);

	//! If file is read-only ask user if he wants to overwrite it.
	//! If yes file is deleted.
	//! @return True if file was deleted.
	static bool OverwriteFile(const char* filename) { return OverwriteFile(string(filename)); }

	//////////////////////////////////////////////////////////////////////////
	// Interface to Source safe.
	//////////////////////////////////////////////////////////////////////////
	//! Checks out the file from source safe.
	static bool CheckoutFile(const char* filename);

	//! Checks in the file to source safe.
	static bool CheckinFile(const char* filename);

	//! Adding the file to Source Control changelist without submitting.
	static bool AddFileToSourceControl(const char* filename);

	//! Creates this directory.
	static void CreateDirectory(const char* dir);

	//! Makes a backup file.
	static void BackupFile(const char* filename);

	//! Makes a backup file, marked with a datestamp, e.g. myfile.20071014.093320.xml
	//! If bUseBackupSubDirectory is true, moves backup file into a relative subdirectory "backups"
	static void BackupFileDated(const char* filename, bool bUseBackupSubDirectory = false);

	// ! Added deltree as a copy from the function found in Crypak.
	static bool Deltree(const char* szFolder, bool bRecurse);

	// Checks if a file or directory exist.
	// We are using 3 functions here in order to make the names more instructive for the programmers.
	// Those functions only work for OS files and directories.
	static bool Exists(const string& strPath, bool boDirectory, FileDesc* pDesc = NULL);
	static bool FileExists(const string& strFilePath, FileDesc* pDesc = NULL);
	static bool FileExists(const char* strFilePath, FileDesc* pDesc = NULL) { return FileExists(string(strFilePath), pDesc); }
	static bool PathExists(const string& strPath);
	static bool PathExists(const char* strPath)                             { return PathExists(string(strPath)); }
	static bool GetDiskFileSize(const char* pFilePath, uint64& rOutSize);

	// This function should be used only with physical files.
	static bool IsFileExclusivelyAccessable(const string& strFilePath);

	// Creates the entire path, if needed.
	static bool CreatePath(const string& strPath);

	// Creates the entire path, if needed.
	static bool CreatePath(const char* strPath) { return CreatePath(string(strPath)); }

	// Attempts to delete a file (if read only it will set its attributes to normal first).
	static bool DeleteFile(const string& strPath);

	// Attempts to remove a directory (if read only it will set its attributes to normal first).
	static bool RemoveDirectory(const string& strPath);

	// Copies all the elements from the source directory to the target directory.
	// It doesn't copy the source folder to the target folder, only it's contents.
	// THIS FUNCTION IS NOT DESIGNED FOR MULTI-THREADED USAGE
	static ECopyTreeResult CopyTree(const string& strSourceDirectory, const string& strTargetDirectory, bool boRecurse = true, bool boConfirmOverwrite = false);

	//////////////////////////////////////////////////////////////////////////
	// @param LPPROGRESS_ROUTINE pfnProgress - called by the system to notify of file copy progress
	// @param LPBOOL pbCancel - when the contents of this BOOL are set to TRUE, the system cancels the copy operation
	static ECopyTreeResult CopyFile(const string& strSourceFile, const string& strTargetFile, bool boConfirmOverwrite = false, LPPROGRESS_ROUTINE pfnProgress = NULL, LPBOOL pbCancel = NULL);

	//////////////////////////////////////////////////////////////////////////
	// @param LPPROGRESS_ROUTINE pfnProgress - called by the system to notify of file copy progress
	// @param LPBOOL pbCancel - when the contents of this BOOL are set to TRUE, the system cancels the copy operation
	static ECopyTreeResult CopyFile(const char* strSourceFile, const char* strTargetFile, bool boConfirmOverwrite = false, LPPROGRESS_ROUTINE pfnProgress = NULL, LPBOOL pbCancel = NULL)
	{
		return CopyFile(string(strSourceFile), string(strTargetFile), boConfirmOverwrite, pfnProgress, pbCancel);
	}

	// As we don't have a FileUtil interface here, we have to duplicate some code :-( in order to keep
	// function calls clean.
	// Moves all the elements from the source directory to the target directory.
	// It doesn't move the source folder to the target folder, only it's contents.
	// THIS FUNCTION IS NOT DESIGNED FOR MULTI-THREADED USAGE
	static ECopyTreeResult MoveTree(const string& strSourceDirectory, const string& strTargetDirectory, bool boRecurse = true, bool boConfirmOverwrite = false);

	//
	static ECopyTreeResult MoveFile(const string& strSourceFile, const string& strTargetFile, bool boConfirmOverwrite = false);

	struct ExtraMenuItems
	{
		std::vector<string> names;
		int                  selectedIndexIfAny;

		ExtraMenuItems() : selectedIndexIfAny(-1) {}

		int AddItem(const string& name)
		{
			names.push_back(name);
			return names.size() - 1;
		}
	};

	// Show Popup Menu with file commands include Source Control commands
	// filename: a name of file without path
	// fullGamePath: a game path to folder like "/Game/Objects" without filename
	// wnd: pointer to window class, can be NULL
	// isSelected: output value indicated if Select menu item was chosen, if pointer is 0 - no Select menu item.
	// pItems: you can specify additional menu items and get the result of selection using this parameter.
	// return false if source control operation failed
	static void PopupMenu(const char* filename, const char* fullGamePath, QWidget* parent = nullptr, bool* pIsSelected = nullptr, ExtraMenuItems* pItems = nullptr);
	static void QPopupMenu(const QString& filename, const QString& fullGamePath, QWidget* parent = nullptr, bool* pIsSelected = nullptr, ExtraMenuItems* pItems = nullptr);

	// creates a unique file name from input fileName by appending a counter number to its name
	static QString addUniqueSuffix(const QString& fileName);

	static void    GatherAssetFilenamesFromLevel(std::set<string>& rOutFilenames, bool bMakeLowerCase = false, bool bMakeUnixPath = false);
	static void    GatherAssetFilenamesFromLevel(DynArray<dll_string>& rOutFilenames);

	// Get file attributes include source control attributes if available
	static uint32 GetAttributes(const char* filename, bool bUseSourceControl = true);

	// Returns true if the files have the same content, false otherwise
	static bool CompareFiles(const string& strFilePath1, const string& strFilePath2);

	// Predicators to sort Columns( Ascending/Descending )
	static bool                PredicateFileNameLess(const CFileUtil::FileDesc& desc1, const CFileUtil::FileDesc& desc2);
	static bool                PredicateFileNameGreater(const CFileUtil::FileDesc& desc1, const CFileUtil::FileDesc& desc2);
	static bool                PredicateDateLess(const CFileUtil::FileDesc& desc1, const CFileUtil::FileDesc& desc2);
	static bool                PredicateDateGreater(const CFileUtil::FileDesc& desc1, const CFileUtil::FileDesc& desc2);
	static bool                PredicateSizeLess(const CFileUtil::FileDesc& desc1, const CFileUtil::FileDesc& desc2);
	static bool                PredicateSizeGreater(const CFileUtil::FileDesc& desc1, const CFileUtil::FileDesc& desc2);

	static string              FormatInitialFolderForFileDialog(const string& folder);
	static std::vector<string> PickTagsFromPath(const string& path);

private:
	// True means to use the custom file dialog, false means to use the smart file open dialog.
	static bool s_singleFileDlgPref[EFILE_TYPE_LAST];
	static bool s_multiFileDlgPref[EFILE_TYPE_LAST];

	static bool CustomSelectSingleFile(
	  QWidget* pParent,
	  ECustomFileType fileType,
	  string& outputFile,
	  const string& filter,
	  const string& initialDir,
	  const string& baseDir,
	  const FileFilterCallback& fileFilterFunc);

	static bool CustomSelectMultipleFiles(
	  ECustomFileType fileType,
	  std::vector<string>& outputFiles,
	  const string& filter,
	  const string& initialDir,
	  const string& baseDir,
	  const FileFilterCallback& fileFilterFunc);

	static bool ExtractDccFilenameFromAssetDatabase(const string& assetFilename, string& dccFilename);
	static bool ExtractDccFilenameUsingNamingConventions(const string& assetFilename, string& dccFilename);
};
