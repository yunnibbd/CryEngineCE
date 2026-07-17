// Copyright 2004-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include <QDialog>

#include <string>
#include <vector>

class QListWidget;
class QListWidgetItem;
class QTextEdit;

class CMissionSelectDialog : public QDialog
{
public:
	struct SMissionData
	{
		std::string name;
		std::string description;
	};

	explicit CMissionSelectDialog(std::vector<SMissionData> missions, QWidget* pParent = nullptr);

	const std::string&               GetSelected() const { return m_selected; }
	const std::vector<SMissionData>& GetMissions() const { return m_missions; }

private:
	void OnMissionSelected(QListWidgetItem* pCurrent);
	void OnDescriptionChanged();
	void ApplyAndAccept();

	QListWidget*             m_pMissionList;
	QTextEdit*               m_pDescription;
	std::vector<SMissionData> m_missions;
	std::string              m_selected;
};
