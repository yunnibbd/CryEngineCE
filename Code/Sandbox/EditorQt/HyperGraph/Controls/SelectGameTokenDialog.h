// Copyright 2005-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include <QDialog>
#include <QString>

class QDialogButtonBox;
class QTreeWidget;
class QTreeWidgetItem;

//! Dialog to list and select all library and level game tokens (but not graph tokens).
//! Used as a picker by nodes with a token port.
class CSelectGameTokenDialog final : public QDialog
{
public:
	explicit CSelectGameTokenDialog(QWidget* pParent = nullptr);

	QString GetSelectedGameToken() const { return m_selectedItem; }
	void PreSelectGameToken(const QString& name);

private:
	void ReloadGameTokens();
	void OnCurrentItemChanged(QTreeWidgetItem* pCurrent);

	QString           m_preselect;
	QString           m_selectedItem;
	QTreeWidget*      m_pTree = nullptr;
	QDialogButtonBox* m_pButtonBox = nullptr;
};
