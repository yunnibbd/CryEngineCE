// Copyright 2012-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include <QWidget>

class CFolderTreeCtrl;
class CPreviewerPage;

class CSequenceBrowser : public QWidget
{
public:
	explicit CSequenceBrowser(CPreviewerPage& previewerPage, QWidget* pParent = nullptr);
	~CSequenceBrowser() override;

private:
	void OpenSelectedSequence();

	CFolderTreeCtrl* m_pTree;
	CPreviewerPage&  m_previewerPage;
};
