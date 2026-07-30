// Copyright 2005-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "Util/Image.h"
#include "FacialEditorDialog.h"
#include "QtViewPane.h"
#include "Dialogs/QStringDialog.h"
#include "SelectAnimationDialog.h"
#include <CrySystem/File/IAVI_Reader.h>
#include <CryMovie/IMovieSystem.h>
#include "JoystickUtils.h"

#include <Cry3DEngine/I3DEngine.h>
#include <CryAnimation/ICryAnimation.h>
#include <CrySystem/ILocalizationManager.h>
#include "QT/Widgets/QWaitProgress.h"
#include "PathUtils.h"
#include "ModelViewport.h"
#include "Dialogs/QNumericBoxDialog.h"
#include <QAction>
#include <QCloseEvent>
#include <QDockWidget>
#include <QDirIterator>
#include <QFileDialog>
#include <QFileInfo>
#include <QMenu>
#include <QMenuBar>
#include <QSettings>
#include <QVBoxLayout>
#include <QWheelEvent>

#define FACEED_FILE_FILTER            ""

#define FACEED_PROJECT_EXT            "fpj"
#define FACEED_LIBRARY_EXT            "fxl"
#define FACEED_SEQUENCE_EXT           "fsq"
#define FACEED_JOYSTICK_EXT           "joy"
#define FACEED_PROJECT_FILTER         "Facial Editor Project Files (*.fpj)|*.fpj"
#define FACEED_LIBRARY_FILTER         "Facial Expressions Library Files (*.fxl)|*.fxl"
#define FACEED_SEQUENCE_FILTER        "Facial Sequence Files (*.fsq)|*.fsq"
#define FACEED_JOYSTICK_FILTER        "Facial Joystick Files (*.joy)|*.joy"
#define FACEED_CHARACTER_FILES_FILTER "Facial Character And Character Definition Files (*.cdf;*.chr)|*.cdf;*.chr"

#include "Controls/QuestionDialog.h"

namespace
{
	QString ToQtFileFilter(const char* legacyFilter)
	{
		const QStringList parts = QString::fromUtf8(legacyFilter ? legacyFilter : "").split(QLatin1Char('|'));
		QStringList filters;
		for (int i = 0; i < parts.size(); i += 2)
			if (!parts[i].isEmpty())
				filters.push_back(parts[i]);
		return filters.join(QStringLiteral(";;"));
	}

	bool SelectOpenFile(QWidget* pParent, const char* filter, const string& initialDirectory, string& output)
	{
		const QString filename = QFileDialog::getOpenFileName(pParent, QObject::tr("Open File"), QString::fromUtf8(initialDirectory.c_str()), ToQtFileFilter(filter));
		if (filename.isEmpty())
			return false;
		output = filename.toUtf8().constData();
		return true;
	}

	bool SelectOpenFiles(QWidget* pParent, const char* filter, const string& initialDirectory, std::vector<string>& output)
	{
		const QStringList filenames = QFileDialog::getOpenFileNames(pParent, QObject::tr("Open Files"), QString::fromUtf8(initialDirectory.c_str()), ToQtFileFilter(filter));
		if (filenames.isEmpty())
			return false;
		output.clear();
		for (const QString& filename : filenames)
			output.emplace_back(filename.toUtf8().constData());
		return true;
	}

	bool SelectSaveFile(QWidget* pParent, const char* filter, const char* extension, const string& initialDirectory, string& output)
	{
		QString filename = QFileDialog::getSaveFileName(pParent, QObject::tr("Save File"), QString::fromUtf8(initialDirectory.c_str()), ToQtFileFilter(filter));
		if (filename.isEmpty())
			return false;
		if (extension && *extension && QFileInfo(filename).suffix().isEmpty())
			filename += QStringLiteral(".") + QString::fromUtf8(extension);
		output = filename.toUtf8().constData();
		return true;
	}
}

REGISTER_VIEWPANE_FACTORY_AND_MENU(CFacialEditorDialog, FACIAL_EDITOR_NAME, "Animation", false, "Animation")

//////////////////////////////////////////////////////////////////////////
CFacialEditorDialog::CFacialEditorDialog(QWidget* pParent)
	: CDockableWindow(pParent)
	, m_panePreview(nullptr)
	, m_pPreviewDock(nullptr)
	, m_panePreviewOptions(nullptr)
	, m_pPreviewOptionsDock(nullptr)
	, m_paneExpressions(nullptr)
	, m_pExpressionsDock(nullptr)
	, m_paneSliders(nullptr)
	, m_pSlidersDock(nullptr)
	, m_pSequenceDock(nullptr)
	, m_paneJoysticks(nullptr)
	, m_pJoysticksDock(nullptr)
	, m_paneVideoFrame(nullptr)
	, m_pVideoFrameDock(nullptr)
	, m_pContext(nullptr)
	, m_morphCheckReportDialog("Morph Check")
{
	setObjectName(QStringLiteral("FacialEditor"));
	setWindowTitle(tr(FACIAL_EDITOR_NAME));
	BuildUi();
	BuildMenus();
	MakeNewProject();
	LoadSettings();
	SetContext(m_pContext);
}

//////////////////////////////////////////////////////////////////////////
CFacialEditorDialog::~CFacialEditorDialog()
{
	SaveSettings();
	m_paneSequence.setParent(nullptr);
	delete m_pContext;
}

//////////////////////////////////////////////////////////////////////////
int CFacialEditorDialog::GetNumMorphTargets() const
{
	IFacialModel* pModel = (m_pContext ? m_pContext->pModel : 0);
	return (pModel ? pModel->GetEffectorCount() : 0);
}

//////////////////////////////////////////////////////////////////////////
const char* CFacialEditorDialog::GetMorphTargetName(int index) const
{
	IFacialModel* pModel = (m_pContext ? m_pContext->pModel : 0);
	IFacialEffector* pEffector = (pModel && index >= 0 && index < pModel->GetEffectorCount() ? pModel->GetEffector(index) : 0);
	const char* name = (pEffector ? pEffector->GetName() : 0);
	return (name ? name : "");
}

//////////////////////////////////////////////////////////////////////////
void CFacialEditorDialog::PreviewEffector(int index, float value)
{
	IFacialModel* pModel = (m_pContext ? m_pContext->pModel : 0);
	IFacialEffector* pEffector = (pModel && index >= 0 && index < pModel->GetEffectorCount() ? pModel->GetEffector(index) : 0);
	if (m_paneSliders)
		m_paneSliders->SetMorphWeight(pEffector, value);
}

//////////////////////////////////////////////////////////////////////////
void CFacialEditorDialog::ClearAllPreviewEffectors()
{
	if (m_paneSliders)
		m_paneSliders->ClearAllMorphs();
}

//////////////////////////////////////////////////////////////////////////
void CFacialEditorDialog::SetForcedNeckRotation(const Quat& rotation)
{
	if (m_panePreview)
		m_panePreview->SetForcedNeckRotation(rotation);
}

//////////////////////////////////////////////////////////////////////////
void CFacialEditorDialog::SetForcedEyeRotation(const Quat& rotation, EyeType eye)
{
	if (m_panePreview)
		m_panePreview->SetForcedEyeRotation(rotation, eye);
}

//////////////////////////////////////////////////////////////////////////
int CFacialEditorDialog::GetJoystickCount() const
{
	IJoystickSet* pJoysticks = (m_pContext ? m_pContext->GetJoystickSet() : 0);
	return (pJoysticks ? pJoysticks->GetJoystickCount() : 0);
}

//////////////////////////////////////////////////////////////////////////
const char* CFacialEditorDialog::GetJoystickName(int joystickIndex) const
{
	IJoystickSet* pJoysticks = (m_pContext ? m_pContext->GetJoystickSet() : 0);
	IJoystick* pJoystick = (pJoysticks && joystickIndex >= 0 && joystickIndex < pJoysticks->GetJoystickCount() ? pJoysticks->GetJoystick(joystickIndex) : 0);
	const char* name = (pJoystick ? pJoystick->GetName() : 0);
	return (name ? name : "");
}

//////////////////////////////////////////////////////////////////////////
void CFacialEditorDialog::SetJoystickPosition(int joystickIndex, float x, float y)
{
	IJoystickSet* pJoysticks = (m_pContext ? m_pContext->GetJoystickSet() : 0);
	IJoystick* pJoystick = (pJoysticks && joystickIndex >= 0 && joystickIndex < pJoysticks->GetJoystickCount() ? pJoysticks->GetJoystick(joystickIndex) : 0);
	float time = (m_pContext ? m_pContext->GetSequenceTime() : 0);
	float axisValues[2] = { x, y };
	for (IJoystick::ChannelType axis = IJoystick::ChannelType(0); axis < 2; axis = IJoystick::ChannelType(axis + 1))
	{
		IJoystickChannel* pChannel = (pJoystick ? pJoystick->GetChannel(axis) : 0);
		bool axisFlipped = (pChannel ? pChannel->GetFlipped() : 0);
		float value = (axisFlipped ? -axisValues[axis] : axisValues[axis]);
		JoystickUtils::SetKey(pChannel, time, value);
	}
}

//////////////////////////////////////////////////////////////////////////
void CFacialEditorDialog::GetJoystickPosition(int joystickIndex, float& x, float& y) const
{
	IJoystickSet* pJoysticks = (m_pContext ? m_pContext->GetJoystickSet() : 0);
	IJoystick* pJoystick = (pJoysticks && joystickIndex >= 0 && joystickIndex < pJoysticks->GetJoystickCount() ? pJoysticks->GetJoystick(joystickIndex) : 0);
	float time = (m_pContext ? m_pContext->GetSequenceTime() : 0);
	float* axisValues[2] = { &x, &y };
	for (IJoystick::ChannelType axis = IJoystick::ChannelType(0); axis < 2; axis = IJoystick::ChannelType(axis + 1))
	{
		IJoystickChannel* pChannel = (pJoystick ? pJoystick->GetChannel(axis) : 0);
		bool axisFlipped = (pChannel ? pChannel->GetFlipped() : 0);
		float value = (pChannel ? JoystickUtils::Evaluate(pChannel, time) : 0.0f);
		if (axisValues[axis])
			*axisValues[axis] = (axisFlipped ? -value : value);
	}
}

//////////////////////////////////////////////////////////////////////////
void CFacialEditorDialog::LoadJoystickFile(const char* filename)
{
	m_pContext->LoadJoystickSet(filename);
}

//////////////////////////////////////////////////////////////////////////
void CFacialEditorDialog::LoadCharacter(const char* filename)
{
	m_pContext->LoadCharacter(filename);
	SetContext(m_pContext);   // Reload context.
}

//////////////////////////////////////////////////////////////////////////
void CFacialEditorDialog::LoadSequence(const char* filename)
{
	m_pContext->LoadSequence(filename);
}

//////////////////////////////////////////////////////////////////////////
void CFacialEditorDialog::SetVideoFrameResolution(int width, int height, int bpp)
{
	if (m_paneVideoFrame)
		m_paneVideoFrame->SetResolution(width, height, bpp);
}

//////////////////////////////////////////////////////////////////////////
int CFacialEditorDialog::GetVideoFramePitch()
{
	return m_paneVideoFrame ? m_paneVideoFrame->GetPitch() : 0;
}

//////////////////////////////////////////////////////////////////////////
void* CFacialEditorDialog::GetVideoFrameBits()
{
	return m_paneVideoFrame ? m_paneVideoFrame->GetBits() : nullptr;
}

//////////////////////////////////////////////////////////////////////////
void CFacialEditorDialog::ShowVideoFramePane()
{
	if (m_pVideoFrameDock)
	{
		m_pVideoFrameDock->show();
		m_pVideoFrameDock->raise();
	}
	if (m_paneVideoFrame)
		m_paneVideoFrame->update();
}

//////////////////////////////////////////////////////////////////////////
void CFacialEditorDialog::BuildUi()
{
	setDockOptions(QMainWindow::AnimatedDocks | QMainWindow::AllowNestedDocks | QMainWindow::AllowTabbedDocks);
	setCentralWidget(new QWidget(this));

	{
		m_pExpressionsDock = new QDockWidget(tr("Expressions Explorer"), this);
		m_pExpressionsDock->setObjectName(QStringLiteral("FacialExpressions"));
		m_paneExpressions = new CFacialExpressionsDialog(m_pExpressionsDock);
		m_pExpressionsDock->setWidget(m_paneExpressions);
		addDockWidget(Qt::LeftDockWidgetArea, m_pExpressionsDock);
	}

	{
		m_pSlidersDock = new QDockWidget(tr("Effectors Sliders"), this);
		m_pSlidersDock->setObjectName(QStringLiteral("FacialSliders"));
		m_paneSliders = new CFacialSlidersDialog(m_pSlidersDock);
		m_pSlidersDock->setWidget(m_paneSliders);
		addDockWidget(Qt::LeftDockWidgetArea, m_pSlidersDock);
	}

	{
		m_pPreviewDock = new QDockWidget(tr("Preview"), this);
		m_pPreviewDock->setObjectName(QStringLiteral("FacialPreview"));
		m_panePreview = new CFacialPreviewDialog(m_pPreviewDock);
		m_pPreviewDock->setWidget(m_panePreview);
		addDockWidget(Qt::RightDockWidgetArea, m_pPreviewDock);
	}

	{
		m_pPreviewOptionsDock = new QDockWidget(tr("Preview Options"), this);
		m_pPreviewOptionsDock->setObjectName(QStringLiteral("FacialPreviewOptions"));
		m_panePreviewOptions = new CFacialPreviewOptionsDialog(m_pPreviewOptionsDock);
		m_panePreviewOptions->SetViewport(m_panePreview);
		m_pPreviewOptionsDock->setWidget(m_panePreviewOptions);
		addDockWidget(Qt::RightDockWidgetArea, m_pPreviewOptionsDock);
	}

	{
		m_pSequenceDock = new QDockWidget(tr("Sequence"), this);
		m_pSequenceDock->setObjectName(QStringLiteral("FacialSequence"));
		m_pSequenceDock->setWidget(&m_paneSequence);
		addDockWidget(Qt::BottomDockWidgetArea, m_pSequenceDock);
	}

	{
		m_pJoysticksDock = new QDockWidget(tr("Joysticks"), this);
		m_pJoysticksDock->setObjectName(QStringLiteral("FacialJoysticks"));
		m_paneJoysticks = new CFacialJoystickDialog(m_pJoysticksDock);
		m_pJoysticksDock->setWidget(m_paneJoysticks);
		addDockWidget(Qt::RightDockWidgetArea, m_pJoysticksDock);
	}

	{
		m_pVideoFrameDock = new QDockWidget(tr("Video Frame"), this);
		m_pVideoFrameDock->setObjectName(QStringLiteral("FacialVideoFrame"));
		m_paneVideoFrame = new CFacialVideoFrameDialog(m_pVideoFrameDock);
		m_pVideoFrameDock->setWidget(m_paneVideoFrame);
		addDockWidget(Qt::RightDockWidgetArea, m_pVideoFrameDock);
		m_pVideoFrameDock->hide();
	}
}

void CFacialEditorDialog::BuildMenus()
{
	auto addAction = [this](QMenu* pMenu, const QString& text, void (CFacialEditorDialog::*handler)())
	{
		QAction* pAction = pMenu->addAction(text);
		connect(pAction, &QAction::triggered, this, [this, handler](bool) { (this->*handler)(); });
	};

	QMenu* pProject = menuBar()->addMenu(tr("Project"));
	addAction(pProject, tr("New"), &CFacialEditorDialog::OnProjectNew);
	addAction(pProject, tr("Open..."), &CFacialEditorDialog::OnProjectOpen);
	addAction(pProject, tr("Save"), &CFacialEditorDialog::OnProjectSave);
	addAction(pProject, tr("Save As..."), &CFacialEditorDialog::OnProjectSaveAs);

	QMenu* pLibrary = menuBar()->addMenu(tr("Library"));
	addAction(pLibrary, tr("New"), &CFacialEditorDialog::OnLibraryNew);
	addAction(pLibrary, tr("Open..."), &CFacialEditorDialog::OnLibraryOpen);
	addAction(pLibrary, tr("Save"), &CFacialEditorDialog::OnLibrarySave);
	addAction(pLibrary, tr("Save As..."), &CFacialEditorDialog::OnLibrarySaveAs);
	addAction(pLibrary, tr("Export..."), &CFacialEditorDialog::OnLibraryExport);
	addAction(pLibrary, tr("Import..."), &CFacialEditorDialog::OnLibraryImport);
	addAction(pLibrary, tr("Batch Update..."), &CFacialEditorDialog::OnLibraryBatchUpdateLibraries);
	addAction(pLibrary, tr("Morph Check"), &CFacialEditorDialog::OnMorphCheck);

	QMenu* pSequence = menuBar()->addMenu(tr("Sequence"));
	addAction(pSequence, tr("New"), &CFacialEditorDialog::OnSequenceNew);
	addAction(pSequence, tr("Open..."), &CFacialEditorDialog::OnSequenceOpen);
	addAction(pSequence, tr("Save"), &CFacialEditorDialog::OnSequenceSave);
	addAction(pSequence, tr("Save As..."), &CFacialEditorDialog::OnSequenceSaveAs);
	addAction(pSequence, tr("Load Sound..."), &CFacialEditorDialog::OnSequenceLoadSound);
	addAction(pSequence, tr("Load Skeleton Animation..."), &CFacialEditorDialog::OnSequenceLoadSkeletonAnimation);
	addAction(pSequence, tr("Text Lip Sync"), &CFacialEditorDialog::OnSequenceLipSync);
	addAction(pSequence, tr("Import FBX..."), &CFacialEditorDialog::OnSequenceImportFBX);
	addAction(pSequence, tr("Export Selected Expressions..."), &CFacialEditorDialog::OnSequenceExportSelectedExpressions);
	addAction(pSequence, tr("Import Expressions..."), &CFacialEditorDialog::OnSequenceImportExpressions);
	addAction(pSequence, tr("Batch Update..."), &CFacialEditorDialog::OnSequenceBatchUpdateSequences);
	addAction(pSequence, tr("Load Video Extracted Sequence..."), &CFacialEditorDialog::OnSequenceLoadVideoExtractedSequence);
	addAction(pSequence, tr("Load C3D..."), &CFacialEditorDialog::OnSequenceLoadC3DFile);
	addAction(pSequence, tr("Load Group..."), &CFacialEditorDialog::OnSeqenceLoadGroupFile);

	QMenu* pJoysticks = menuBar()->addMenu(tr("Joysticks"));
	addAction(pJoysticks, tr("New"), &CFacialEditorDialog::OnJoysticksNew);
	addAction(pJoysticks, tr("Open..."), &CFacialEditorDialog::OnJoysticksOpen);
	addAction(pJoysticks, tr("Save"), &CFacialEditorDialog::OnJoysticksSave);
	addAction(pJoysticks, tr("Save As..."), &CFacialEditorDialog::OnJoysticksSaveAs);
	addAction(pJoysticks, tr("Create Expression from Current Positions"), &CFacialEditorDialog::OnCreateExpressionFromCurrentPositions);

	QMenu* pTools = menuBar()->addMenu(tr("Tools"));
	addAction(pTools, tr("Load Character..."), &CFacialEditorDialog::OnLoadCharacter);
	addAction(pTools, tr("Batch Phoneme Extraction..."), &CFacialEditorDialog::OnBatchProcess_PhonemeExtraction);
	addAction(pTools, tr("Batch Apply Expression..."), &CFacialEditorDialog::OnBatchProcess_ApplyExpression);

	QMenu* pView = menuBar()->addMenu(tr("View"));
	for (QDockWidget* pDock : { m_pExpressionsDock, m_pSlidersDock, m_pPreviewDock, m_pPreviewOptionsDock, m_pSequenceDock, m_pJoysticksDock, m_pVideoFrameDock })
		pView->addAction(pDock->toggleViewAction());
}

void CFacialEditorDialog::LoadSettings()
{
	QSettings settings;
	settings.beginGroup(QStringLiteral("FacialEditor"));
	m_lastCharacter = settings.value(QStringLiteral("LastCharacter")).toString().toUtf8().constData();
	m_lastSequence = settings.value(QStringLiteral("LastSequence")).toString().toUtf8().constData();
	m_lastProject = settings.value(QStringLiteral("LastProject")).toString().toUtf8().constData();
	m_paneSequence.SetSmoothingSigma(settings.value(QStringLiteral("SmoothingSigma"), 0.1).toDouble());
	m_paneSequence.SetNoiseThreshold(settings.value(QStringLiteral("NoiseThreshold"), 0.1).toDouble());
	m_paneSequence.SetKeyCleanupThreshold(settings.value(QStringLiteral("KeyCleanupThreshold"), 0.1).toDouble());
	const QByteArray geometry = settings.value(QStringLiteral("Geometry")).toByteArray();
	const QByteArray state = settings.value(QStringLiteral("DockState")).toByteArray();
	settings.endGroup();
	if (!geometry.isEmpty())
		restoreGeometry(geometry);
	if (!state.isEmpty())
		restoreState(state);

	if (!m_lastProject.empty() && m_pContext->LoadProject(m_lastProject.c_str()))
	{
		string title;
		SetProjectTitle(title);
	}
}

void CFacialEditorDialog::SetProjectTitle(string& title)
{
	if (!m_pSequenceDock || !m_pContext || !m_pContext->GetSequence())
		return;

	string sequenceName = m_pContext->GetSequence()->GetName();
	if (sequenceName.empty())
		sequenceName = "new";
	title.Format("Project: %s  Sequence: %s", PathUtil::GetFileName(m_lastProject).c_str(), sequenceName.c_str());
	m_pSequenceDock->setWindowTitle(QString::fromUtf8(title.c_str()));
}

//////////////////////////////////////////////////////////////////////////
void CFacialEditorDialog::SaveSettings()
{
	if (m_pContext)
	{
		if (m_pContext->pCharacter)
		{
			m_lastCharacter = m_pContext->pCharacter->GetFilePath();
		}
		if (m_pContext->GetSequence() && strlen(m_pContext->GetSequence()->GetName()) > 0)
		{
			m_lastSequence = m_pContext->GetSequence()->GetName();
		}
	}

	QSettings settings;
	settings.beginGroup(QStringLiteral("FacialEditor"));
	settings.setValue(QStringLiteral("LastCharacter"), QString::fromUtf8(m_lastCharacter.c_str()));
	settings.setValue(QStringLiteral("LastSequence"), QString::fromUtf8(m_lastSequence.c_str()));
	settings.setValue(QStringLiteral("LastProject"), QString::fromUtf8(m_lastProject.c_str()));
	settings.setValue(QStringLiteral("SmoothingSigma"), m_paneSequence.GetSmoothingSigma());
	settings.setValue(QStringLiteral("NoiseThreshold"), m_paneSequence.GetNoiseThreshold());
	settings.setValue(QStringLiteral("KeyCleanupThreshold"), m_paneSequence.GetKeyCleanupThreshold());
	settings.setValue(QStringLiteral("Geometry"), saveGeometry());
	settings.setValue(QStringLiteral("DockState"), saveState());
	settings.endGroup();
}

//////////////////////////////////////////////////////////////////////////
bool CFacialEditorDialog::CloseCurrentSequence()
{
	if (m_pContext->GetSequence())
		m_lastSequence = m_pContext->GetSequence()->GetName();
	if (m_pContext->bSequenceModfied)
	{
		auto res = CQuestionDialog::SQuestion(QObject::tr(""), QObject::tr("Facial Sequence was modified.\r\nDo you want to save your changes?"), QDialogButtonBox::StandardButton::Yes | QDialogButtonBox::StandardButton::Cancel);

		if (res == QDialogButtonBox::StandardButton::Yes)
		{
			if (!SaveCurrentSequence())
				return false;
		}
		else if (res == QDialogButtonBox::StandardButton::Cancel)
		{
			return false;
		}

	}
	m_pContext->bSequenceModfied = false;
	return true;
}

//////////////////////////////////////////////////////////////////////////
bool CFacialEditorDialog::CloseCurrentLibrary()
{
	if (m_pContext->GetLibrary())
		m_lastLibrary = m_pContext->GetLibrary()->GetName();
	if (m_pContext->bLibraryModfied)
	{
		// As to save old project.
		auto res = CQuestionDialog::SQuestion(QObject::tr(""), QObject::tr("Save Current Expressions Library?"), QDialogButtonBox::StandardButton::Yes | QDialogButtonBox::StandardButton::No | QDialogButtonBox::StandardButton::Cancel);
		if (res == QDialogButtonBox::StandardButton::Yes)
		{
			if (!SaveCurrentLibrary())
			{
				return false;
			}
		}
		else if (res == QDialogButtonBox::StandardButton::Cancel)
		{
			return false;
		}
	}

	m_pContext->bLibraryModfied = false;
	return true;
}

//////////////////////////////////////////////////////////////////////////
bool CFacialEditorDialog::CloseCurrentJoysticks()
{
	if (m_pContext->bJoysticksModfied)
	{
		auto res = CQuestionDialog::SQuestion(QObject::tr(""), QObject::tr("Save Current Joystick Set?"), QDialogButtonBox::StandardButton::Yes | QDialogButtonBox::StandardButton::No | QDialogButtonBox::StandardButton::Cancel);
		if (res == QDialogButtonBox::StandardButton::Cancel)
		{
			return false;
		}
		if (res == QDialogButtonBox::StandardButton::Yes)
		{
			if (!SaveCurrentJoysticks())
				return false;
		}
	}
	m_pContext->bJoysticksModfied = false;
	return true;
}

//////////////////////////////////////////////////////////////////////////
typedef struct
{
	//float fScale;
	char szName[64];
}tJoystickTemp;

//////////////////////////////////////////////////////////////////////////
void CFacialEditorDialog::MergeVideoExtractedSequence(const char* filename, float startTime, bool loadSequence)
{
	// Load the file
	FILE* fpVideoFile = fopen(filename, "rt");
	if (!fpVideoFile)
		return;

	CUndo undo("Merge Video Extracted Sequence");
	if (m_pContext)
	{
		m_pContext->StoreSequenceUndo();
	}

	ShowVideoFramePane();

	// Add a phoneme strength channel if one does not already exist.
	IFacialAnimChannel* pPhonemeStrengthChannel = 0;
	for (int i = 0; i < m_pContext->GetSequence()->GetChannelCount(); i++)
	{
		if (m_pContext->GetSequence()->GetChannel(i)->GetFlags() & IFacialAnimChannel::FLAG_PHONEME_STRENGTH)
			pPhonemeStrengthChannel = m_pContext->GetSequence()->GetChannel(i);
	}
	if (!pPhonemeStrengthChannel)
	{
		IFacialAnimChannel* pLipSyncGroup = m_paneSequence.GetLipSyncGroup();
		if (!pLipSyncGroup)
		{
			fclose(fpVideoFile);
			fpVideoFile = NULL;
			return;
		}

		pPhonemeStrengthChannel = m_pContext->GetSequence()->CreateChannel();
		pPhonemeStrengthChannel->SetName("Phoneme Strength");
		pPhonemeStrengthChannel->SetFlags(IFacialAnimChannel::FLAG_PHONEME_STRENGTH);
		pPhonemeStrengthChannel->SetParent(pLipSyncGroup);
	}

	// read video file, number of frames, FPS and video resolution

	char szText[256];
	char szVideoFile[256];
	int nFrames;
	int nFPS;
	int w, h;

	while (1)
	{
		fgets(szText, 256, fpVideoFile);
		// at the beginning skip any line with comments
		if (szText[0] != '/')
			break;
	}

	sscanf(szText, "VideoFile=%s Frames=%d FPS=%d Width=%d Height=%d\n", szVideoFile, &nFrames, &nFPS, &w, &h);

	fgets(szText, 256, fpVideoFile);
	OutputDebugString(szText);
	sscanf(szText, "Markers=%d\n", &m_pContext->m_nMarkers);

	tJoystickTemp* lstScaleJoystick = new tJoystickTemp[256];

	for (int k = 0; k < 256; k++)
	{
		lstScaleJoystick[k].szName[0] = 0;
		//lstScaleJoystick[k].fScale=1.0f;
	}

	for (int k = 0; k < m_pContext->m_nMarkers; k++)
	{
		char szDummy[256];
		fgets(szText, 256, fpVideoFile);
		float fVal1, fVal2;
		sscanf(szText, "Joystick=%s Scale=(%f,%f)\n", szDummy, &fVal1, &fVal2);
		cry_strcpy(lstScaleJoystick[k].szName, szDummy);
		OutputDebugString(szText);

		char szDebug[256];
		cry_sprintf(szDebug, "Joystick=%s,Scale=%f,%f\n", lstScaleJoystick[k].szName, fVal1, fVal2);
		OutputDebugString(szDebug);
	}

	if (m_pContext)
	{
		char szFolder[256];
		const char* szEnd = filename + strlen(filename) - 1;
		while (*szEnd != '\\' && *szEnd != '/')
			szEnd--;
		const char* szSrc = filename;
		int k = 0;
		szEnd++;
		while (szSrc != szEnd)
			szFolder[k++] = *szSrc++;
		szFolder[k] = 0;

		char szDebug[256];
		string szVideoFilename = PathUtil::AddBackslash(PathUtil::GetPathWithoutFilename(filename).c_str()) + szVideoFile;
		cry_sprintf(szDebug, "\nLoading %s\n", szVideoFilename.c_str());
		OutputDebugString(szDebug);

		m_pContext->GetVideoFrameReader().AddAVI(szVideoFilename.c_str(), startTime);
		//IAVI_Reader *pAVIReader=m_pContext->GetAVIReader();
		//pAVIReader->OpenFile(szFilename);
		//	OutputDebugString("Cannot open %s\n",szFilename);

		m_pContext->m_lstPosDebug.clear();
		// frame 0 is empty
		tMarkerDebugInfo tPos;
		for (int k = 0; k < 16; k++)
			tPos.fX[k] = tPos.fY[k] = 0;
		m_pContext->m_lstPosDebug.push_back(tPos);
	}

	// set video frame resolution
	SetVideoFrameResolution(w, h, 24);

	// time is in seconds
	float fVideoFPS = 1.0f / (float)(nFPS);

	int nCurrFrame = 0;

	int nCount = GetJoystickCount();
	float* fPreviousDirX = new float[nCount];
	float* fPreviousDirY = new float[nCount];
	float* fCurrDirX = new float[nCount];
	float* fCurrDirY = new float[nCount];
	int* nJoystickSet = new int[nCount];

	for (int k = 0; k < nCount; k++)
	{
		fPreviousDirX[k] = 0;
		fPreviousDirY[k] = 0;
		fCurrDirX[k] = 0;
		fCurrDirY[k] = 0;
		nJoystickSet[k] = 0;
	} //k

	int nJoystickPhonemeStrenght = -1;

	for (int nFrameIndex = 0; nFrameIndex < nFrames; ++nFrameIndex)
	{
		//float oldTime = (nFrameIndex - 1) * fVideoFPS;
		float time = nFrameIndex * fVideoFPS;

		// Play back the sequence.
		if (fpVideoFile)
		{
			float fCurrTimeDiff = fVideoFPS; //time-oldTime;

			//if (fCurrTimeDiff>1.0f || fCurrTimeDiff<0)
			// reset, has been a big delay inbetween frames,
			// otherwise looks like it accelerates and then decelerates
			//fCurrTimeDiff=1.0f;

			// check if it is time to read the next frame
			//if (fCurrTimeDiff > fVideoFPS)
			{
				int nDummy;
				char szText[256];
				char szBuffer[256];

				//fCurrTimeDiff-=fVideoFPS; // adjust it precisely

				fgets(szText, 256, fpVideoFile);

				if (strncmp(szText, "End of file", 11) == 0)
				{
					// end of sequence
					fclose(fpVideoFile);
					fpVideoFile = NULL;
					break;
				}

				sscanf(szText, "FrameStart %d/%d\n", &nCurrFrame, &nDummy);

				tMarkerDebugInfo tPos;
				m_pContext->m_lstPosDebug.push_back(tPos);
				m_pContext->m_nMarkersDebug = 0;

				while (1)
				{
					fgets(szText, 256, fpVideoFile);

					if (strncmp(szText, "FrameEnd", 8) == 0)
						break; //end of this frame

					if (strncmp(szText, "Feature", 7) == 0)
					{
						// TODO: joystick names have silly spaces in them, sscanf doesnt parse them correctly
						// sscanf(szText,"Feature %s\n",szBuffer); // feature name
						cry_strcpy(szBuffer, &szText[8]); // skip "Feature "
						int nLen = strlen(szBuffer);
						szBuffer[nLen - 1] = 0; //skip '\n'

						fgets(szText, 256, fpVideoFile);  // position
						for (int joystickIndex = 0, joystickCount = GetJoystickCount(); joystickIndex < joystickCount; ++joystickIndex)
						{
							float fDirX, fDirY;
							sscanf(szText, "PositionJoystick=(%f,%f)\n", &fDirX, &fDirY);

							//OutputDebugString(szText);

							if (stricmp(GetJoystickName(joystickIndex), szBuffer) == 0)
							{

								//float fScale = 1.0f;

								for (int k = 0; k < m_pContext->m_nMarkers; k++)
								{
									if (stricmp(lstScaleJoystick[k].szName, szBuffer) == 0)
									{
										//fScale=lstScaleJoystick[k].fScale;

										if (stricmp(lstScaleJoystick[k].szName, "chin") == 0)
											nJoystickPhonemeStrenght = joystickIndex;

										break;
									}
								} //k

								IJoystickSet* pJoysticks = (m_pContext ? m_pContext->GetJoystickSet() : 0);
								IJoystick* pJoystick = (pJoysticks ? pJoysticks->GetJoystick(joystickIndex) : 0);
								float* axisValues[] = { &fDirX, &fDirY };
								for (IJoystick::ChannelType axis = IJoystick::ChannelType(0); axis < 2; axis = IJoystick::ChannelType(axis + 1))
								{
									IJoystickChannel* pChannel = (pJoystick ? pJoystick->GetChannel(axis) : 0);
									*axisValues[axis] *= (pChannel ? pChannel->GetVideoMarkerScale() : 1.0f);
									*axisValues[axis] += (pChannel ? pChannel->GetVideoMarkerOffset() : 0.0f);
								}

								{
									fCurrDirX[joystickIndex] = fDirX;
									fCurrDirY[joystickIndex] = fDirY;
								}

								fPreviousDirX[joystickIndex] = fCurrDirX[joystickIndex];
								fPreviousDirY[joystickIndex] = fCurrDirY[joystickIndex];

								fCurrDirX[joystickIndex] = fDirX;
								fCurrDirY[joystickIndex] = fDirY;

								// If this is the first value we have found for this joystick, clear the keys from the start of the sequence to the current time.
								if (!nJoystickSet[joystickIndex])
								{
									IJoystickSet* pJoysticks = (m_pContext ? m_pContext->GetJoystickSet() : 0);
									IJoystick* pJoystick = (pJoysticks ? pJoysticks->GetJoystick(joystickIndex) : 0);
									for (IJoystick::ChannelType axis = IJoystick::ChannelType(0); axis < 2; axis = IJoystick::ChannelType(axis + 1))
									{
										IJoystickChannel* pChannel = (pJoystick ? pJoystick->GetChannel(axis) : 0);
										JoystickUtils::RemoveKeysInRange(pChannel, startTime, startTime + time);
									}
								}

								nJoystickSet[joystickIndex] = 1;

								fgets(szText, 256, fpVideoFile);  // position2D
								//OutputDebugString(szText);
								tMarkerDebugInfo* pPos = &m_pContext->m_lstPosDebug[nCurrFrame];
								sscanf(szText, "Position2D=(%f,%f)\n", &pPos->fX[m_pContext->m_nMarkersDebug], &pPos->fY[m_pContext->m_nMarkersDebug]);
								m_pContext->m_nMarkersDebug++;

								break;
							}
						} // joystick index

					}
				} //1
			}

			float fLerp = fCurrTimeDiff / (fVideoFPS);
			//fLerp=0;
			if (fLerp < 0) fLerp = 0;
			else if (fLerp > 1.0f)
				fLerp = 1.0f;

			for (int joystickIndex = 0, joystickCount = GetJoystickCount(); joystickIndex < joystickCount; ++joystickIndex)
			{
				if (nJoystickSet[joystickIndex] == 0)
					continue;

				float fDirs[2];
				fDirs[0] = fPreviousDirX[joystickIndex] + fLerp * (fCurrDirX[joystickIndex] - fPreviousDirX[joystickIndex]);
				fDirs[1] = fPreviousDirY[joystickIndex] + fLerp * (fCurrDirY[joystickIndex] - fPreviousDirY[joystickIndex]);

				/*
				   if (joystickIndex==nJoystickPhonemeStrenght)
				   {
				   ISplineInterpolator* pPhonemeStrengthSpline = pPhonemeStrengthChannel->GetInterpolator();
				   if (pPhonemeStrengthSpline)
				   {
				    pPhonemeStrengthSpline->RemoveKeysInRange(time, time + fVideoFPS);
				    //pPhonemeStrengthSpline->InsertKeyFloat(time, fDirs[1]);
				    pPhonemeStrengthSpline->InsertKeyFloat(time, 1);
				   }
				   }
				 */

				IJoystickSet* pJoysticks = (m_pContext ? m_pContext->GetJoystickSet() : 0);
				IJoystick* pJoystick = (pJoysticks ? pJoysticks->GetJoystick(joystickIndex) : 0);
				for (IJoystick::ChannelType axis = IJoystick::ChannelType(0); axis < 2; axis = IJoystick::ChannelType(axis + 1))
				{
					IJoystickChannel* pChannel = (pJoystick ? pJoystick->GetChannel(axis) : 0);
					if (loadSequence)
					{
						JoystickUtils::RemoveKeysInRange(pChannel, startTime + time, startTime + time + fVideoFPS);
						float value = (pChannel && pChannel->GetFlipped() ? -fDirs[axis] : fDirs[axis]);
						JoystickUtils::SetKey(pChannel, startTime + time, value);
					}
				} //axis
			}
		}
	}

	if (m_pContext && m_pContext->GetSequence())
		m_pContext->ConvertSequenceToCorrectFrameRate(m_pContext->GetSequence());

	SAFE_DELETE_ARRAY(lstScaleJoystick);
	SAFE_DELETE_ARRAY(fCurrDirX);
	SAFE_DELETE_ARRAY(fCurrDirY);
	SAFE_DELETE_ARRAY(fPreviousDirX);
	SAFE_DELETE_ARRAY(fPreviousDirY);
	SAFE_DELETE_ARRAY(nJoystickSet);

	m_pContext->bSequenceModfied = true;
	m_pContext->SendEvent(EFD_EVENT_SPLINE_CHANGE);
	DisplayCurrentVideoFrame();
}

//////////////////////////////////////////////////////////////////////////
struct LoadGroupFileSoundEntry
{
	LoadGroupFileSoundEntry(const string& filename, float time) : filename(filename), time(time), existingPosition(-1) {}
	string filename;
	float  time;
	int    existingPosition;
};
struct LoadGroupFileSkeletonAnimationEntry
{
	LoadGroupFileSkeletonAnimationEntry(const string& animationName, float time) : animationName(animationName), time(time) {}
	string animationName;
	float  time;
};
struct LoadGroupFileSoundEntryExistingPositionOrderingPredicate
{
	bool operator()(const LoadGroupFileSoundEntry& left, const LoadGroupFileSoundEntry& right) const
	{
		return left.existingPosition > right.existingPosition; // We want to sort the existing positions in *reverse* order.
	}
};
void CFacialEditorDialog::LoadGroupFile(const char* filename)
{
	XmlNodeRef root = XmlHelpers::LoadXmlFromFile(filename);

	if (!root)
	{
		CQuestionDialog::SCritical(QObject::tr(""), QObject::tr("Error loading group file"));
		return;
	}

	std::vector<LoadGroupFileSoundEntry> soundsToLoad;
	std::vector<LoadGroupFileSkeletonAnimationEntry> skeletonAnimationsToLoad;
	std::vector<float> fovKeyTimes;
	std::vector<float> fovKeyValues;
	std::vector<float> cameraPositionKeyTimes;
	std::vector<Vec3> cameraPositionKeyValues;
	std::vector<float> cameraOrientationKeyTimes;
	std::vector<Quat> cameraOrientationKeyValues;
	float length = 1.0f;
	{
#pragma message("TODO: Can't access TrackView directly from here anymore")
		/*// We are going to load the objects using the engine, and then undo our changes to get rid of them
		   // (since we don't really need the objects, just some of the information, but this way we can re-use
		   // existing code and insulate ourselves from format changes).
		   std::vector<CBaseObject*> objectsLoaded;
		   std::vector<CSequenceObject*> sequenceObjects;
		   {
		   // The loading must be done in a separate scope, since the sequence objects are only fully
		   // resolved when the archive is destructed.
		   CObjectArchive ar( GetIEditor()->GetObjectManager(),root,true );

		   XmlNodeRef objectsNode = ar.node;
		   int numObjects = objectsNode->getChildCount();
		   for (int i = 0; i < numObjects; i++)
		   {
		    ar.node = objectsNode->getChild(i);
		    CBaseObject *obj = ar.LoadObject( objectsNode->getChild(i) );
		    objectsLoaded.push_back(obj);
		    if (obj && ::strcmp("SequenceObject", obj->GetTypeName()) == 0)
		      sequenceObjects.push_back(static_cast<CSequenceObject*>(obj));
		   }
		   }

		   // Check whether there was a sequence in the group file.
		   if (sequenceObjects.empty())
		   CQuestionDialog::SCritical(QObject::tr(""),QObject::tr("Group file contains no sequences."));

		   // Select the sequence to use.
		   IAnimSequence* pSequence = 0;
		   if (!sequenceObjects.empty())
		   {
		   // Just use the first sequence.
		   if (sequenceObjects.size() > 1)
		    CQuestionDialog::SWarning(QObject::tr("Warning"),QObject::tr("Group file contains multiple sequences - using the first one."));

		   pSequence = sequenceObjects[0]->GetSequence();
		   Range range = (pSequence ? pSequence->GetTimeRange() : Range(0.0f, 1.0f));
		   length = range.end - range.start;
		   }

		   // Choose the entity from the sequence.
		   IAnimNode* pNode = 0;
		   {
		   std::vector<IAnimNode*> entityNodes;
		   for (int nodeIndex = 0, nodeCount = (pSequence ? pSequence->GetNodeCount() : 0); nodeIndex < nodeCount; ++nodeIndex)
		   {
		    IAnimNode* pAnimNode = (pSequence ? pSequence->GetNode(nodeIndex) : 0);
		    EAnimNodeType type = (pAnimNode ? pAnimNode->GetType() : EAnimNodeType(0));
		    if (type == eAnimNodeType_Entity)
		      entityNodes.push_back(pAnimNode);
		   }

		   {
		    std::vector<string> items;
		    std::vector<int> itemNodeMap;
		    for (int nodeIndex = 0, nodeCount = entityNodes.size(); nodeIndex < nodeCount	; ++nodeIndex)
		    {
		      IAnimNode* pEntityNode = entityNodes[nodeIndex];
		      const char* name = (pEntityNode ? pEntityNode->GetName() : 0);
		      if (name)
		      {
		        items.push_back(name);
		        itemNodeMap.push_back(nodeIndex);
		      }
		    }

		    if (items.empty())
		      CQuestionDialog::SWarning(QObject::tr("Warning"),QObject::tr("Sequence contains no valid entity nodes"));

		    CGenericSelectItemDialog dlg;
		    dlg.SetTitle("Select Entity from Group File");
		    dlg.SetItems(items);
		    if (!items.empty() && dlg.DoModal() == IDOK)
		    {
		      for (int itemIndex = 0, itemCount = items.size(); itemIndex < itemCount; ++itemIndex)
		        pNode = ((items[itemIndex] == dlg.GetSelectedItem()) ? entityNodes[itemNodeMap[itemIndex]] : pNode);
		    }
		   }
		   }

		   // Choose the camera from the sequence.
		   IAnimNode* pCameraNode = 0;
		   {
		   std::vector<IAnimNode*> cameraNodes;
		   for (int nodeIndex = 0, nodeCount = (pSequence ? pSequence->GetNodeCount() : 0); nodeIndex < nodeCount; ++nodeIndex)
		   {
		    IAnimNode* pAnimNode = (pSequence ? pSequence->GetNode(nodeIndex) : 0);
		    EAnimNodeType type = (pAnimNode ? pAnimNode->GetType() : EAnimNodeType(0));
		    if (type == eAnimNodeType_Camera)
		      cameraNodes.push_back(pAnimNode);
		   }

		   {
		    std::vector<string> items;
		    std::vector<int> itemNodeMap;
		    for (int nodeIndex = 0, nodeCount = cameraNodes.size(); nodeIndex < nodeCount	; ++nodeIndex)
		    {
		      IAnimNode* pCameraNode = cameraNodes[nodeIndex];
		      const char* name = (pCameraNode ? pCameraNode->GetName() : 0);
		      if (name)
		      {
		        items.push_back(name);
		        itemNodeMap.push_back(nodeIndex);
		      }
		    }

		    if (items.size() == 1)
		    {
		      pCameraNode = cameraNodes[0];
		    }
		    else if (items.size() > 1)
		    {
		      CGenericSelectItemDialog dlg;
		      dlg.SetTitle("Select Camera from Group File");
		      dlg.SetItems(items);
		      if (!items.empty() && dlg.DoModal() == IDOK)
		      {
		        for (int itemIndex = 0, itemCount = items.size(); itemIndex < itemCount; ++itemIndex)
		          pCameraNode = ((items[itemIndex] == dlg.GetSelectedItem()) ? cameraNodes[itemNodeMap[itemIndex]] : pCameraNode);
		      }
		    }
		   }
		   }

		   if (pNode)
		   {
		   // Load the sounds.
		   {
		    IAnimTrack* pSoundTrack = (pNode ? pNode->GetTrackForParameter(eAnimParamType_Sound) : 0);
		    for (int keyIndex = 0, keyCount = (pSoundTrack ? pSoundTrack->GetNumKeys() : 0); keyIndex < keyCount; ++keyIndex)
		    {
		      const char* filename = 0;
		      float duration;
		      if (pSoundTrack)
		        pSoundTrack->GetKeyInfo(keyIndex, filename, duration);
		      if (filename)
		      {
		        string waveFile = Path::ReplaceExtension(filename, "wav");
		        soundsToLoad.push_back(LoadGroupFileSoundEntry(waveFile.c_str(), pSoundTrack->GetKeyTime(keyIndex)));
		      }
		    }
		   }

		   // Load the animation.
		   {
		    IAnimTrack* pAnimTrack = (pNode ? pNode->GetTrackForParameter(eAnimParamType_Animation) : 0);
		    for (int keyIndex = 0, keyCount = (pAnimTrack ? pAnimTrack->GetNumKeys() : 0); keyIndex < keyCount; ++keyIndex)
		    {
		      const char* anim = 0;
		      float duration;
		      if (pAnimTrack)
		        pAnimTrack->GetKeyInfo(keyIndex, anim, duration);
		      float animationStartTime = pAnimTrack->GetKeyTime(keyIndex);
		      if (anim)
		        skeletonAnimationsToLoad.push_back(LoadGroupFileSkeletonAnimationEntry(anim, animationStartTime));
		    }
		   }
		   }

		   // Set up the fovs.
		   {
		   if (pCameraNode)
		   {
		    IAnimTrack* pFOVTrack = (pCameraNode ? pCameraNode->GetTrackForParameter(eAnimParamType_FOV) : 0);
		    int numFOVKeys = (pFOVTrack ? pFOVTrack->GetNumKeys() : 0);

		    // Loop through all the frames for the sequence.
		    if (numFOVKeys > 0)
		    {
		      int frameCount = int(length * FACIAL_EDITOR_FPS);
		      for (int frameIndex = 0; frameIndex < frameCount; ++frameIndex)
		      {
		        float frameTime = float(frameIndex) / FACIAL_EDITOR_FPS;

		        float fov = 0.0f;
		        if (pFOVTrack)
		        {
		          fov = boost::get<float>(pFOVTrack->GetValue(frameTime));
		        }

		        fovKeyTimes.push_back(frameTime);
		        fovKeyValues.push_back(fov);
		      }
		    }
		   }
		   }

		   // Set up the camera tracking.
		   {
		   if (pCameraNode)
		   {
		    IAnimTrack* pCameraPosTrack = (pCameraNode ? pCameraNode->GetTrackForParameter(eAnimParamType_Position) : 0);
		    IAnimTrack* pEntityPosTrack = (pNode ? pNode->GetTrackForParameter(eAnimParamType_Position) : 0);
		    IAnimTrack* pCameraRotTrack = (pCameraNode ? pCameraNode->GetTrackForParameter(eAnimParamType_Rotation) : 0);
		    IAnimTrack* pEntityRotTrack = (pNode ? pNode->GetTrackForParameter(eAnimParamType_Rotation) : 0);

		    int numCameraPosKeys = (pCameraPosTrack ? pCameraPosTrack->GetNumKeys() : 0);
		    int numCameraRotKeys = (pCameraRotTrack ? pCameraRotTrack->GetNumKeys() : 0);
		    int numEntityPosKeys = (pEntityPosTrack ? pEntityPosTrack->GetNumKeys() : 0);
		    int numEntityRotKeys = (pEntityRotTrack ? pEntityRotTrack->GetNumKeys() : 0);

		    Vec3 cameraPosition = (pCameraNode ? pCameraNode->QueryEntityNodeInterface()->GetPos() : Vec3(ZERO));
		    Quat cameraRotation = (pCameraNode ? pCameraNode->QueryEntityNodeInterface()->GetRotate() : Quat(IDENTITY));
		    Vec3 entityPosition = (pNode ? pNode->QueryEntityNodeInterface()->GetPos() : Vec3(ZERO));
		    Quat entityRotation = (pNode ? pNode->QueryEntityNodeInterface()->GetRotate() : Quat(IDENTITY));

		    // Loop through all the frames for the sequence.
		    int frameCount = int(length * FACIAL_EDITOR_FPS);
		    for (int frameIndex = 0; frameIndex < frameCount; ++frameIndex)
		    {
		      float frameTime = float(frameIndex) / FACIAL_EDITOR_FPS;

		      Vec3 vSceneCameraPos(cameraPosition);
		      if (pCameraPosTrack && numCameraPosKeys > 0)
		      {
		        vSceneCameraPos = boost::get<Vec3>(pCameraPosTrack->GetValue(frameTime));
		      }

		      Vec3 vEntityPos(entityPosition);
		      if (pEntityPosTrack && numEntityPosKeys > 0)
		      {
		        vEntityPos = boost::get<Vec3>(pEntityPosTrack->GetValue(frameTime));
		      }

		      Quat vSceneCameraRot(cameraRotation);
		      if (pCameraRotTrack && numCameraRotKeys > 0)
		      {
		        vSceneCameraRot = boost::get<Quat>(pEntityPosTrack->GetValue(frameTime));
		      }

		      Quat vEntityRot(entityRotation);
		      if (pEntityRotTrack && numEntityRotKeys > 0)
		      {
		        vEntityRot = boost::get<Quat>(pEntityPosTrack->GetValue(frameTime));
		      }

		      QuatT sceneCameraTm(vSceneCameraPos, vSceneCameraRot);
		      QuatT entityTm(vEntityPos, vEntityRot);

		      QuatT relativeCameraTm = entityTm.GetInverted() * sceneCameraTm;

		      Vec3 vRelativeCameraPos = relativeCameraTm.t;
		      cameraPositionKeyTimes.push_back(frameTime);
		      cameraPositionKeyValues.push_back(vRelativeCameraPos);

		      Quat vRelativeCameraRot = relativeCameraTm.q;
		      cameraOrientationKeyTimes.push_back(frameTime);
		      cameraOrientationKeyValues.push_back(vRelativeCameraRot);
		    }
		   }
		   }

		   // Delete all the sequence objects.
		   for (int objectIndex = 0, objectCount = objectsLoaded.size(); objectIndex < objectCount; ++objectIndex)
		   GetIEditor()->GetObjectManager()->DeleteObject(objectsLoaded[objectIndex]);*/
	}

	// Create a mapping between sounds and the text that is associated with them.
	PhonemeExtractionSoundDatabase soundDB;
	CreatePhonemeExtractionSoundDatabase(soundDB);

	CUndo undo("Load Group File");
	if (m_pContext)
		m_pContext->StoreSequenceUndo();

	// Check whether any of the sounds we found in the group file already exist in the sequence - if so,
	// move the existing sound entries rather than create new ones.
	{
		// Make a list of all the sounds currently in the file, so we can update them if they are still in
		// the new file.
		IFacialAnimSequence* pSequence = (m_pContext ? m_pContext->GetSequence() : 0);
		typedef std::multimap<string, int> SoundFileEntryMap;
		SoundFileEntryMap soundFileEntryMap;

		for (int soundEntryIndex = 0, soundEntryCount = pSequence->GetSoundEntryCount(); soundEntryIndex < soundEntryCount; ++soundEntryIndex)
		{
			IFacialAnimSoundEntry* pSoundEntry = pSequence->GetSoundEntry(soundEntryIndex);
			const char* szSoundFile = (pSoundEntry ? pSoundEntry->GetSoundFile() : 0);
			if (szSoundFile)
				soundFileEntryMap.insert(std::make_pair(szSoundFile, soundEntryIndex));
		}

		for (int soundIndex = 0, soundCount = soundsToLoad.size(); soundIndex < soundCount; ++soundIndex)
		{
			string gamePath = PathUtil::MakeGamePath(soundsToLoad[soundIndex].filename);
			SoundFileEntryMap::iterator itExistingSoundEntry = soundFileEntryMap.find(gamePath.c_str());
			if (itExistingSoundEntry != soundFileEntryMap.end())
			{
				// The sound is already in the sequence - remember the current index so we can update it later.
				soundsToLoad[soundIndex].existingPosition = (*itExistingSoundEntry).second;
				soundFileEntryMap.erase(itExistingSoundEntry);
			}
		}

		// Now we sort the sounds to load by their existing positions - *in reverse order*. This is so that
		// when we insert new sound entries we don't screw up existing indices.
		std::sort(soundsToLoad.begin(), soundsToLoad.end(), LoadGroupFileSoundEntryExistingPositionOrderingPredicate());
	}

	// Load all the sounds we found.
	{
		IFacialAnimSequence* pSequence = (m_pContext ? m_pContext->GetSequence() : 0);

		for (int soundIndex = 0, soundCount = soundsToLoad.size(); soundIndex < soundCount; ++soundIndex)
		{
			if (pSequence && soundsToLoad[soundIndex].existingPosition != -1)
			{
				IFacialAnimSoundEntry* pSoundEntry = pSequence->GetSoundEntry(soundsToLoad[soundIndex].existingPosition);
				if (pSoundEntry)
					pSoundEntry->SetStartTime(soundsToLoad[soundIndex].time);
			}
			else if (pSequence)
			{
				// This sound has been added to the trackview - we need to add it to the sound.
				string gamePath = PathUtil::MakeGamePath(soundsToLoad[soundIndex].filename);
				int soundEntryIndex = pSequence->GetSoundEntryCount();
				pSequence->InsertSoundEntry(soundEntryIndex);
				pSequence->GetSoundEntry(soundEntryIndex)->SetSoundFile(gamePath.c_str());
				pSequence->GetSoundEntry(soundEntryIndex)->SetStartTime(soundsToLoad[soundIndex].time);

				// Search the database for text that corresponds with this sound file.
				const char* text = "";
				{
					PhonemeExtractionSoundDatabase::iterator entry = soundDB.find(PathUtil::MakeGamePath(soundsToLoad[soundIndex].filename));
					if (entry != soundDB.end())
						text = (*entry).second.sOriginalActorLine; // TODO verify if this should be "swTranslatedActorLine" instead
				}

				// Perform phoneme extraction.
				const string safeText = MakeSafeText(text);
				m_paneSequence.DoPhonemeExtraction(PathUtil::GamePathToCryPakPath(gamePath.c_str()).c_str(), safeText.c_str(), pSequence, soundEntryIndex);
			}
		}

		// Set the skeletal animations.
		while (pSequence && pSequence->GetSkeletonAnimationEntryCount())
			pSequence->DeleteSkeletonAnimationEntry(0);
		if (skeletonAnimationsToLoad.empty())
			CQuestionDialog::SWarning(QObject::tr("Warning"), QObject::tr("Entity contains no skeletal animations - animate skeleton will not work."));
		for (int animationToLoadIndex = 0, animationToLoadCount = int(skeletonAnimationsToLoad.size()); animationToLoadIndex < animationToLoadCount; ++animationToLoadIndex)
		{
			if (pSequence)
			{
				int skeletonAnimationIndex = pSequence->GetSkeletonAnimationEntryCount();
				pSequence->InsertSkeletonAnimationEntry(animationToLoadIndex);
				IFacialAnimSkeletonAnimationEntry* pSkeletonAnimationEntry = pSequence->GetSkeletonAnimationEntry(skeletonAnimationIndex);
				if (pSkeletonAnimationEntry)
				{
					pSkeletonAnimationEntry->SetName(skeletonAnimationsToLoad[animationToLoadIndex].animationName);
					pSkeletonAnimationEntry->SetStartTime(skeletonAnimationsToLoad[animationToLoadIndex].time);
				}
			}
		}

		// Set up the fovs.
		{
			ISplineInterpolator* pFOVSpline = (pSequence ? pSequence->GetCameraPathFOV() : 0);
			while (pFOVSpline && pFOVSpline->GetKeyCount())
				pFOVSpline->RemoveKey(0);

			// Loop through all the frames for the sequence.
			for (int keyIndex = 0, keyCount = int(min(fovKeyTimes.size(), fovKeyValues.size())); keyIndex < keyCount; ++keyIndex)
			{
				if (pFOVSpline)
					pFOVSpline->InsertKeyFloat(fovKeyTimes[keyIndex], fovKeyValues[keyIndex]);
			}
		}

		// Set up the camera tracking.
		{
			ISplineInterpolator* pPositionSpline = (pSequence ? pSequence->GetCameraPathPosition() : 0);
			while (pPositionSpline && pPositionSpline->GetKeyCount())
				pPositionSpline->RemoveKey(0);

			for (int keyIndex = 0, keyCount = int(min(cameraPositionKeyTimes.size(), cameraPositionKeyValues.size())); keyIndex < keyCount; ++keyIndex)
			{
				if (pPositionSpline)
				{
					const Vec3& key3 = cameraPositionKeyValues[keyIndex];
					float key4[4] = { key3.x, key3.y, key3.z, 0.0f };
					pPositionSpline->InsertKey(cameraPositionKeyTimes[keyIndex], key4);
				}
			}

			ISplineInterpolator* pOrientationSpline = (pSequence ? pSequence->GetCameraPathOrientation() : 0);
			while (pOrientationSpline && pOrientationSpline->GetKeyCount())
				pOrientationSpline->RemoveKey(0);

			for (int keyIndex = 0, keyCount = int(min(cameraOrientationKeyTimes.size(), cameraOrientationKeyValues.size())); keyIndex < keyCount; ++keyIndex)
			{
				if (pOrientationSpline)
					pOrientationSpline->InsertKey(cameraOrientationKeyTimes[keyIndex], (float*)&cameraOrientationKeyValues[keyIndex]);
			}
		}

		// Set the length.
		if (pSequence)
			pSequence->SetTimeRange(Range(0.0f, length));
	}

	m_pContext->bSequenceModfied = true;
	m_pContext->SendEvent(EFD_EVENT_SEQUENCE_CHANGE, 0);
}

//////////////////////////////////////////////////////////////////////////
_smart_ptr<IFacialEffectorsLibrary> CFacialEditorDialog::CreateLibraryOfSelectedEffectors()
{
	return m_paneExpressions ? m_paneExpressions->CreateLibraryOfSelectedEffectors() : nullptr;
}

//////////////////////////////////////////////////////////////////////////
void CFacialEditorDialog::UpdateSkeletonAnimText()
{
	string title;
	SetProjectTitle(title);

	IFacialAnimSequence* pSequence = (m_pContext ? m_pContext->GetSequence() : 0);
	float sequenceTime = (m_pContext ? m_pContext->GetSequenceTime() : 0);
	if (m_pSequenceDock && pSequence)
	{
		int skeletonAnimationToPlayIndex = -1;
		for (int skeletonAnimationIndex = 0, skeletonAnimationCount = (pSequence ? pSequence->GetSkeletonAnimationEntryCount() : 0); skeletonAnimationIndex < skeletonAnimationCount; ++skeletonAnimationIndex)
		{
			IFacialAnimSkeletonAnimationEntry* pEntry = (pSequence ? pSequence->GetSkeletonAnimationEntry(skeletonAnimationIndex) : 0);
			float animationStartTime = (pEntry ? pEntry->GetStartTime() : 0.0f);
			if (animationStartTime <= sequenceTime)
				skeletonAnimationToPlayIndex = skeletonAnimationIndex;
		}

		IFacialAnimSkeletonAnimationEntry* pSkeletonAnimationEntry = (pSequence && skeletonAnimationToPlayIndex >= 0 ? pSequence->GetSkeletonAnimationEntry(skeletonAnimationToPlayIndex) : 0);
		if (skeletonAnimationToPlayIndex >= 0 && pSkeletonAnimationEntry)
		{
			const char* skeletonAnimationName = (pSkeletonAnimationEntry ? pSkeletonAnimationEntry->GetName() : 0);
			if (skeletonAnimationName && *skeletonAnimationName)
			{
				string extra;
				extra.Format(" (Skeleton Animation (%d/%d): %s)", skeletonAnimationToPlayIndex + 1, (pSequence ? pSequence->GetSkeletonAnimationEntryCount() : 0), skeletonAnimationName);
				title += extra;
			}
		}
		else
		{
			string extra;
			extra.Format(" (%d Skeleton Animations)", (pSequence ? pSequence->GetSkeletonAnimationEntryCount() : 0));
			title += extra;
		}

		m_pSequenceDock->setWindowTitle(QString::fromUtf8(title.c_str()));
	}
}

//////////////////////////////////////////////////////////////////////////
void CFacialEditorDialog::closeEvent(QCloseEvent* pEvent)
{
	if (m_pContext->bLibraryModfied)
	{
		auto res = CQuestionDialog::SQuestion(QObject::tr(""), QObject::tr("Facial Expression library was modified.\r\nDo you want to save your changes?"), QDialogButtonBox::StandardButton::Yes | QDialogButtonBox::StandardButton::No | QDialogButtonBox::StandardButton::Cancel);
		if (res == QDialogButtonBox::StandardButton::Cancel)
		{
			pEvent->ignore();
			return;
		}
		else if (res == QDialogButtonBox::StandardButton::Yes)
		{
			SaveCurrentLibrary();
		}
	}
	if (!CloseCurrentSequence())
	{
		pEvent->ignore();
		return;
	}
	SaveSettings();
	pEvent->accept();
}

//////////////////////////////////////////////////////////////////////////
void CFacialEditorDialog::OnFacialEdEvent(EFacialEdEvent event, IFacialEffector* pEffector, int nChannelCount, IFacialAnimChannel** ppChannels)
{
	switch (event)
	{
	case EFD_EVENT_SPLINE_CHANGE:
	case EFD_EVENT_SPLINE_CHANGE_CURRENT:
	case EFD_EVENT_REDRAW_PREVIEW:
		if (m_panePreview)
		{
			m_panePreview->RedrawPreview();
		}
		break;
	case EFD_EVENT_SELECT_EFFECTOR:
		{
			QString title;
			if (m_pContext->pSelectedEffector)
				title = tr("Preview (Expression: %1)").arg(QString::fromUtf8(m_pContext->pSelectedEffector->GetName()));
			else
				title = tr("Preview");
			if (m_pPreviewDock)
				m_pPreviewDock->setWindowTitle(title);
		}
		break;
	case EFD_EVENT_SLIDERS_CHANGE:
		if (m_pPreviewDock)
			m_pPreviewDock->setWindowTitle(tr("Preview (Sliders)"));
		break;
	case EFD_EVENT_LIBRARY_CHANGE:
		{
			QString title = tr("Expressions Explorer");
			if (m_pExpressionsDock && m_pContext && m_pContext->pLibrary)
			{
				title += QStringLiteral(" - ") + QString::fromUtf8(m_pContext->pLibrary->GetName());
				m_pExpressionsDock->setWindowTitle(title);
			}
		}
		break;
	case EFD_EVENT_SKELETON_ANIMATION_CHANGE:
	case EFD_EVENT_SEQUENCE_CHANGE:
	case EFD_EVENT_SEQUENCE_UNDO:
		{
			UpdateSkeletonAnimText();
		}
		break;
	case EFD_EVENT_JOYSTICK_SET_CHANGED:
		{
			QString title = tr("Joysticks");
			if (m_pJoysticksDock && m_pContext && m_pContext->GetJoystickSet())
			{
				if (strlen(m_pContext->GetJoystickSet()->GetName()) > 0)
					title += QStringLiteral(" - ") + QString::fromUtf8(m_pContext->GetJoystickSet()->GetName());
				else
					title += tr(" - New");
				m_pJoysticksDock->setWindowTitle(title);
			}
		}
		break;
	case EFD_EVENT_START_EDITTING_JOYSTICKS:
		{
			m_panePreview->GetViewport()->SetPaused(true);
		}
		break;
	case EFD_EVENT_STOP_EDITTING_JOYSTICKS:
		{
			m_panePreview->GetViewport()->SetPaused(false);
		}
		break;
	case EFD_EVENT_SEQUENCE_TIME:
		{
			UpdateSkeletonAnimText();
			DisplayCurrentVideoFrame();
		}
		break;
	case EFD_EVENT_ANIMATE_CAMERA_CHANGED:
		{
			m_panePreview->SetAnimateCamera(m_pContext ? m_pContext->GetAnimateCamera() : false);
		}
		break;
	}
}

//////////////////////////////////////////////////////////////////////////
void CFacialEditorDialog::SetContext(CFacialEdContext* pContext)
{
	m_pContext = pContext;

	if (m_paneSliders)
		m_paneSliders->SetContext(m_pContext);
	if (m_panePreview)
		m_panePreview->SetContext(m_pContext);
	if (m_paneExpressions)
		m_paneExpressions->SetContext(m_pContext);
	m_paneSequence.SetContext(m_pContext);
	if (m_paneJoysticks)
		m_paneJoysticks->SetContext(m_pContext);
	if (m_panePreviewOptions)
		m_panePreviewOptions->SetContext(m_pContext);
	if (m_paneVideoFrame)
		m_paneVideoFrame->SetContext(m_pContext);

	m_pContext->RegisterListener(this);
}

//////////////////////////////////////////////////////////////////////////
bool CFacialEditorDialog::SaveCurrentProject(bool bSaveAs)
{
	SaveCurrentLibrary();
	SaveCurrentSequence(false);
	SaveCurrentJoysticks(false);

	if (!m_pContext->projectFile.empty() && !bSaveAs)
	{
		return m_pContext->SaveProject(m_pContext->projectFile);
	}
	else
	{
		// Select filename
		string filename;
		if (SelectSaveFile(this, FACEED_PROJECT_FILTER, FACEED_PROJECT_EXT, PathUtil::GetPathWithoutFilename(m_pContext->projectFile), filename))
		{
			filename = PathUtil::ToUnixPath(filename.c_str()).c_str();
			return m_pContext->SaveProject(filename.c_str());
		}
	}

	return false;
}

//////////////////////////////////////////////////////////////////////////
bool CFacialEditorDialog::SaveCurrentLibrary(bool bSaveAs)
{

	if (!m_pContext->pLibrary)
		return true;

	if (m_pContext->bLibraryModfied || bSaveAs)
	{
		if (strlen(m_pContext->pLibrary->GetName()) > 0 && !bSaveAs)
		{
			return m_pContext->SaveLibrary(m_pContext->pLibrary->GetName());
		}
		else
		{
			// Select filename
			string filename;
			if (SelectSaveFile(this, FACEED_LIBRARY_FILTER, FACEED_LIBRARY_EXT, PathUtil::GetPathWithoutFilename(m_pContext->pLibrary->GetName()), filename))
			{
				filename = PathUtil::MakeGamePath(filename.c_str()).c_str();
				return m_pContext->SaveLibrary(filename.c_str());
			}
		}
	}
	else
		return true;

	return false;
}

//////////////////////////////////////////////////////////////////////////
void CFacialEditorDialog::MakeNewProject()
{
	if (m_pContext)
		delete m_pContext;

	//////////////////////////////////////////////////////////////////////////
	m_pContext = new CFacialEdContext();
	m_pContext->NewLibrary();
}

//////////////////////////////////////////////////////////////////////////
void CFacialEditorDialog::OnProjectNew()
{
	string filename;
	if (SelectSaveFile(this, FACEED_PROJECT_FILTER, FACEED_PROJECT_EXT, string(), filename))
	{
		MakeNewProject();
		m_pContext->projectFile = PathUtil::ToUnixPath(filename.c_str()).c_str();
		m_pContext->bProjectModfied = true;
		SaveCurrentProject();
		SetContext(m_pContext);   // Reload context.
	}
}

//////////////////////////////////////////////////////////////////////////
void CFacialEditorDialog::OnProjectOpen()
{
	if (m_pContext->bProjectModfied)
	{
		// As to save old project.
		auto res = CQuestionDialog::SQuestion(QObject::tr(""), QObject::tr("Save Current Project?"), QDialogButtonBox::StandardButton::Yes | QDialogButtonBox::StandardButton::Cancel);
		if (res == QDialogButtonBox::StandardButton::Cancel)
		{
			return;
		}
		else if (res == QDialogButtonBox::StandardButton::Yes && !SaveCurrentProject())
		{
			return;
		}
	}

	string filename;
	if (SelectOpenFile(this, FACEED_PROJECT_FILTER, string(), filename))
	{
		m_pContext->LoadProject(filename.c_str());
		SetContext(m_pContext);   // Reload context.
		m_lastProject = filename;
		string tmpTitle;
		SetProjectTitle(tmpTitle);
	}
}

//////////////////////////////////////////////////////////////////////////
void CFacialEditorDialog::OnProjectSave()
{
	SaveCurrentProject();
}

//////////////////////////////////////////////////////////////////////////
void CFacialEditorDialog::OnProjectSaveAs()
{
	SaveCurrentProject(true);
}

//////////////////////////////////////////////////////////////////////////
void CFacialEditorDialog::OnLibraryNew()
{

	string filename;
	if (SelectSaveFile(this, FACEED_LIBRARY_FILTER, FACEED_LIBRARY_EXT, string(), filename))
	{
		m_pContext->NewLibrary();
		m_pContext->pLibrary->SetName(PathUtil::MakeGamePath(filename.c_str()).c_str());
		m_pContext->bLibraryModfied = true;
		SaveCurrentLibrary();
		SetContext(m_pContext);   // Reload context.
	}
}

//////////////////////////////////////////////////////////////////////////
void CFacialEditorDialog::OnLibraryOpen()
{
	if (m_pContext->bLibraryModfied)
	{
		// As to save old project.
		auto res = CQuestionDialog::SQuestion(QObject::tr(""), QObject::tr("Save Current Expressions Library?"), QDialogButtonBox::StandardButton::Yes | QDialogButtonBox::StandardButton::Cancel);
		if (res == QDialogButtonBox::StandardButton::Cancel)
		{
			return;
		}
		else if (res == QDialogButtonBox::StandardButton::Yes && !SaveCurrentLibrary())
		{
			return;
		}
	}

	string dir;
	string filename;
	if (SelectOpenFile(this, FACEED_LIBRARY_FILTER, dir, filename))
	{
		m_pContext->LoadLibrary(filename.c_str());
		SetContext(m_pContext);   // Reload context.
	}
}

//////////////////////////////////////////////////////////////////////////
void CFacialEditorDialog::OnLibrarySave()
{
	SaveCurrentLibrary();
}

//////////////////////////////////////////////////////////////////////////
void CFacialEditorDialog::OnLibrarySaveAs()
{
	SaveCurrentLibrary(true);
}

//////////////////////////////////////////////////////////////////////////
void CFacialEditorDialog::OnLibraryExport()
{

	string filename;
	if (SelectSaveFile(this, FACEED_LIBRARY_FILTER, FACEED_LIBRARY_EXT, PathUtil::GetPathWithoutFilename(m_pContext->pLibrary->GetName()), filename))
	{
		filename = PathUtil::MakeGamePath(filename.c_str());
		_smart_ptr<IFacialEffectorsLibrary> pLibToExport = CreateLibraryOfSelectedEffectors();
		m_pContext->SaveLibrary(filename.c_str(), pLibToExport);
	}
}

//////////////////////////////////////////////////////////////////////////
void CFacialEditorDialog::OnLibraryImport()
{

	string dir;
	if (m_pContext->pLibrary)
	{
		dir = PathUtil::GetPathWithoutFilename(m_pContext->pLibrary->GetName());
	}

	string filename;
	if (SelectOpenFile(this, FACEED_LIBRARY_FILTER, dir, filename))
	{
		m_pContext->ImportLibrary(filename.c_str(), nullptr);
		SetContext(m_pContext);   // Reload context.
	}
}

//////////////////////////////////////////////////////////////////////////
void CFacialEditorDialog::OnLibraryBatchUpdateLibraries()
{

	if (!CloseCurrentLibrary())
		return;

	std::vector<string> files;
	if (SelectOpenFiles(this, FACEED_LIBRARY_FILTER, string(), files))
	{
		_smart_ptr<IFacialEffectorsLibrary> pLibraryToExport = m_paneExpressions
			? m_paneExpressions->CreateLibraryOfSelectedEffectors()
			: nullptr;

		m_pContext->SupressFacialEvents(true);
		CWaitProgress progress("", true);

		int numFiles = (int)files.size();
		for (int nFile = 0; nFile < numFiles; nFile++)
		{
			string fxlFile = PathUtil::AbsolutePathToCryPakPath(files[nFile].c_str());

			DWORD fxlFileAttr = GetFileAttributes(fxlFile.c_str());

			if (fxlFileAttr == INVALID_FILE_ATTRIBUTES)
			{
				// Make new sequence.
				continue;
			}
			else
			{
				// fxl file exist.
				if (fxlFileAttr & FILE_ATTRIBUTE_READONLY)
				{
					// Skip read only .fxl files.
					// They need to be checked out from source control first.
					CryLogAlways("Skipping conversion, file %s is read-only", fxlFile.c_str());
					continue;
				}
			}
			// Open existing one.
			if (!m_pContext->LoadLibrary(fxlFile.c_str()))
			{
				CryLogAlways("Skipping conversion, failed to load facial expression from %s", fxlFile.c_str());
				continue;
			}
			IFacialEffectorsLibrary* pLibrary = m_pContext->GetLibrary();
			if (!pLibrary)
				continue;

			progress.SetText(fxlFile.c_str());
			if (!progress.Step((nFile * 100) / numFiles))
				break;

			m_pContext->ImportLibrary(pLibraryToExport, nullptr);

			{
				m_pContext->bLibraryModfied = true;
				m_pContext->SaveLibrary(PathUtil::MakeGamePath(fxlFile.c_str()).c_str());
			}
		}
		m_pContext->SupressFacialEvents(false);
	}

	// Reload previous sequence.
	m_pContext->LoadLibrary(m_lastLibrary.c_str());
	SetContext(m_pContext);   // Reload context.
}

//////////////////////////////////////////////////////////////////////////
void CFacialEditorDialog::OnLoadCharacter()
{
	if (m_pContext->bLibraryModfied)
	{
		// As to save old project.
		auto res = CQuestionDialog::SQuestion(QObject::tr(""), QObject::tr("Save Current Expressions Library?"), QDialogButtonBox::StandardButton::Yes | QDialogButtonBox::StandardButton::Cancel);
		if (res == QDialogButtonBox::StandardButton::Cancel)
		{
			return;
		}
		else if (res == QDialogButtonBox::StandardButton::Yes && !SaveCurrentLibrary())
		{
			return;
		}
	}

	string dir;
	string filename;
	string filter;
	filter = FACEED_CHARACTER_FILES_FILTER;

	if (SelectOpenFile(this, filter.c_str(), dir, filename))
	{
		m_pContext->LoadCharacter(filename.c_str());
		SetContext(m_pContext);   // Reload context.
		m_lastCharacter = filename;
	}
}

//////////////////////////////////////////////////////////////////////////
void CFacialEditorDialog::OnSequenceNew()
{
	if (!CloseCurrentSequence())
		return;
	string filename;
	if (SelectSaveFile(this, FACEED_SEQUENCE_FILTER, FACEED_SEQUENCE_EXT, string(), filename))
	{
		m_pContext->NewSequence();
		m_pContext->bSequenceModfied = true;
		m_pContext->SaveSequence(PathUtil::MakeGamePath(filename.c_str()).c_str());
		m_pContext->SendEvent(EFD_EVENT_SEQUENCE_CHANGE);
		m_lastCharacter = filename;
	}
}

//////////////////////////////////////////////////////////////////////////
void CFacialEditorDialog::OnSequenceOpen()
{
	if (!CloseCurrentSequence())
		return;
	if (!CloseCurrentJoysticks())
		return;

	string dir;// = Path::GetPath(m_lastSequence);
	string filename;
	if (SelectOpenFile(this, FACEED_SEQUENCE_FILTER, dir, filename))
	{
		m_pContext->LoadSequence(filename.c_str());
	}

	IFacialAnimSequence* pSequence = (m_pContext ? m_pContext->GetSequence() : 0);
	const char* joystickFileName = (pSequence ? pSequence->GetJoystickFile() : 0);
	if (m_pContext && joystickFileName && joystickFileName[0])
		m_pContext->LoadJoystickSet(joystickFileName);
}

//////////////////////////////////////////////////////////////////////////
bool CFacialEditorDialog::SaveCurrentSequence(bool bSaveAs)
{
	if (!m_pContext->GetSequence())
		return true;

	bool bResult = false;

	if (strlen(m_pContext->GetSequence()->GetName()) > 0 && !bSaveAs)
	{
		bResult = m_pContext->SaveSequence(m_pContext->GetSequence()->GetName());
		m_pContext->SendEvent(EFD_EVENT_SEQUENCE_CHANGE);
	}
	else
	{
		// Select filename
		string filename;
		if (SelectSaveFile(this, FACEED_SEQUENCE_FILTER, FACEED_SEQUENCE_EXT, PathUtil::GetPathWithoutFilename(m_pContext->GetSequence()->GetName()), filename))
		{
			filename = PathUtil::MakeGamePath(filename.c_str()).c_str();
			bResult = m_pContext->SaveSequence(filename.c_str());
			m_pContext->SendEvent(EFD_EVENT_SEQUENCE_CHANGE);
		}
	}

	return bResult;
}

//////////////////////////////////////////////////////////////////////////
bool CFacialEditorDialog::SaveCurrentJoysticks(bool bSaveAs)
{
	if (!m_pContext->GetJoystickSet())
		return true;

	bool bResult = false;

	if (m_pContext->bJoysticksModfied || bSaveAs)
	{
		if (strlen(m_pContext->GetJoystickSet()->GetName()) > 0 && !bSaveAs)
		{
			bResult = m_pContext->SaveJoystickSet(m_pContext->GetJoystickSet()->GetName());
			m_pContext->SendEvent(EFD_EVENT_JOYSTICK_SET_CHANGED);
		}
		else
		{
			// Select filename
			string filename;
			if (SelectSaveFile(this, FACEED_JOYSTICK_FILTER, FACEED_JOYSTICK_EXT, PathUtil::GetPathWithoutFilename(m_pContext->GetJoystickSet()->GetName()), filename))
			{
				filename = PathUtil::MakeGamePath(filename.c_str()).c_str();
				bResult = m_pContext->SaveJoystickSet(filename.c_str());
				m_pContext->SendEvent(EFD_EVENT_JOYSTICK_SET_CHANGED);
			}
		}
	}

	return bResult;
}

//////////////////////////////////////////////////////////////////////////
void CFacialEditorDialog::OnSequenceSave()
{
	auto res = CQuestionDialog::SQuestion(QObject::tr(""), QObject::tr("Save Current Expressions Library?"), QDialogButtonBox::StandardButton::Yes | QDialogButtonBox::StandardButton::Cancel);
	if (res == QDialogButtonBox::StandardButton::Yes)
	{
		SaveCurrentSequence();
	}
}

//////////////////////////////////////////////////////////////////////////
void CFacialEditorDialog::OnSequenceSaveAs()
{
	SaveCurrentSequence(true);
}

//////////////////////////////////////////////////////////////////////////
void CFacialEditorDialog::OnSequenceLoadSound()
{

	string filename;
	if (SelectOpenFile(this, "Wav Files (*.wav)|*.wav", string(), filename))
	{
		filename = PathUtil::MakeGamePath(filename.c_str()).c_str();
		m_paneSequence.LoadSequenceSound(filename.c_str());
	}
}

//////////////////////////////////////////////////////////////////////////
void CFacialEditorDialog::OnSequenceLoadSkeletonAnimation()
{
	ICharacterInstance* pCharacter = (m_pContext ? m_pContext->pCharacter : 0);
	IFacialAnimSequence* pSequence = (m_pContext ? m_pContext->GetSequence() : 0);
	if (pCharacter && pSequence)
	{
		CSelectAnimationDialog dlg(this);
		dlg.SetCharacterInstance(pCharacter);
		IFacialAnimSkeletonAnimationEntry* pEntry = (pSequence && pSequence->GetSkeletonAnimationEntryCount() ? pSequence->GetSkeletonAnimationEntry(0) : 0);
		const char* currentSkeletonAnimation = (pEntry ? pEntry->GetName() : 0);
		if (currentSkeletonAnimation && *currentSkeletonAnimation)
			dlg.PreSelectItem(currentSkeletonAnimation);
		if (QDialog::Accepted == dlg.DoModal())
		{
			if (m_pContext)
				m_pContext->SetSkeletonAnimation(dlg.GetSelectedItem(), m_pContext->GetSequenceTime());
		}
	}
}

//////////////////////////////////////////////////////////////////////////
void CFacialEditorDialog::OnSequenceLipSync()
{
	IFacialAnimSequence* pSequence = (m_pContext ? m_pContext->GetSequence() : 0);
	for (int soundEntryIndex = 0, soundEntryCount = (pSequence ? pSequence->GetSoundEntryCount() : 0); soundEntryIndex < soundEntryCount; ++soundEntryIndex)
		m_paneSequence.LipSync(soundEntryIndex);
}

//////////////////////////////////////////////////////////////////////////
void CFacialEditorDialog::OnSequenceExportSelectedExpressions()
{
	string filename;
	if (SelectSaveFile(this, FACEED_SEQUENCE_FILTER, FACEED_SEQUENCE_EXT, PathUtil::GetPathWithoutFilename(m_pContext->GetSequence()->GetName()), filename))
	{
		filename = PathUtil::MakeGamePath(filename.c_str()).c_str();
		_smart_ptr<IFacialAnimSequence> pSequenceToExport = m_paneSequence.CreateSequenceWithSelectedExpressions();
		m_pContext->SaveSequence(filename.c_str(), pSequenceToExport);
	}
}

//////////////////////////////////////////////////////////////////////////
void CFacialEditorDialog::OnSequenceImportExpressions()
{
	string dir;
	if (m_pContext->pLibrary)
	{
		dir = PathUtil::GetPathWithoutFilename(m_pContext->pLibrary->GetName());
	}

	string filename;
	if (SelectOpenFile(this, FACEED_SEQUENCE_FILTER, dir, filename))
	{
		m_pContext->ImportSequence(filename.c_str(), nullptr);
		SetContext(m_pContext);   // Reload context.
	}
}

//////////////////////////////////////////////////////////////////////////
void CFacialEditorDialog::OnSequenceBatchUpdateSequences()
{
	if (!CloseCurrentSequence())
		return;

	std::vector<string> files;
	if (SelectOpenFiles(this, "Facial Sequence Files (*.fsq)|*.fsq", string(), files))
	{
		_smart_ptr<IFacialAnimSequence> pSequenceToExport = m_paneSequence.CreateSequenceWithSelectedExpressions();

		m_pContext->SupressFacialEvents(true);
		CWaitProgress progress("", true);

		int numFiles = (int)files.size();
		for (int nFile = 0; nFile < numFiles; nFile++)
		{
			string fsqFile = PathUtil::AbsolutePathToCryPakPath(files[nFile].c_str());

			DWORD fsqFileAttr = GetFileAttributes(fsqFile.c_str());

			if (fsqFileAttr == INVALID_FILE_ATTRIBUTES)
			{
				// Make new sequence.
				continue;
			}
			else
			{
				// fsq file exist.
				if (fsqFileAttr & FILE_ATTRIBUTE_READONLY)
				{
					// Skip read only .fsq files.
					// They need to be checked out from source control first.
					CryLogAlways("Skipping conversion, file %s is read-only", fsqFile.c_str());
					continue;
				}
			}
			// Open existing one.
			if (!m_pContext->LoadSequence(fsqFile.c_str()))
			{
				CryLogAlways("Skipping conversion, failed to load facial expression from %s", fsqFile.c_str());
				continue;
			}
			IFacialAnimSequence* pSequence = m_pContext->GetSequence();
			if (!pSequence)
				continue;

			progress.SetText(fsqFile.c_str());
			if (!progress.Step((nFile * 100) / numFiles))
				break;

			m_pContext->ImportSequence(pSequenceToExport, nullptr);

			{
				m_pContext->bSequenceModfied = true;
				m_pContext->SaveSequence(PathUtil::MakeGamePath(fsqFile.c_str()).c_str());
			}
		}
		m_pContext->SupressFacialEvents(false);
	}
	// Reload previous sequence.
	m_pContext->LoadSequence(m_lastSequence.c_str());
	SetContext(m_pContext);   // Reload context.
}

//////////////////////////////////////////////////////////////////////////
void CFacialEditorDialog::OnSequenceLoadC3DFile()
{
	string filename;
	if (SelectOpenFile(this, "C3D Files (*.c3d)|*.c3d", string(), filename))
		LoadC3DFile(filename.c_str());
}

//////////////////////////////////////////////////////////////////////////
void CFacialEditorDialog::OnSequenceLoadVideoExtractedSequence()
{

	string filename;
	if (SelectOpenFile(this, "Video Extracted Sequence Files (*.txt)|*.txt", string(), filename))
		MergeVideoExtractedSequence(filename.c_str(), (m_pContext ? m_pContext->GetSequenceTime() : 0.0f), true);
}

//////////////////////////////////////////////////////////////////////////
void CFacialEditorDialog::OnSequenceLoadVideoIgnoreSequence()
{

	string filename;
	if (SelectOpenFile(this, "Video Extracted Sequence Files (*.txt)|*.txt", string(), filename))
		MergeVideoExtractedSequence(filename.c_str(), (m_pContext ? m_pContext->GetSequenceTime() : 0.0f), false);
}

//////////////////////////////////////////////////////////////////////////
void CFacialEditorDialog::OnSeqenceLoadGroupFile()
{

	string filename;
	if (SelectOpenFile(this, "Group File (*.grp)|*.grp", string(), filename))
		LoadGroupFile(filename.c_str());
}

//////////////////////////////////////////////////////////////////////////
void CFacialEditorDialog::OnSequenceImportFBX()
{
	string filename;
	string filter;
	filter = "FBX File (*.fbx)|*.fbx";
	filter += "|";
	filter += "DAE File (*.dae)|*.dae";

	if (SelectOpenFile(this, filter.c_str(), string(), filename))
		LoadFBXToSequence(filename.c_str());
}

//////////////////////////////////////////////////////////////////////////
void CFacialEditorDialog::OnJoysticksNew()
{

	if (!CloseCurrentJoysticks())
		return;
	string filename;
	if (SelectSaveFile(this, FACEED_JOYSTICK_FILTER, FACEED_JOYSTICK_EXT, string(), filename))
	{
		m_pContext->NewJoystickSet();
		m_pContext->bJoysticksModfied = true;
		m_pContext->SaveJoystickSet(PathUtil::MakeGamePath(filename.c_str()).c_str());
		m_pContext->SendEvent(EFD_EVENT_JOYSTICK_SET_CHANGED);
	}
}

//////////////////////////////////////////////////////////////////////////
void CFacialEditorDialog::OnJoysticksOpen()
{

	string lastJoysticks;
	if (m_pContext->GetJoystickSet())
		lastJoysticks = m_pContext->GetJoystickSet()->GetName();

	if (!CloseCurrentJoysticks())
		return;

	string dir;
	string filename;
	if (SelectOpenFile(this, FACEED_JOYSTICK_FILTER, dir, filename))
		m_pContext->LoadJoystickSet(filename.c_str());
}

//////////////////////////////////////////////////////////////////////////
void CFacialEditorDialog::OnJoysticksSave()
{
	SaveCurrentJoysticks();
}

//////////////////////////////////////////////////////////////////////////
void CFacialEditorDialog::OnJoysticksSaveAs()
{
	SaveCurrentJoysticks(true);
}

//////////////////////////////////////////////////////////////////////////
void CFacialEditorDialog::OnCreateExpressionFromCurrentPositions()
{
	IFacialEffector* parentEffector = (m_pContext ? m_pContext->pSelectedEffector : 0);
	IFacialEffectorsLibrary* library = (m_pContext ? m_pContext->GetLibrary() : 0);
	if (!parentEffector)
		parentEffector = (library ? library->GetRoot() : 0);

	string sName;
	QStringDialog dlg("Expression Name");
	if (parentEffector && dlg.exec() == QDialog::Accepted)
		sName = dlg.GetString();

	IFacialEffector* effector = 0;
	if (!sName.empty())
	{
		IFacialEffector* existingEffector = m_pContext->pLibrary->Find(sName);
		if (existingEffector)
		{
			string str;
			str.Format("Facial Expression with name %s already exist\r\nDo you want to use the existing one?", sName.c_str());

			if (QDialogButtonBox::StandardButton::Yes == CQuestionDialog::SQuestion(QObject::tr(""), QString::fromUtf8(str.c_str())))
			{
				effector = existingEffector;
			}
		}
		else
		{
			effector = m_pContext->pLibrary->CreateEffector(EFE_TYPE_EXPRESSION, sName);
			if (!effector)
				CryWarning(VALIDATOR_MODULE_EDITOR, VALIDATOR_WARNING, "Creation of Effector %s Failed", sName);
		}
	}

	// Create sub-effectors for each of the channels.
	float currentTime = (m_pContext ? m_pContext->GetSequenceTime() : 0.0f);
	IFacialAnimSequence* sequence = (m_pContext ? m_pContext->GetSequence() : 0);
	for (int channelIndex = 0; sequence && channelIndex < sequence->GetChannelCount(); ++channelIndex)
	{
		IFacialAnimChannel* channel = (sequence ? sequence->GetChannel(channelIndex) : 0);
		ISplineInterpolator* spline = (channel ? channel->GetLastInterpolator() : 0);
		float currentValue = 0.0f;
		if (spline)
			spline->InterpolateFloat(currentTime, currentValue);
		IFacialEffector* channelEffector = (library && channel ? library->Find(channel->GetEffectorName()) : 0);
		IFacialEffCtrl* subCtrl = 0;
		if (effector && channelEffector && fabsf(currentValue) > 0.01f)
			subCtrl = effector->AddSubEffector(channelEffector);
		if (subCtrl)
			subCtrl->SetConstantWeight(currentValue);
	}

	bool effectorAdded = false;
	if (parentEffector && effector)
	{
		parentEffector->AddSubEffector(effector);
		effectorAdded = true;
	}

	if (effectorAdded)
	{
		m_pContext->SendEvent(EFD_EVENT_ADD, effector);
		m_pContext->SetModified(effector);
	}
}

//////////////////////////////////////////////////////////////////////////
void CFacialEditorDialog::OnBatchProcess_PhonemeExtraction()
{

	if (!CloseCurrentSequence())
		return;

	// Ask the user whether he wants to use localization data to provide the text for phoneme extraction.
	bool getTextFromLocalizationData = false;

	if (QDialogButtonBox::StandardButton::Yes == CQuestionDialog::SQuestion(QObject::tr(""), QObject::tr("Do you want to search localization data for the text associated with each *.wav file?")))
	{
		getTextFromLocalizationData = true;
	}

	PhonemeExtractionSoundDatabase soundDB;
	if (getTextFromLocalizationData)
		CreatePhonemeExtractionSoundDatabase(soundDB);

	string fullPath;
	if (SelectOpenFile(this, "Wav Files (*.wav)|*.wav", string(), fullPath))
	{
		m_pContext->SupressFacialEvents(true);
		CWaitProgress progress("Scanning Directory...", true);

		string searchPath = PathUtil::GetPathWithoutFilename(fullPath);
		std::vector<string> files;
		QDirIterator fileIt(QString::fromUtf8(searchPath.c_str()), QStringList() << QStringLiteral("*.wav"), QDir::Files, QDirIterator::Subdirectories);
		while (fileIt.hasNext())
			files.emplace_back(fileIt.next().toUtf8().constData());
		int numFiles = (int)files.size();
		for (int i = 0; i < numFiles; i++)
		{
			string wavFile = files[i];
			string fsqFile = PathUtil::ReplaceExtension(wavFile.c_str(), "fsq");

			DWORD fsqFileAttr = GetFileAttributes(fsqFile.c_str());

			if (fsqFileAttr == INVALID_FILE_ATTRIBUTES)
			{
				// Make new sequence.
				m_pContext->NewSequence();
			}
			else
			{
				// fsq file exist.
				if (fsqFileAttr & FILE_ATTRIBUTE_READONLY)
				{
					// Skip read only .fsq files.
					// They need to be checked out from source control first.
					continue;
				}

				// Open existing one.
				m_pContext->LoadSequence(fsqFile.c_str());
			}
			m_pContext->bSequenceModfied = false;
			IFacialAnimSequence* pSequence = m_pContext->GetSequence();
			if (!pSequence)
				continue;

			progress.SetText(PathUtil::GetFile(wavFile.c_str()));
			if (!progress.Step((i * 100) / numFiles))
				break;

			int soundEntryIndex = pSequence->GetSoundEntryCount();
			pSequence->InsertSoundEntry(soundEntryIndex);
			pSequence->GetSoundEntry(soundEntryIndex)->SetSoundFile(PathUtil::MakeGamePath(wavFile.c_str()));
			pSequence->SetFlags(pSequence->GetFlags() | IFacialAnimSequence::FLAG_RANGE_FROM_SOUND);

			// Search the database for text that corresponds with this sound file.
			const char* text = "";
			{
				PhonemeExtractionSoundDatabase::iterator entry = soundDB.find(PathUtil::AbsolutePathToGamePath(wavFile.c_str()));
				if (entry != soundDB.end())
					text = (*entry).second.sOriginalActorLine; // TODO verify if this should be "swTranslatedActorLine" instead
			}

			const string safeText = MakeSafeText(text);
			if (m_paneSequence.DoPhonemeExtraction(PathUtil::MakeGamePath(wavFile.c_str()).c_str(), safeText.c_str(), pSequence, soundEntryIndex))
			{
				m_pContext->bSequenceModfied = true;
				m_pContext->SaveSequence(PathUtil::MakeGamePath(fsqFile.c_str()).c_str());
			}
		}
		m_pContext->SupressFacialEvents(false);
	}
	// Reload previous sequence.
	m_pContext->LoadSequence(m_lastSequence.c_str());
}

//////////////////////////////////////////////////////////////////////////
void CFacialEditorDialog::CreatePhonemeExtractionSoundDatabase(PhonemeExtractionSoundDatabase& db)
{
	// Create an unsorted vector of all the entries.
	PhonemeExtractionSoundDatabase::container_type entries;

	// Loop through the localized strings, adding them to the map.
	ISystem* system = GetISystem();
	ILocalizationManager* localization = (system ? system->GetLocalizationManager() : 0);
	int stringCount = (localization ? localization->GetLocalizedStringCount() : 0);
	entries.reserve(stringCount);
	for (int stringIndex = 0; stringIndex < stringCount; ++stringIndex)
	{
		SLocalizedInfoEditor info;
		bool success = true;

		if (localization)
			success = success && localization->GetLocalizedInfoByIndex(stringIndex, info);

		if (success && info.sUtf8TranslatedActorLine && info.sOriginalActorLine)
		{
			PhonemeExtractionSoundEntry entry = { info.sOriginalActorLine, info.sUtf8TranslatedActorLine };
			string waveFile = string(PathUtil::GetAudioLocalizationFolder().c_str()) + info.sKey + ".wav";
			entries.emplace_back(waveFile.c_str(), entry);
		}
	}

	// Swap the items into the map, and sort them for O(log(n)) access.
	db.SwapElementsWithVector(entries);
}

//////////////////////////////////////////////////////////////////////////
string CFacialEditorDialog::MakeSafeText(const string& text)
{
	// Allocate space for the wchar string.
	std::vector<wchar_t> bufferVector;
	bufferVector.resize(text.size() + 1);
	wchar_t* buffer = &bufferVector[0];
	std::vector<char> outputBufferVector;
	int outputBufferLength = text.size() * 3 + 1;
	outputBufferVector.resize(outputBufferLength);
	char* outputBuffer = &outputBufferVector[0];

	// Interpret any escape sequences in the text.
	MultiByteToWideChar(CP_UTF8, 0, text.c_str(), -1, buffer, bufferVector.size());
	WideCharToMultiByte(CP_ACP, 0, buffer, -1, outputBuffer, outputBufferLength, 0, 0);

	return outputBuffer;
}

//////////////////////////////////////////////////////////////////////////
void CFacialEditorDialog::OnBatchProcess_ApplyExpression()
{

	if (!CloseCurrentSequence())
		return;

	std::vector<string> files;
	if (SelectOpenFiles(this, "Facial Sequence Files (*.fsq)|*.fsq", string(), files))
	{
		m_pContext->SupressFacialEvents(true);
		CWaitProgress progress("", true);

		QStringDialog dlg("Apply Auto Facial Expression");
		if (dlg.exec() != QDialog::Accepted)
		{
			return;
		}
		string expression = dlg.GetString();
		if (expression.empty())
			return;

		QNumericBoxDialog numDlg(QObject::tr("Enter Expression Weight"), 1);
		if (numDlg.exec() != QDialog::Accepted)
		{
			return;
		}
		float fExpressionWeight = numDlg.GetValue();

		int numFiles = (int)files.size();
		for (int nFile = 0; nFile < numFiles; nFile++)
		{
			string fsqFile = PathUtil::AbsolutePathToCryPakPath(files[nFile].c_str());

			DWORD fsqFileAttr = GetFileAttributes(fsqFile.c_str());

			if (fsqFileAttr == INVALID_FILE_ATTRIBUTES)
			{
				// Make new sequence.
				continue;
			}
			else
			{
				// fsq file exist.
				if (fsqFileAttr & FILE_ATTRIBUTE_READONLY)
				{
					// Skip read only .fsq files.
					// They need to be checked out from source control first.
					CryLogAlways("Skipping conversion, file %s is read-only", fsqFile.c_str());
					continue;
				}
			}
			// Open existing one.
			if (!m_pContext->LoadSequence(fsqFile.c_str()))
			{
				CryLogAlways("Skipping conversion, failed to load facial expression from %s", fsqFile.c_str());
				continue;
			}
			IFacialAnimSequence* pSequence = m_pContext->GetSequence();
			if (!pSequence)
				continue;

			progress.SetText(fsqFile.c_str());
			if (!progress.Step((nFile * 100) / numFiles))
				break;

			IFacialAnimChannel* pAutoExp = 0;
			// Find auto expression folder.
			{
				for (int i = 0; i < pSequence->GetChannelCount(); i++)
				{
					if (stricmp(pSequence->GetChannel(i)->GetName(), "AutoExpression") == 0)
					{
						pAutoExp = pSequence->GetChannel(i);
						break;
					}
				}
			}
			if (pAutoExp)
			{
				// Delete old auto expression.
				for (int i = 0; i < pSequence->GetChannelCount(); i++)
				{
					if (pSequence->GetChannel(i)->GetParent() == pAutoExp)
					{
						pSequence->RemoveChannel(pSequence->GetChannel(i));
						break;
					}
				}
			}
			else
			{
				// Make group.
				pAutoExp = pSequence->CreateChannelGroup();
				pAutoExp->SetName("AutoExpression");
			}

			// Add auto expression.
			IFacialAnimChannel* pChannel = pSequence->CreateChannel();
			pChannel->SetName(expression);
			pChannel->SetParent(pAutoExp);
			while (pChannel->GetLastInterpolator()->GetKeyCount() > 0) // remove all old keys.
				pChannel->GetLastInterpolator()->RemoveKey(0);
			pChannel->GetLastInterpolator()->InsertKeyFloat(FacialEditorSnapTimeToFrame(0), fExpressionWeight);

			{
				m_pContext->bSequenceModfied = true;
				m_pContext->SaveSequence(PathUtil::MakeGamePath(fsqFile.c_str()).c_str());
			}
		}
		m_pContext->SupressFacialEvents(false);
	}
	// Reload previous sequence.
	m_pContext->LoadSequence(m_lastSequence.c_str());
}

//////////////////////////////////////////////////////////////////////////
class MorphCheckHandler
{
public:
	MorphCheckHandler(CReport& report) : m_report(report) {}

	void operator()(const char* morphName)
	{
		CReportRecord<MorphCheckError>* record = m_report.AddRecord(MorphCheckError(morphName));
		record->AddField("Morph Name", std::bind(&MorphCheckError::GetMorphName, std::placeholders::_1));
	}

private:
	class MorphCheckError
	{
	public:
		MorphCheckError(const char* morphName) : m_morphName(morphName) {}
		string GetMorphName() const { return m_morphName; }

	private:
		string m_morphName;
	};

	CReport& m_report;
};
void CFacialEditorDialog::OnMorphCheck()
{
	m_morphCheckReport.Clear();

	if (m_pContext)
		m_pContext->CheckMorphs(MorphCheckHandler(m_morphCheckReport));

	m_morphCheckReportDialog.Open(&m_morphCheckReport);
}

//////////////////////////////////////////////////////////////////////////
void CFacialEditorDialog::OnStartStop()
{
	m_pContext->PlaySequence(!m_pContext->IsPlayingSequence());
}

//////////////////////////////////////////////////////////////////////////
void CFacialEditorDialog::OnNextKey()
{
	if (m_pContext)
		m_pContext->MoveToKey(CFacialEdContext::MoveToKeyDirectionForward);
}

//////////////////////////////////////////////////////////////////////////
void CFacialEditorDialog::OnPrevKey()
{
	if (m_pContext)
		m_pContext->MoveToKey(CFacialEdContext::MoveToKeyDirectionBackward);
}

//////////////////////////////////////////////////////////////////////////
void CFacialEditorDialog::OnNextFrame()
{
	if (m_pContext)
		m_pContext->MoveToFrame(CFacialEdContext::MoveToKeyDirectionForward);
}

//////////////////////////////////////////////////////////////////////////
void CFacialEditorDialog::OnPrevFrame()
{
	if (m_pContext)
		m_pContext->MoveToFrame(CFacialEdContext::MoveToKeyDirectionBackward);
}

//////////////////////////////////////////////////////////////////////////
void CFacialEditorDialog::OnKeyAll()
{
	m_paneSequence.KeyAllSplines();
}

//////////////////////////////////////////////////////////////////////////
void CFacialEditorDialog::OnSelectAll()
{
	m_paneSequence.SelectAllKeys();
}

//////////////////////////////////////////////////////////////////////////
void CFacialEditorDialog::wheelEvent(QWheelEvent* pEvent)
{
	const CFacialEdContext::MoveToKeyDirection direction = (pEvent->angleDelta().y() < 0 ? CFacialEdContext::MoveToKeyDirectionBackward : CFacialEdContext::MoveToKeyDirectionForward);
	if (m_pContext)
		m_pContext->MoveToFrame(direction);
	pEvent->accept();
}

//////////////////////////////////////////////////////////////////////////
void CFacialEditorDialog::DisplayCurrentVideoFrame()
{
	float fCurrTime = m_pContext->GetSequenceTime();

	int w = m_pContext->GetVideoFrameReader().GetWidth(fCurrTime);
	int h = m_pContext->GetVideoFrameReader().GetHeight(fCurrTime);
	const uint8* pImg = m_pContext->GetVideoFrameReader().GetFrame(fCurrTime);
	if (pImg)
		SetVideoFrameResolution(w, h, 24);

	if (pImg)
	{
		uint8* pMem = (uint8*)GetVideoFrameBits();
		int nBpp = 3;

		// refresh. flip and invert colors from AVI frames
		for (int y = 0; y < h; y++)
		{
			for (int x = 0; x < w; x++)
			{
				pMem[(y * w + x) * 3 + 0] = pImg[((h - y - 1) * w + x) * nBpp + 0];
				pMem[(y * w + x) * 3 + 1] = pImg[((h - y - 1) * w + x) * nBpp + 1];
				pMem[(y * w + x) * 3 + 2] = pImg[((h - y - 1) * w + x) * nBpp + 2];
			}
		}

		int nFrame = m_pContext->GetVideoFrameReader().GetLastLoadedAVIFrameFromTime(fCurrTime);
		if (nFrame >= 0 && nFrame < m_pContext->m_lstPosDebug.size())
		{
			tMarkerDebugInfo* pPos = &m_pContext->m_lstPosDebug[nFrame];
			for (int k = 0; k < m_pContext->m_nMarkersDebug; k++)
			{
				int x = (int)(pPos->fX[k] + 0.5f);
				int y = (int)(pPos->fY[k] + 0.5f);

				for (int y1 = y - 3; y1 < y + 3; y1++)
				{
					if (y1 < 0 || y1 >= h)
						continue;
					for (int x1 = x - 3; x1 < x + 3; x1++)
					{
						if (x1 < 0 || x1 >= w)
							continue;

						pMem[(y1 * w + x1) * 3 + 0] = 0;
						pMem[(y1 * w + x1) * 3 + 1] = 255;
						pMem[(y1 * w + x1) * 3 + 2] = 0;
					}
				}
			} //k
		}
	}

	if (m_paneVideoFrame)
		m_paneVideoFrame->update();
}
