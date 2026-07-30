// Copyright 2012-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "SequenceBrowser.h"
#include "PreviewerPage.h"
#include "Controls/FolderTreeCtrl.h"
#include "../MannequinDialog.h"

#include <QPushButton>
#include <QVBoxLayout>

static const string kSequenceFileNameSpec = "*.xml";
static const string kRootElementName = "Sequences";

static string GetSequenceFolder()
{
	string sequenceFolder;
	if (ICVar* pSequencePath = gEnv->pConsole->GetCVar("mn_sequence_path"))
	{
		sequenceFolder = PathUtil::GetGameFolder() + "/" + pSequencePath->GetString();
		sequenceFolder = PathUtil::ToUnixPath(PathUtil::RemoveSlash(sequenceFolder));
	}
	return sequenceFolder;
}

CSequenceBrowser::CSequenceBrowser(CPreviewerPage& previewerPage, QWidget* pParent)
	: QWidget(pParent)
	, m_pTree(nullptr)
	, m_previewerPage(previewerPage)
{
	std::vector<string> folders { GetSequenceFolder() };
	m_pTree = new CFolderTreeCtrl(folders, kSequenceFileNameSpec, kRootElementName, false, true, this);
	auto* pOpenButton = new QPushButton(tr("Open"), this);
	auto* pLayout = new QVBoxLayout(this);
	pLayout->setContentsMargins(4, 4, 4, 4);
	pLayout->addWidget(m_pTree, 1);
	pLayout->addWidget(pOpenButton, 0, Qt::AlignRight);

	connect(pOpenButton, &QPushButton::clicked, this, &CSequenceBrowser::OpenSelectedSequence);
	connect(m_pTree, &QTreeWidget::itemDoubleClicked, this, [this](QTreeWidgetItem*, int) { OpenSelectedSequence(); });
}

CSequenceBrowser::~CSequenceBrowser() = default;

void CSequenceBrowser::OpenSelectedSequence()
{
	QTreeWidgetItem* pItem = m_pTree->currentItem();
	if (!m_pTree->IsFile(pItem))
		return;

	m_previewerPage.LoadSequence(m_pTree->GetPath(pItem).c_str());
	CMannequinDialog::GetCurrentInstance()->ShowPreviewer();
}
