// Copyright 2013-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include <Controls/EditorDialog.h>
#include "MannequinBase.h"

class QPushButton;
class QTreeWidget;
class QTreeWidgetItem;

class CMannAnimDBEditorDialog : public CEditorDialog
{
public:
	CMannAnimDBEditorDialog(IAnimationDatabase* pAnimDB, QWidget* pParent = nullptr);
	~CMannAnimDBEditorDialog() override;
	int DoModal();

private:
	void EnableControls();
	void PopulateSubADBTree();
	void PopulateTreeSubADBFilters(SMiniSubADB& miniSubADB, QTreeWidgetItem* pParent);
	void RefreshMiniSubADBs();
	SMiniSubADB* GetSelectedSubADB() const;
	void SelectByFilename(const string& filename);
	void OnNewContext();
	void OnEditContext();
	void OnCloneAndEditContext();
	void OnDeleteContext();
	void OnMoveUp();
	void OnMoveDown();

	IAnimationDatabase*       m_animDB;
	SMiniSubADB::TSubADBArray m_vSubADBs;
	QTreeWidget*              m_pAdbTree;
	QPushButton*              m_pEditContext;
	QPushButton*              m_pCloneContext;
	QPushButton*              m_pDeleteContext;
	QPushButton*              m_pMoveUp;
	QPushButton*              m_pMoveDown;
};
