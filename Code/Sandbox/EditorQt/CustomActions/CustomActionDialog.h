// Copyright 2011-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include <QDialog>

#include <string>

class QListWidget;
class QPushButton;

class CCustomActionDialog : public QDialog
{
public:
	explicit CCustomActionDialog(QWidget* pParent = nullptr);

	void               SetCustomAction(const std::string& customAction);
	const std::string& GetCustomAction() const { return m_customAction; }

private:
	void CreateAction();
	void EditAction();
	void RefreshActions();
	void SelectCurrentAction();
	void OnSelectionChanged();

	std::string  m_customAction;
	QListWidget* m_pActionList;
	QPushButton* m_pOkButton;
};
