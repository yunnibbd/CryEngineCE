// Copyright 2012-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "MannNewContextDialog.h"
#include "MannequinDialog.h"

#include "Dialogs/QStringDialog.h"
#include "Controls/QuestionDialog.h"
#include <Util/FileUtil.h>
#include <ICryMannequin.h>
#include <CryGame/IGameFramework.h>
#include <ICryMannequinEditor.h>
#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

namespace
{
const char* kNoContextDatabase = "<no animation database (adb)>";
const char* kNoControllerDef = "<no controller def>";
const char* kNoAttachmentContext = "<no attachment context>";
}

CMannNewContextDialog::CMannNewContextDialog(SScopeContextData* pContext, EContextDialogModes mode)
	: CEditorDialog(QStringLiteral("MannequinContext"))
	, m_mode(mode)
	, m_pData(nullptr)
	, m_pStartActive(new QCheckBox(tr("Start Active"), this))
	, m_pName(new QLineEdit(this))
	, m_pContext(new QComboBox(this))
	, m_pFragTags(new QLineEdit(this))
	, m_pModel(new QLineEdit(this))
	, m_pDatabase(new QComboBox(this))
	, m_pAttachmentContext(new QComboBox(this))
	, m_pAttachment(new QLineEdit(this))
	, m_pAttachmentHelper(new QLineEdit(this))
	, m_pSlaveControllerDef(new QComboBox(this))
	, m_pSlaveDatabase(new QComboBox(this))
	, m_tagVars(new CVarBlock())
{
	switch (m_mode)
	{
	case eContextDialog_New:
		m_pData = new SScopeContextData;
		break;
	case eContextDialog_Edit:
		CRY_ASSERT(pContext);
		m_pData = pContext;
		break;
	case eContextDialog_CloneAndEdit:
		CRY_ASSERT(pContext);
		m_pData = new SScopeContextData;
		CloneScopeContextData(pContext);
		break;
	}
	setWindowTitle(m_mode == eContextDialog_Edit ? tr("Edit Context") : m_mode == eContextDialog_CloneAndEdit ? tr("Clone Context") : tr("New Context"));

	for (int axis = 0; axis < 3; ++axis)
	{
		m_pStartPos[axis] = CreateNumberField();
		m_pStartRot[axis] = CreateNumberField();
	}

	auto* pBrowse = new QPushButton(tr("Browse..."), this);
	auto* pModelLayout = new QHBoxLayout;
	pModelLayout->addWidget(m_pModel, 1);
	pModelLayout->addWidget(pBrowse);
	auto* pNewDatabase = new QPushButton(tr("New..."), this);
	auto* pDatabaseLayout = new QHBoxLayout;
	pDatabaseLayout->addWidget(m_pDatabase, 1);
	pDatabaseLayout->addWidget(pNewDatabase);
	auto* pPositionLayout = new QHBoxLayout;
	auto* pRotationLayout = new QHBoxLayout;
	for (int axis = 0; axis < 3; ++axis)
	{
		pPositionLayout->addWidget(m_pStartPos[axis]);
		pRotationLayout->addWidget(m_pStartRot[axis]);
	}

	auto* pForm = new QFormLayout;
	pForm->addRow(tr("Name:"), m_pName);
	pForm->addRow(QString(), m_pStartActive);
	pForm->addRow(tr("Context:"), m_pContext);
	pForm->addRow(tr("Fragment Tags:"), m_pFragTags);
	pForm->addRow(tr("Model:"), pModelLayout);
	pForm->addRow(tr("Database:"), pDatabaseLayout);
	pForm->addRow(tr("Attachment Context:"), m_pAttachmentContext);
	pForm->addRow(tr("Attachment:"), m_pAttachment);
	pForm->addRow(tr("Attachment Helper:"), m_pAttachmentHelper);
	pForm->addRow(tr("Start Position X/Y/Z:"), pPositionLayout);
	pForm->addRow(tr("Start Rotation X/Y/Z:"), pRotationLayout);
	pForm->addRow(tr("Slave Controller Def:"), m_pSlaveControllerDef);
	pForm->addRow(tr("Slave Database:"), m_pSlaveDatabase);

	auto* pTagsGroup = new QGroupBox(tr("Tags"), this);
	auto* pTagsLayout = new QVBoxLayout(pTagsGroup);
	pTagsLayout->addWidget(&m_tagsPanel);
	auto* pCenter = new QHBoxLayout;
	pCenter->addLayout(pForm, 1);
	pCenter->addWidget(pTagsGroup, 1);

	auto* pButtons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
	auto* pLayout = new QVBoxLayout(this);
	pLayout->addLayout(pCenter, 1);
	pLayout->addWidget(pButtons);
	connect(pBrowse, &QPushButton::clicked, this, &CMannNewContextDialog::BrowseModel);
	connect(pNewDatabase, &QPushButton::clicked, this, &CMannNewContextDialog::CreateDatabase);
	connect(pButtons, &QDialogButtonBox::accepted, this, &CMannNewContextDialog::Accept);
	connect(pButtons, &QDialogButtonBox::rejected, this, &QDialog::reject);

	PopulateControls();
	m_pName->setFocus();
	resize(980, 700);
}

CMannNewContextDialog::~CMannNewContextDialog()
{
	if (m_mode != eContextDialog_Edit)
		SAFE_DELETE(m_pData);
}

int CMannNewContextDialog::DoModal()
{
	return exec() == QDialog::Accepted ? IDOK : IDCANCEL;
}

QDoubleSpinBox* CMannNewContextDialog::CreateNumberField()
{
	auto* pField = new QDoubleSpinBox(this);
	pField->setRange(-1000000.0, 1000000.0);
	pField->setDecimals(4);
	pField->setSingleStep(0.1);
	return pField;
}

void CMannNewContextDialog::CloneScopeContextData(const SScopeContextData* pContext)
{
	m_pData->startActive = false;
	m_pData->name = "";
	m_pData->contextID = pContext->contextID;
	m_pData->fragTags = pContext->fragTags;
	for (int index = 0; index < eMEM_Max; ++index)
	{
		if (pContext->viewData[index].charInst)
			m_pData->viewData[index].charInst = pContext->viewData[index].charInst.get();
		else if (pContext->viewData[index].pStatObj)
			m_pData->viewData[index].pStatObj = pContext->viewData[index].pStatObj;
		m_pData->viewData[index].enabled = false;
	}
	m_pData->database = pContext->database;
	m_pData->attachmentContext = pContext->attachmentContext;
	m_pData->attachment = pContext->attachment;
	m_pData->attachmentHelper = pContext->attachmentHelper;
	m_pData->startLocation = pContext->startLocation;
	m_pData->startRotationEuler = pContext->startRotationEuler;
	m_pData->pControllerDef = pContext->pControllerDef;
	m_pData->pSlaveDatabase = pContext->pSlaveDatabase;
	m_pData->tags = pContext->tags;
}

void CMannNewContextDialog::PopulateControls()
{
	const SControllerDef* pControllerDef = CMannequinDialog::GetCurrentInstance()->Contexts()->m_controllerDef;
	if (!pControllerDef)
		return;
	for (int index = 0; index < pControllerDef->m_scopeContexts.GetNum(); ++index)
	{
		const QString name = QString::fromLocal8Bit(pControllerDef->m_scopeContexts.GetTagName(index));
		m_pContext->addItem(name, index);
		m_pAttachmentContext->addItem(name, index);
	}
	m_pContext->addItem(QString(), CONTEXT_DATA_NONE);
	m_pAttachmentContext->addItem(QString::fromLatin1(kNoAttachmentContext), CONTEXT_DATA_NONE);
	PopulateDatabaseCombo();
	PopulateControllerDefCombo();

	m_pStartActive->setChecked(m_pData->startActive);
	m_pName->setText(QString::fromLocal8Bit(m_pData->name.GetString()));
	m_pContext->setCurrentIndex(m_pContext->findData(m_pData->contextID));
	m_pFragTags->setText(QString::fromLocal8Bit(m_pData->fragTags.c_str()));
	if (m_pData->viewData[eMEM_FragmentEditor].charInst)
		m_pModel->setText(QString::fromLocal8Bit(m_pData->viewData[eMEM_FragmentEditor].charInst->GetFilePath()));
	else if (m_pData->viewData[eMEM_FragmentEditor].pStatObj)
		m_pModel->setText(QString::fromLocal8Bit(m_pData->viewData[eMEM_FragmentEditor].pStatObj->GetFilePath()));
	m_pDatabase->setCurrentIndex(m_pDatabase->findData(QVariant::fromValue(reinterpret_cast<quintptr>(m_pData->database))));
	const int attachmentContextIndex = m_pData->attachmentContext.empty()
		? m_pAttachmentContext->findData(CONTEXT_DATA_NONE)
		: m_pAttachmentContext->findText(QString::fromLocal8Bit(m_pData->attachmentContext.c_str()));
	m_pAttachmentContext->setCurrentIndex(attachmentContextIndex);
	m_pAttachment->setText(QString::fromLocal8Bit(m_pData->attachment.c_str()));
	m_pAttachmentHelper->setText(QString::fromLocal8Bit(m_pData->attachmentHelper.c_str()));
	m_pStartPos[0]->setValue(m_pData->startLocation.t.x); m_pStartPos[1]->setValue(m_pData->startLocation.t.y); m_pStartPos[2]->setValue(m_pData->startLocation.t.z);
	m_pStartRot[0]->setValue(m_pData->startRotationEuler.x); m_pStartRot[1]->setValue(m_pData->startRotationEuler.y); m_pStartRot[2]->setValue(m_pData->startRotationEuler.z);
	m_pSlaveDatabase->setCurrentIndex(m_pSlaveDatabase->findData(QVariant::fromValue(reinterpret_cast<quintptr>(m_pData->pSlaveDatabase))));
	m_pSlaveControllerDef->setCurrentIndex(m_pSlaveControllerDef->findData(QVariant::fromValue(reinterpret_cast<quintptr>(m_pData->pControllerDef))));

	m_tagVars->DeleteAllVariables();
	m_tagControls.Init(m_tagVars, pControllerDef->m_tags);
	m_tagControls.Set(m_pData->tags);
	m_tagsPanel.DeleteVars();
	m_tagsPanel.SetVarBlock(m_tagVars.get(), nullptr, false);
}

void CMannNewContextDialog::PopulateDatabaseCombo()
{
	IMannequinEditorManager* pManager = gEnv->pGameFramework->GetMannequinInterface().GetMannequinEditorManager();
	DynArray<const IAnimationDatabase*> databases;
	pManager->GetLoadedDatabases(databases);
	m_pDatabase->clear();
	m_pSlaveDatabase->clear();
	for (const IAnimationDatabase* pDatabase : databases)
	{
		const QVariant data = QVariant::fromValue(reinterpret_cast<quintptr>(pDatabase));
		m_pDatabase->addItem(QString::fromLocal8Bit(pDatabase->GetFilename()), data);
		m_pSlaveDatabase->addItem(QString::fromLocal8Bit(pDatabase->GetFilename()), data);
	}
	m_pDatabase->addItem(QString::fromLatin1(kNoContextDatabase), QVariant::fromValue<quintptr>(0));
	m_pSlaveDatabase->addItem(QString::fromLatin1(kNoContextDatabase), QVariant::fromValue<quintptr>(0));
}

void CMannNewContextDialog::PopulateControllerDefCombo()
{
	IMannequinEditorManager* pManager = gEnv->pGameFramework->GetMannequinInterface().GetMannequinEditorManager();
	DynArray<const SControllerDef*> definitions;
	pManager->GetLoadedControllerDefs(definitions);
	m_pSlaveControllerDef->clear();
	for (const SControllerDef* pDefinition : definitions)
		m_pSlaveControllerDef->addItem(QString::fromLocal8Bit(pDefinition->m_filename.c_str()), QVariant::fromValue(reinterpret_cast<quintptr>(pDefinition)));
	m_pSlaveControllerDef->addItem(QString::fromLatin1(kNoControllerDef), QVariant::fromValue<quintptr>(0));
}

void CMannNewContextDialog::Accept()
{
	CMannequinDialog* pDialog = CMannequinDialog::GetCurrentInstance();
	SMannequinContexts* pContexts = pDialog->Contexts();
	m_pData->startActive = m_pStartActive->isChecked();
	m_pData->name = m_pName->text().toLocal8Bit().constData();
	m_pData->contextID = m_pContext->currentData().toInt();
	m_pData->tags = m_tagControls.Get();
	m_pData->fragTags = m_pFragTags->text().toLocal8Bit().constData();

	const QByteArray modelPath = m_pModel->text().toLocal8Bit();
	if (!modelPath.isEmpty())
	{
		const char* extension = PathUtil::GetExt(modelPath.constData());
		const bool character = stricmp(extension, "chr") == 0 || stricmp(extension, "cdf") == 0 || stricmp(extension, "cga") == 0;
		if ((character && !m_pData->CreateCharInstance(modelPath.constData())) || (!character && !m_pData->CreateStatObj(modelPath.constData())))
		{
			CQuestionDialog::SWarning(tr("Missing file"), tr("Could not load model '%1'.").arg(m_pModel->text()));
			return;
		}
	}

	m_pData->database = reinterpret_cast<IAnimationDatabase*>(m_pDatabase->currentData().value<quintptr>());
	const int attachmentID = m_pAttachmentContext->currentData().toInt();
	m_pData->attachmentContext = attachmentID == CONTEXT_DATA_NONE ? "" : pContexts->m_controllerDef->m_scopeContexts.GetTagName(attachmentID);
	m_pData->attachment = m_pAttachment->text().toLocal8Bit().constData();
	m_pData->attachmentHelper = m_pAttachmentHelper->text().toLocal8Bit().constData();
	m_pData->startLocation.t = Vec3(m_pStartPos[0]->value(), m_pStartPos[1]->value(), m_pStartPos[2]->value());
	m_pData->startRotationEuler = Vec3(m_pStartRot[0]->value(), m_pStartRot[1]->value(), m_pStartRot[2]->value());
	m_pData->pSlaveDatabase = reinterpret_cast<IAnimationDatabase*>(m_pSlaveDatabase->currentData().value<quintptr>());
	m_pData->pControllerDef = reinterpret_cast<const SControllerDef*>(m_pSlaveControllerDef->currentData().value<quintptr>());
	if (m_pData->database)
		pDialog->Validate(*m_pData);

	if (m_mode != eContextDialog_Edit)
	{
		uint32 newDataID = 0;
		for (const SScopeContextData& context : pContexts->m_contextData)
			newDataID = std::max<uint32>(newDataID, context.dataID + 1);
		m_pData->dataID = newDataID;
		pContexts->m_contextData.push_back(*m_pData);
	}
	accept();
}

void CMannNewContextDialog::BrowseModel()
{
	string file;
	string initialDirectory = m_pModel->text().toLocal8Bit().constData();
	if (!initialDirectory.empty())
	{
		string path = PathUtil::AddSlash(PathUtil::GetGameFolder());
		path += PathUtil::GetPathWithoutFilename(initialDirectory);
		initialDirectory = path.c_str();
	}
	const string filter("Any Valid (*.cdf;*.cga;*.chr;*.cgf)|*.cdf;*.cga;*.chr;*.cgf|Animated (*.cdf;*.cga;*.chr)|*.cdf;*.cga;*.chr|Static (*.cgf)|*.cgf|All Files (*.*)|*.*||");
	if (CFileUtil::SelectSingleFile(EFILE_TYPE_GEOMETRY, file, filter, initialDirectory))
		m_pModel->setText(QString::fromLocal8Bit(file.c_str()));
}

void CMannNewContextDialog::CreateDatabase()
{
	QStringDialog dialog("New Database Name");
	if (dialog.exec() != QDialog::Accepted || dialog.GetString().empty())
		return;
	string filename = "Animations/Mannequin/ADB/";
	filename += dialog.GetString().c_str();
	filename += ".adb";
	filename = PathUtil::MakeGamePath(filename);
	IAnimationDatabaseManager& manager = gEnv->pGameFramework->GetMannequinInterface().GetAnimationDatabaseManager();
	const SControllerDef* pControllerDef = CMannequinDialog::GetCurrentInstance()->Contexts()->m_controllerDef;
	const IAnimationDatabase* pDatabase = manager.Load(filename);
	if (!pDatabase)
		pDatabase = manager.Create(filename, pControllerDef->m_filename.c_str());
	if (pDatabase)
	{
		PopulateDatabaseCombo();
		m_pDatabase->setCurrentIndex(m_pDatabase->findData(QVariant::fromValue(reinterpret_cast<quintptr>(pDatabase))));
	}
}
