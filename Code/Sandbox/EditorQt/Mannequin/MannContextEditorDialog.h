// Copyright 2012-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include <Controls/EditorDialog.h>

struct SScopeContextData;
class QPushButton;
class QTreeWidget;
class QTreeWidgetItem;

class CMannContextEditorDialog : public CEditorDialog
{
public:
	explicit CMannContextEditorDialog(QWidget* pParent = nullptr);
	~CMannContextEditorDialog() override;

	int DoModal();

private:
	void PopulateReport();
	void EnableControls();
	void EditSelectedContext();
	void CreateContext();
	void CloneSelectedContext();
	void DeleteSelectedContext();
	void MoveSelectedContext(int offset);
	void ImportBackground();

	SScopeContextData* GetSelectedContext() const;
	void               SetFocusedContext(uint32 dataId);
	QTreeWidgetItem*   GetSelectedContextItem() const;

	QTreeWidget* m_pTree;
	QPushButton* m_pNewContext;
	QPushButton* m_pEditContext;
	QPushButton* m_pCloneContext;
	QPushButton* m_pDeleteContext;
	QPushButton* m_pMoveUp;
	QPushButton* m_pMoveDown;
};
