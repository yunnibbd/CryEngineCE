// Copyright 2004-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include <Controls/EditorDialog.h>
#include <CryString/CryString.h>

class QDialogButtonBox;
class QTreeWidget;
class QTreeWidgetItem;

class CSelectEntityClsDialog : public CEditorDialog
{
public:
	CSelectEntityClsDialog(QWidget* pParent = nullptr);

	int          DoModal();
	const string& GetEntityClass() const { return m_entityClass; }

private:
	void ReloadEntities();
	void OnSelectionChanged(QTreeWidgetItem* pItem);

	QTreeWidget*      m_pTree;
	QDialogButtonBox* m_pButtons;
	string            m_entityClass;
};
