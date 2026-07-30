// Copyright 2011-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include <Controls/EditorDialog.h>

#include <vector>

class CMannequinFileChangeWriter;
class QPushButton;
class QTreeWidget;

class CMannFileManager : public CEditorDialog
{
public:
	CMannFileManager(CMannequinFileChangeWriter& fileChangeWriter, bool bChangedFileMode);

	int  DoModal();
	void OnRefresh();

private:
	void                OnAddToSourceControl();
	void                OnCheckOutSelection();
	void                OnUndoSelection();
	void                OnReloadAllFiles();
	void                OnSaveFiles();
	void                ReloadFileRecords();
	void                UpdateFileRecords();
	void                SetButtonStates();
	void                ShowContextMenu(const QPoint& point);
	std::vector<size_t> GetSelectedFileIndices() const;

	CMannequinFileChangeWriter& m_fileChangeWriter;
	QTreeWidget*                 m_pFileTree;
	QPushButton*                 m_pAddButton;
	QPushButton*                 m_pCheckOutButton;
	QPushButton*                 m_pUndoButton;
	QPushButton*                 m_pSaveButton;
	bool                         m_bSourceControlAvailable;
	bool                         m_bInChangedFileMode;
};
