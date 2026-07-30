// Copyright 2013-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "MannNewSubADBFilterDialog.h"
#include "MannequinDialog.h"

#include <ICryMannequin.h>
#include <CryGame/IGameFramework.h>
#include <ICryMannequinEditor.h>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QVBoxLayout>

namespace
{
const char* kNoDatabase = "<no animation database (adb)>";
const char* kDatabaseExtension = ".adb";
}

CMannNewSubADBFilterDialog::CMannNewSubADBFilterDialog(SMiniSubADB* pData, IAnimationDatabase* pAnimDB, const string& parentName,
	EContextDialogModes mode, QWidget* pParent)
	: CEditorDialog(QStringLiteral("MannequinSubADBFilter"), pParent)
	, m_mode(mode)
	, m_pData(nullptr)
	, m_pDataCopy(nullptr)
	, m_animDB(pAnimDB)
	, m_parentName(parentName)
	, m_pNameEdit(new QLineEdit(this))
	, m_pFragIDList(new QListWidget(this))
	, m_pFragUsedIDList(new QListWidget(this))
	, m_pOkButton(nullptr)
	, m_tagVars(new CVarBlock())
{
	switch (m_mode)
	{
	case eContextDialog_New:
		m_pData = new SMiniSubADB;
		m_pData->filename = kNoDatabase;
		break;
	case eContextDialog_Edit:
		CRY_ASSERT(pData);
		m_pData = pData;
		CopySubADBData(pData);
		break;
	case eContextDialog_CloneAndEdit:
		CRY_ASSERT(pData);
		m_pData = new SMiniSubADB;
		CloneSubADBData(pData);
		break;
	}

	setWindowTitle(m_mode == eContextDialog_Edit ? tr("Edit Context") : m_mode == eContextDialog_CloneAndEdit ? tr("Clone Context") : tr("New SubADB Filter"));
	m_pFragIDList->setSortingEnabled(true);
	m_pFragUsedIDList->setSortingEnabled(true);

	auto* pMoveToUsed = new QPushButton(tr("=>"), this);
	auto* pMoveToAvailable = new QPushButton(tr("<="), this);
	auto* pMoveButtons = new QVBoxLayout;
	pMoveButtons->addStretch(1);
	pMoveButtons->addWidget(pMoveToUsed);
	pMoveButtons->addWidget(pMoveToAvailable);
	pMoveButtons->addStretch(1);
	auto* pLists = new QHBoxLayout;
	pLists->addWidget(m_pFragIDList, 1);
	pLists->addLayout(pMoveButtons);
	pLists->addWidget(m_pFragUsedIDList, 1);

	auto* pFragmentsGroup = new QGroupBox(tr("Fragment IDs"), this);
	auto* pFragmentsLayout = new QVBoxLayout(pFragmentsGroup);
	auto* pListLabels = new QHBoxLayout;
	pListLabels->addWidget(new QLabel(tr("Available"), this), 1);
	pListLabels->addWidget(new QLabel(tr("Used"), this), 1);
	pFragmentsLayout->addLayout(pListLabels);
	pFragmentsLayout->addLayout(pLists, 1);

	auto* pTagsGroup = new QGroupBox(tr("Tags"), this);
	auto* pTagsLayout = new QVBoxLayout(pTagsGroup);
	pTagsLayout->addWidget(&m_tagsPanel);

	auto* pCenter = new QHBoxLayout;
	pCenter->addWidget(pFragmentsGroup, 1);
	pCenter->addWidget(pTagsGroup, 1);
	auto* pButtons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
	m_pOkButton = pButtons->button(QDialogButtonBox::Ok);
	auto* pLayout = new QVBoxLayout(this);
	auto* pNameLayout = new QFormLayout;
	pNameLayout->addRow(tr("Filename:"), m_pNameEdit);
	pLayout->addLayout(pNameLayout);
	pLayout->addWidget(new QLabel(tr("Use only the ADB file name, for example scarAnims1P.adb."), this));
	pLayout->addLayout(pCenter, 1);
	pLayout->addWidget(pButtons);

	connect(m_pNameEdit, &QLineEdit::textChanged, this, [this]() { EnableControls(); });
	connect(pMoveToUsed, &QPushButton::clicked, this, [this]() { MoveSelected(m_pFragIDList, m_pFragUsedIDList); });
	connect(pMoveToAvailable, &QPushButton::clicked, this, [this]() { MoveSelected(m_pFragUsedIDList, m_pFragIDList); });
	connect(m_pFragIDList, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem*) { MoveSelected(m_pFragIDList, m_pFragUsedIDList); });
	connect(m_pFragUsedIDList, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem*) { MoveSelected(m_pFragUsedIDList, m_pFragIDList); });
	connect(pButtons, &QDialogButtonBox::accepted, this, &CMannNewSubADBFilterDialog::Accept);
	connect(pButtons, &QDialogButtonBox::rejected, this, &QDialog::reject);

	PopulateFragIDList();
	PopulateControls();
	EnableControls();
	m_pNameEdit->setFocus();
	resize(980, 620);
}

CMannNewSubADBFilterDialog::~CMannNewSubADBFilterDialog()
{
	if (m_mode != eContextDialog_Edit)
		SAFE_DELETE(m_pData);
	SAFE_DELETE(m_pDataCopy);
}

int CMannNewSubADBFilterDialog::DoModal()
{
	return exec() == QDialog::Accepted ? IDOK : IDCANCEL;
}

void CMannNewSubADBFilterDialog::CloneSubADBData(const SMiniSubADB* pData)
{
	m_pData->tags = pData->tags;
	m_pData->filename = kNoDatabase;
	m_pData->pFragDef = pData->pFragDef;
	m_pData->vFragIDs = pData->vFragIDs;
	m_pData->vSubADBs = pData->vSubADBs;
}

void CMannNewSubADBFilterDialog::CopySubADBData(const SMiniSubADB* pData)
{
	m_pDataCopy = new SMiniSubADB;
	*m_pDataCopy = *pData;
}

bool CMannNewSubADBFilterDialog::VerifyFilename() const
{
	const QString filename = m_pNameEdit->text();
	return filename != QString::fromLatin1(kNoDatabase) && filename.endsWith(QString::fromLatin1(kDatabaseExtension)) && filename.size() > 4;
}

void CMannNewSubADBFilterDialog::EnableControls()
{
	m_pOkButton->setEnabled(VerifyFilename());
}

void CMannNewSubADBFilterDialog::PopulateControls()
{
	const SControllerDef* pControllerDef = CMannequinDialog::GetCurrentInstance()->Contexts()->m_controllerDef;
	m_pNameEdit->setText(QString::fromLocal8Bit(PathUtil::GetFile(m_pData->filename.c_str())));
	m_tagVars->DeleteAllVariables();
	m_tagControls.Init(m_tagVars, pControllerDef->m_tags);
	m_tagControls.Set(m_pData->tags);
	m_tagsPanel.DeleteVars();
	m_tagsPanel.SetVarBlock(m_tagVars.get(), nullptr, false);
}

void CMannNewSubADBFilterDialog::PopulateFragIDList()
{
	m_pFragIDList->clear();
	m_pFragUsedIDList->clear();
	if (m_pData)
		for (FragmentID id : m_pData->vFragIDs)
			m_pFragUsedIDList->addItem(QString::fromLocal8Bit(m_pData->pFragDef->GetTagName(id)));
	if (m_animDB)
	{
		const CTagDefinition& definitions = m_animDB->GetFragmentDefs();
		for (FragmentID id = 0; id < definitions.GetNum(); ++id)
			if (!m_pData || std::find(m_pData->vFragIDs.begin(), m_pData->vFragIDs.end(), id) == m_pData->vFragIDs.end())
				m_pFragIDList->addItem(QString::fromLocal8Bit(definitions.GetTagName(id)));
	}
}

void CMannNewSubADBFilterDialog::MoveSelected(QListWidget* pFrom, QListWidget* pTo)
{
	const int row = pFrom->currentRow();
	if (row >= 0)
		pTo->addItem(pFrom->takeItem(row));
}

void CMannNewSubADBFilterDialog::Accept()
{
	m_pData->filename = m_pNameEdit->text().toLocal8Bit().constData();
	m_pData->tags = m_tagControls.Get();
	m_pData->vFragIDs.clear();
	for (int row = 0; row < m_pFragUsedIDList->count(); ++row)
		m_pData->vFragIDs.push_back(m_animDB->GetFragmentID(m_pFragUsedIDList->item(row)->text().toLocal8Bit().constData()));

	string finalFilename = m_pData->filename;
	const string pathToADBs("Animations/Mannequin/ADB/");
	if (finalFilename.find(pathToADBs) == string::npos)
		finalFilename = pathToADBs + finalFilename;
	if (m_mode == eContextDialog_Edit)
		m_animDB->ClearSubADBFilter(m_pDataCopy->filename);
	SaveNewSubADBFile(finalFilename);
	accept();
}

void CMannNewSubADBFilterDialog::SaveNewSubADBFile(const string& filename)
{
	IMannequinEditorManager* pManager = gEnv->pGameFramework->GetMannequinInterface().GetMannequinEditorManager();
	CRY_ASSERT(pManager);
	m_animDB->AddSubADBTagFilter(m_parentName, filename, TAG_STATE_EMPTY);
	pManager->SetSubADBTagFilter(m_animDB, filename.c_str(), m_pData->tags);
	for (FragmentID id : m_pData->vFragIDs)
		pManager->AddSubADBFragmentFilter(m_animDB, filename.c_str(), id);
}
