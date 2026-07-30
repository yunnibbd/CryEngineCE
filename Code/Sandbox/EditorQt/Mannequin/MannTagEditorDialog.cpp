// Copyright 2012-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "stdafx.h"
#include "MannTagEditorDialog.h"

#include "Controls/QuestionDialog.h"
#include "MannTagDefEditorDialog.h"
#include "MannequinDialog.h"
#include <CryGame/IGameFramework.h>
#include <ICryMannequinEditor.h>
#include <PathUtils.h>
#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QFile>
#include <QFileDialog>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

namespace
{
QString ToQString(const string& value)
{
	return QString::fromLocal8Bit(value.c_str());
}

string ToString(const QString& value)
{
	return value.toLocal8Bit().constData();
}
}

//////////////////////////////////////////////////////////////////////////
static string GetNormalizedFilenameString(const string& filename)
{
	string normalizedFilename = PathUtil::AbsolutePathToGamePath(filename.c_str());
	normalizedFilename = PathUtil::ToUnixPath(normalizedFilename);
	return normalizedFilename;
}

//////////////////////////////////////////////////////////////////////////
CMannTagEditorDialog::CMannTagEditorDialog(IAnimationDatabase* animDB, FragmentID fragmentID)
	: CEditorDialog(QStringLiteral("MannequinTagEditor"))
	, m_pNameEdit(new QLineEdit(this))
	, m_pIsPersistent(new QCheckBox(tr("Persistent"), this))
	, m_pAutoReinstall(new QCheckBox(tr("Auto Update"), this))
	, m_pTagDefComboBox(new QComboBox(this))
	, m_pFragFileComboBox(new QComboBox(this))
	, m_contexts(NULL)
	, m_animDB(animDB)
	, m_fragmentID(fragmentID)
	, m_fragmentName("")
	, m_nOldADBFileIndex(0)
{
	setWindowTitle(tr("Mannequin FragmentID Editor"));
	resize(620, 680);
	m_contexts = CMannequinDialog::GetCurrentInstance()->Contexts();

	const char* fragmentName = m_animDB->GetFragmentDefs().GetTagName(m_fragmentID);
	m_pNameEdit->setText(QString::fromUtf8(fragmentName));

	const SControllerDef* pControllerDef = m_contexts->m_controllerDef;
	const CTagDefinition& tagDef = pControllerDef->m_scopeIDs;
	m_scopeTagsControl.SetTagDef(&tagDef);

	const SFragmentDef& fragmentDef = pControllerDef->GetFragmentDef(m_fragmentID);
	const CTagDefinition* pFragTagDef = pControllerDef->GetFragmentTagDef(m_fragmentID);

	const ActionScopes scopeMask = fragmentDef.scopeMaskList.GetDefault();
	STagState<sizeof(ActionScopes)> tsScopeMask;
	tsScopeMask.SetFromInteger(scopeMask);
	m_scopeTagsControl.SetTagState(STagStateBase(tsScopeMask));

	m_pIsPersistent->setChecked((fragmentDef.flags & SFragmentDef::PERSISTENT) != 0);
	m_pAutoReinstall->setChecked((fragmentDef.flags & SFragmentDef::AUTO_REINSTALL_BEST_MATCH) != 0);

	InitialiseFragmentTags(pFragTagDef);
	InitialiseFragmentADBs();

	auto* pEditTagDefinitions = new QPushButton(tr("Edit..."), this);
	auto* pTagDefinitionRow = new QHBoxLayout;
	pTagDefinitionRow->addWidget(m_pTagDefComboBox, 1);
	pTagDefinitionRow->addWidget(pEditTagDefinitions);
	auto* pCreateDatabase = new QPushButton(tr("New..."), this);
	auto* pDatabaseRow = new QHBoxLayout;
	pDatabaseRow->addWidget(m_pFragFileComboBox, 1);
	pDatabaseRow->addWidget(pCreateDatabase);
	auto* pFlags = new QHBoxLayout;
	pFlags->addWidget(m_pIsPersistent);
	pFlags->addWidget(m_pAutoReinstall);
	pFlags->addStretch();
	auto* pForm = new QFormLayout;
	pForm->addRow(tr("Fragment ID Name:"), m_pNameEdit);
	pForm->addRow(tr("Tags Definition:"), pTagDefinitionRow);
	pForm->addRow(tr("Database File:"), pDatabaseRow);
	pForm->addRow(QString(), pFlags);
	auto* pScopes = new QGroupBox(tr("Default Scopes"), this);
	auto* pScopesLayout = new QVBoxLayout(pScopes);
	pScopesLayout->addWidget(&m_scopeTagsControl);
	auto* pButtons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
	auto* pLayout = new QVBoxLayout(this);
	pLayout->addLayout(pForm);
	pLayout->addWidget(pScopes, 1);
	pLayout->addWidget(pButtons);

	connect(pEditTagDefinitions, &QPushButton::clicked, this, &CMannTagEditorDialog::OnEditTagDefs);
	connect(pCreateDatabase, &QPushButton::clicked, this, &CMannTagEditorDialog::OnBnClickedCreateAdbFile);
	connect(m_pFragFileComboBox, QOverload<int>::of(&QComboBox::currentIndexChanged),
	        this, [this](int) { OnCbnSelchangeFragfileCombo(); });
	connect(pButtons, &QDialogButtonBox::accepted, this, &CMannTagEditorDialog::Accept);
	connect(pButtons, &QDialogButtonBox::rejected, this, &QDialog::reject);
}

CMannTagEditorDialog::~CMannTagEditorDialog()
{
}

int CMannTagEditorDialog::DoModal()
{
	return exec() == QDialog::Accepted ? IDOK : IDCANCEL;
}

//////////////////////////////////////////////////////////////////////////
void CMannTagEditorDialog::AddFragADBInternal(const string& ADBDisplayName, const string& normalizedFilename)
{
	m_vFragADBFiles.push_back(SFragmentTagEntry(ADBDisplayName, normalizedFilename));
	m_pFragFileComboBox->addItem(ToQString(ADBDisplayName), static_cast<int>(m_vFragADBFiles.size() - 1));
}

//////////////////////////////////////////////////////////////////////////
void CMannTagEditorDialog::AddFragADB(const string& filename)
{
	const string ADBDisplayName = PathUtil::GetFile(filename);

	for (TEntryContainer::const_iterator it = m_vFragADBFiles.begin(); it != m_vFragADBFiles.end(); ++it)
		if (ADBDisplayName.CompareNoCase(it->displayName) == 0)
			return;

	const string normalizedFilename = GetNormalizedFilenameString(filename);

	AddFragADBInternal(ADBDisplayName, normalizedFilename);
}

//////////////////////////////////////////////////////////////////////////
void CMannTagEditorDialog::InitialiseFragmentADBsRec(const string& baseDir)
{
	ICryPak* pCryPak = gEnv->pCryPak;
	_finddata_t fd;

	const string searchPath = baseDir + "*";
	intptr_t handle = pCryPak->FindFirst(searchPath.c_str(), &fd);
	if (handle != -1)
	{
		do
		{
			if (fd.name[0] == '.')
			{
				continue;
			}

			string filename(baseDir + fd.name);
			if (fd.attrib & _A_SUBDIR)
			{
				InitialiseFragmentADBsRec(filename + "/");
			}
			else
			{
				if (filename.Right(4) == ".adb")
				{
					AddFragADB(filename);
				}
			}
		}
		while (pCryPak->FindNext(handle, &fd) >= 0);

		pCryPak->FindClose(handle);
	}
}

//////////////////////////////////////////////////////////////////////////
void CMannTagEditorDialog::InitialiseFragmentADBs()
{
	InitialiseFragmentADBsRec(MANNEQUIN_FOLDER.c_str());

	const char* filename = m_animDB->FindSubADBFilenameForID(m_fragmentID);
	const string cleanName = PathUtil::GetFile(filename);

	TEntryContainer::const_iterator it = m_vFragADBFiles.begin();
	for (; it != m_vFragADBFiles.end(); ++it)
		if (cleanName.CompareNoCase(it->displayName) == 0)
			break;

	if (it != m_vFragADBFiles.end())
	{
		m_nOldADBFileIndex = m_pFragFileComboBox->findText(ToQString(it->displayName), Qt::MatchFixedString);
		if (m_nOldADBFileIndex >= 0)
			m_pFragFileComboBox->setCurrentIndex(m_nOldADBFileIndex);
	}
}

//////////////////////////////////////////////////////////////////////////
void CMannTagEditorDialog::ResetFragmentADBs()
{
	m_pFragFileComboBox->clear();
	m_vFragADBFiles.clear();

	InitialiseFragmentADBs();
}

//////////////////////////////////////////////////////////////////////////
void CMannTagEditorDialog::InitialiseFragmentTagsRec(const string& baseDir)
{
	ICryPak* pCryPak = gEnv->pCryPak;
	_finddata_t fd;

	const string searchPath = baseDir + "*.xml";
	intptr_t handle = pCryPak->FindFirst(searchPath.c_str(), &fd);
	if (handle != -1)
	{
		do
		{
			if (fd.name[0] == '.')
			{
				continue;
			}

			string filename(baseDir + fd.name);
			if (fd.attrib & _A_SUBDIR)
			{
				InitialiseFragmentTagsRec(filename + "/");
			}
			else
			{
				if (XmlNodeRef root = GetISystem()->LoadXmlFromFile(filename.c_str()))
				{
					// Ignore non-tagdef XML files
					string tag = root->getTag();
					if (tag == "TagDefinition")
					{
						IAnimationDatabaseManager& db = gEnv->pGameFramework->GetMannequinInterface().GetAnimationDatabaseManager();
						const CTagDefinition* pTagDef = db.LoadTagDefs(filename.c_str(), true);
						if (pTagDef)
						{
							AddTagDef(pTagDef->GetFilename());
						}
					}
				}
			}
		}
		while (pCryPak->FindNext(handle, &fd) >= 0);

		pCryPak->FindClose(handle);
	}
}

//////////////////////////////////////////////////////////////////////////
void CMannTagEditorDialog::InitialiseFragmentTags(const CTagDefinition* pTagDef)
{
	m_entries.clear();
	AddTagDefInternal("", "");

	InitialiseFragmentTagsRec(MANNEQUIN_FOLDER.c_str());

	RefreshFragmentTagDefinitionsComboBox();

	SelectTagDefByTagDef(pTagDef);
}

//////////////////////////////////////////////////////////////////////////
void CMannTagEditorDialog::Accept()
{
	IMannequin& mannequinSys = gEnv->pGameFramework->GetMannequinInterface();
	IMannequinEditorManager* pManEditMan = mannequinSys.GetMannequinEditorManager();
	assert(pManEditMan);

	m_fragmentName = ToString(m_pNameEdit->text());

	const string commonErrorMessage = "Failed to create FragmentID with name '" + m_fragmentName + "'.\n  Reason:\n\n  ";

	EModifyFragmentIdResult result = pManEditMan->RenameFragmentID(m_animDB->GetFragmentDefs(), m_fragmentID, m_fragmentName.c_str());

	if (result != eMFIR_Success)
	{
		switch (result)
		{
		case eMFIR_DuplicateName:
			CQuestionDialog::SCritical(QObject::tr(""), QString::fromLocal8Bit((commonErrorMessage + "There is already a FragmentID with this name.").c_str()));
			break;

		case eMFIR_InvalidNameIdentifier:
			CQuestionDialog::SCritical(QObject::tr(""), QString::fromLocal8Bit((commonErrorMessage + "Invalid name identifier for a FragmentID.\n  A valid name can only use a-Z, A-Z, 0-9 and _ characters and cannot start with a digit.").c_str()));
			break;

		case eMFIR_UnknownInputTagDefinition:
			CQuestionDialog::SCritical(QObject::tr(""), QString::fromLocal8Bit((commonErrorMessage + "Unknown input tag definition. Your changes cannot be saved.").c_str()));
			break;

		case eMFIR_InvalidFragmentId:
			CQuestionDialog::SCritical(QObject::tr(""), QString::fromLocal8Bit((commonErrorMessage + "Invalid FragmentID. Your changes cannot be saved.").c_str()));
			break;

		default:
			assert(false);
			break;
		}
		return;
	}

	ProcessFragmentTagChanges();
	ProcessFlagChanges();
	ProcessScopeTagChanges();

	accept();
}

//////////////////////////////////////////////////////////////////////////
const string CMannTagEditorDialog::GetCurrentADBFileSel() const
{
	const int nIndex = m_pFragFileComboBox->currentIndex();
	if (nIndex < 0)
		return string();

	if (m_nOldADBFileIndex == nIndex)
		return string();

	return m_vFragADBFiles[m_pFragFileComboBox->itemData(nIndex).toInt()].filename;
}

//////////////////////////////////////////////////////////////////////////
void CMannTagEditorDialog::ProcessFragmentADBChanges()
{
	const string sADBFileName = GetCurrentADBFileSel();

	if (sADBFileName.empty())
		return;

	IMannequin& mannequinSys = gEnv->pGameFramework->GetMannequinInterface();
	IMannequinEditorManager* pMannequinEditorManager = mannequinSys.GetMannequinEditorManager();
	CRY_ASSERT(pMannequinEditorManager);

	const char* const currentSubADBFragmentFilterFilename = m_animDB->FindSubADBFilenameForID(m_fragmentID);
	if (currentSubADBFragmentFilterFilename && currentSubADBFragmentFilterFilename[0])
	{
		pMannequinEditorManager->RemoveSubADBFragmentFilter(m_animDB, currentSubADBFragmentFilterFilename, m_fragmentID);
	}
	pMannequinEditorManager->AddSubADBFragmentFilter(m_animDB, sADBFileName.c_str(), m_fragmentID);

	CMannequinDialog::GetCurrentInstance()->FragmentBrowser()->SetADBFileNameTextToCurrent();
}

//////////////////////////////////////////////////////////////////////////
void CMannTagEditorDialog::ProcessFragmentTagChanges()
{
	const SControllerDef* pControllerDef = m_contexts->m_controllerDef;
	assert(pControllerDef);

	IMannequin& mannequinSys = gEnv->pGameFramework->GetMannequinInterface();

	const string tagsFilename = GetSelectedTagDefFilename();
	const bool hasFilename = !tagsFilename.empty();
	const CTagDefinition* pTagDef = hasFilename ? mannequinSys.GetAnimationDatabaseManager().LoadTagDefs(tagsFilename.c_str(), true) : NULL;
	const CTagDefinition* pCurFragFragTagDef = pControllerDef->GetFragmentTagDef(m_fragmentID);

	if (pTagDef == pCurFragFragTagDef)
		return;

	IMannequinEditorManager* pManEditMan = mannequinSys.GetMannequinEditorManager();
	assert(pManEditMan);

	pManEditMan->SetFragmentTagDef(pControllerDef->m_fragmentIDs, m_fragmentID, pTagDef);
}

//////////////////////////////////////////////////////////////////////////
void CMannTagEditorDialog::ProcessFlagChanges()
{
	const SControllerDef* pControllerDef = m_contexts->m_controllerDef;
	assert(pControllerDef);
	SFragmentDef fragmentDef = pControllerDef->GetFragmentDef(m_fragmentID);

	IMannequin& mannequinSys = gEnv->pGameFramework->GetMannequinInterface();

	uint8 flags = 0;
	if (m_pIsPersistent->isChecked())
	{
		flags |= SFragmentDef::PERSISTENT;
	}
	if (m_pAutoReinstall->isChecked())
	{
		flags |= SFragmentDef::AUTO_REINSTALL_BEST_MATCH;
	}

	if (flags == fragmentDef.flags)
		return;

	fragmentDef.flags = flags;

	IMannequinEditorManager* pManEditMan = mannequinSys.GetMannequinEditorManager();
	assert(pManEditMan);

	pManEditMan->SetFragmentDef(*pControllerDef, m_fragmentID, fragmentDef);
}

//////////////////////////////////////////////////////////////////////////
void CMannTagEditorDialog::ProcessScopeTagChanges()
{
	const ActionScopes scopeMask = m_contexts->m_controllerDef->GetFragmentDef(m_fragmentID).scopeMaskList.GetDefault();
	const ActionScopes scopeTags = *((ActionScopes*)(&m_scopeTagsControl.GetTagState()));

	if (scopeMask == scopeTags)
		return;

	IMannequin& mannequinSys = gEnv->pGameFramework->GetMannequinInterface();
	IMannequinEditorManager* pManEditMan = mannequinSys.GetMannequinEditorManager();

	assert(pManEditMan);
	assert(m_contexts->m_controllerDef);

	SFragmentDef fragmentDef = m_contexts->m_controllerDef->GetFragmentDef(m_fragmentID);
	fragmentDef.scopeMaskList.Insert(SFragTagState(), scopeTags);

	pManEditMan->SetFragmentDef(*m_contexts->m_controllerDef, m_fragmentID, fragmentDef);

	CMannequinDialog::GetCurrentInstance()->FragmentEditor()->TrackPanel()->SetCurrentFragment();
}

//////////////////////////////////////////////////////////////////////////
void CMannTagEditorDialog::OnEditTagDefs()
{
	const int selIndex = m_pTagDefComboBox->currentIndex();
	string displayName;
	if (selIndex >= 0)
		displayName = ToString(m_pTagDefComboBox->itemText(selIndex));
	CMannTagDefEditorDialog dialog(ToQString(displayName));
	dialog.DoModal();

	RefreshFragmentTagDefinitionsComboBox();

	const CTagDefinition* pFragTagDef = m_contexts->m_controllerDef->GetFragmentTagDef(m_fragmentID);
	SelectTagDefByTagDef(pFragTagDef);
}

void CMannTagEditorDialog::RefreshFragmentTagDefinitionsComboBox()
{
	// Update the list of tag defs in the combo box in case new ones have been created
	m_pTagDefComboBox->clear();
	m_entries.clear();
	AddTagDefInternal("", "");

	IMannequinEditorManager* pManEditMan = gEnv->pGameFramework->GetMannequinInterface().GetMannequinEditorManager();
	DynArray<const CTagDefinition*> tagDefs;
	pManEditMan->GetLoadedTagDefs(tagDefs);

	for (DynArray<const CTagDefinition*>::const_iterator it = tagDefs.begin(), itEnd = tagDefs.end(); it != itEnd; ++it)
	{
		AddTagDef((*it)->GetFilename());
	}
}

//////////////////////////////////////////////////////////////////////////
void CMannTagEditorDialog::AddTagDef(const string& filename)
{
	const string tagDefDisplayName = PathUtil::GetFile(filename);

	if (ContainsTagDefDisplayName(tagDefDisplayName))
		return;

	// Only add filenames with "tag" in it
	const bool isFragTagDefinitionFile = (strstri(filename.c_str(), "tag") != 0);
	if (!isFragTagDefinitionFile)
		return;

	const string normalizedFilename = GetNormalizedFilenameString(filename);

	IMannequin& mannequinSys = gEnv->pGameFramework->GetMannequinInterface();
	if (!mannequinSys.GetAnimationDatabaseManager().LoadTagDefs(filename.c_str(), true))
		return;

	AddTagDefInternal(tagDefDisplayName, normalizedFilename);
}

//////////////////////////////////////////////////////////////////////////
void CMannTagEditorDialog::AddTagDefInternal(const string& tagDefDisplayName, const string& normalizedFilename)
{
	m_entries.push_back(SFragmentTagEntry(tagDefDisplayName, normalizedFilename));
	m_pTagDefComboBox->addItem(ToQString(tagDefDisplayName), static_cast<int>(m_entries.size() - 1));
}

//////////////////////////////////////////////////////////////////////////
bool CMannTagEditorDialog::ContainsTagDefDisplayName(const string& tagDefDisplayNameToSearch) const
{
	const size_t entriesCount = m_entries.size();
	for (size_t i = 0; i < entriesCount; ++i)
	{
		const SFragmentTagEntry& entry = m_entries[i];
		if (tagDefDisplayNameToSearch.CompareNoCase(entry.displayName) == 0)
			return true;
	}

	return false;
}

//////////////////////////////////////////////////////////////////////////
const string CMannTagEditorDialog::GetSelectedTagDefFilename() const
{
	const int nIndex = m_pTagDefComboBox->currentIndex();

	if (nIndex >= 0)
		return m_entries[m_pTagDefComboBox->itemData(nIndex).toInt()].filename;

	return "";
}

//////////////////////////////////////////////////////////////////////////
void CMannTagEditorDialog::SelectTagDefByFilename(const string& filename)
{
	const string normalizedFilename = GetNormalizedFilenameString(filename);

	const size_t entriesCount = m_entries.size();
	for (size_t i = 0; i < entriesCount; ++i)
	{
		const SFragmentTagEntry& entry = m_entries[i];
		if (normalizedFilename.CompareNoCase(entry.filename) == 0)
		{
			const int nIndex = m_pTagDefComboBox->findText(ToQString(entry.displayName), Qt::MatchFixedString);
			if (nIndex >= 0)
				m_pTagDefComboBox->setCurrentIndex(nIndex);
			return;
		}
	}

	m_pTagDefComboBox->setCurrentIndex(0);
}

//////////////////////////////////////////////////////////////////////////
void CMannTagEditorDialog::SelectTagDefByTagDef(const CTagDefinition* pTagDef)
{
	if (!pTagDef)
	{
		m_pTagDefComboBox->setCurrentIndex(0);
		return;
	}

	SelectTagDefByFilename(pTagDef->GetFilename());
}

void CMannTagEditorDialog::OnCbnSelchangeFragfileCombo()
{
	ProcessFragmentADBChanges();
}

void CMannTagEditorDialog::OnBnClickedCreateAdbFile()
{
	const char* fragName = (m_fragmentID != FRAGMENT_ID_INVALID) ? m_animDB->GetFragmentDefs().GetTagName(m_fragmentID) : "NoFragment";
	const QString suggestedPath = QString::fromLocal8Bit(MANNEQUIN_FOLDER.c_str()) + QString::fromUtf8(fragName) + QStringLiteral(".adb");
	QString filename = QFileDialog::getSaveFileName(this, tr("Create Animation Database"), suggestedPath,
	                                                tr("ADB Files (*.adb);;All Files (*.*)"));
	if (filename.isEmpty())
		return;
	if (!filename.endsWith(QStringLiteral(".adb"), Qt::CaseInsensitive))
		filename += QStringLiteral(".adb");

	QFile file(filename);
	if (!file.open(QIODevice::WriteOnly | QIODevice::Append))
	{
		CQuestionDialog::SCritical(tr("Create Animation Database"), tr("Unable to create %1").arg(filename));
		return;
	}
	file.close();

	const string normalizedFilename = GetNormalizedFilenameString(ToString(filename));
	m_animDB->RemoveSubADBFragmentFilter(m_fragmentID);
	m_animDB->AddSubADBFragmentFilter(normalizedFilename.c_str(), m_fragmentID);
	ResetFragmentADBs();
}
