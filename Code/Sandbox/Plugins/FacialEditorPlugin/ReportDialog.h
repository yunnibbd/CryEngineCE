// Copyright 2006-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include "Report.h"
#include <Controls/EditorDialog.h>

class QCloseEvent;
class QTableWidget;

class CReportDialog : public CEditorDialog
{
public:
	CReportDialog(const char* title, QWidget* pParent = nullptr);

	void Open(CReport* report);
	void Close();

protected:
	void closeEvent(QCloseEvent* pEvent) override;

private:
	void Load(CReport* report);
	void RestoreHeaderState();
	void SaveHeaderState() const;

	QTableWidget* m_pReport;
	string        m_title;
	string        m_profileTitle;
};
