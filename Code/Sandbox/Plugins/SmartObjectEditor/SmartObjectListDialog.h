// Copyright 2005-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include <Controls/EditorDialog.h>

#include <QVariant>

class QLabel;
class QListWidget;
class QListWidgetItem;
class QPushButton;

// Shared Qt shell for the Smart Object pickers that used IDD_AIANCHORS.
// The derived dialogs own the data source and editing behavior.
class CSmartObjectListDialog : public CEditorDialog
{
public:
	int DoModal();

protected:
	CSmartObjectListDialog(const QString& dialogNameId, const QString& title, const QString& caption, QWidget* pParent = nullptr);

	virtual void OnSelectionChanged() = 0;
	virtual void OnNewBtn()            {}
	virtual void OnEditBtn()           {}
	virtual void OnDeleteBtn()         {}
	virtual void OnRefreshBtn()        {}

	void             ClearItems();
	QListWidgetItem* AddItem(const QString& text, const QVariant& data = QVariant());
	bool             SelectItem(const QString& text);
	bool             ContainsItem(const QString& text) const;
	bool             HasSelection() const;
	QString          SelectedText() const;
	QVariant         SelectedData() const;

	void SetDescription(const QString& description);
	void SetButtonsEnabled(bool enableNew, bool enableEdit, bool enableDelete, bool enableRefresh);
	void SetEditEnabled(bool enabled);
	void SetOkEnabled(bool enabled);
	void MarkSelectionChanged();

private:
	QListWidget* m_pList;
	QLabel*      m_pDescription;
	QPushButton* m_pNewButton;
	QPushButton* m_pEditButton;
	QPushButton* m_pDeleteButton;
	QPushButton* m_pRefreshButton;
	QPushButton* m_pOkButton;
	QPushButton* m_pCancelButton;
};
