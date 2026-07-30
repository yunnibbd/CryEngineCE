// Copyright 2014-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include <StdAfx.h>
#include <processenv.h>
#include "CryEdit.h"

//////////////////////////////////////////////////////////////////////////
#include <QWidget>
#include <QStyleFactory>
#include <QFile>
#include <QDir>
#include <QMainWindow>
#include <QLabel>
#include <QSettings>
#include <QFileSystemWatcher>
#include <QMenuBar>
#include <QProxyStyle>
//////////////////////////////////////////////////////////////////////////

#include "Util/BoostPythonHelpers.h"
#include "Serialization/PropertyTreeLegacy/PropertyTreeStyle.h"
#include "Serialization/PropertyTreeLegacy/PropertyTreeLegacy.h"
#include "QtMainFrame.h"
#include "SplashScreen.h"
#include "EditorStyleHelper.h"

#include "CryIcon.h"

#include "EditorStyleHelper.h"

#include "Controls/QuestionTimeoutDialog.h"
#include "SessionData.h"
#include "IEditorImpl.h"

#include <CryCore/Platform/CryLibrary.h>
#include <CryString/CryPath.h>

static const char* styleSheetPath = "Editor/Styles/stylesheet.qss";

// Advise notebook graphics drivers to prefer discrete GPU when no explicit application profile exists
extern "C"
{
	// nVidia
	__declspec(dllexport) DWORD NvOptimusEnablement = 0x00000001;
	// AMD
	__declspec(dllexport) int AmdPowerXpressRequestHighPerformance = 1;
}

extern CCryEditApp theApp;

static void QtLogToDebug(QtMsgType Type, const QMessageLogContext& Context, const QString& message)
{
	OutputDebugStringW(L"Qt: ");
	OutputDebugStringW(reinterpret_cast<const wchar_t*>(message.utf16()));
	OutputDebugStringW(L"\n");
}

void LoadStyleSheet()
{
	QFile styleSheetFile(PathUtil::Make(PathUtil::GetEnginePath(), styleSheetPath).c_str());

	if (styleSheetFile.open(QFile::ReadOnly))
	{
		qApp->setStyleSheet(styleSheetFile.readAll());
		qApp->setPalette(GetStyleHelper()->palette());
	}
}

void UpdateStyleSheet(const QString& path)
{
	if (path != PathUtil::Make(PathUtil::GetEnginePath(), styleSheetPath).c_str())
		return;

	LoadStyleSheet();
}

void SetVisualStyle()
{
	//On windows, available styles (QStyleFactory::keys()) are :
	/*
	   Windows
	   WindowsXP
	   WindowsVista
	   Fusion
	 */

	class CIconProxyStyle : public QProxyStyle
	{
	public:
		CIconProxyStyle(QStyle* pStyle)
			: QProxyStyle(pStyle)
		{

		}

	public:
		QIcon standardIcon(StandardPixmap standardIcon, const QStyleOption* pOption = nullptr, const QWidget* pWidget = nullptr) const override
		{
			// check the standardIcon parameter for the icon type 
			if (standardIcon == QStyle::SP_ToolBarHorizontalExtensionButton)
			{
				return CryIcon("icons:common/general_dropdown_arrow.ico");
			}
			else if (standardIcon == QStyle::SP_ToolBarVerticalExtensionButton)
			{
				return CryIcon("icons:common/general_dropdown_arrow.ico");
			}
			return QProxyStyle::standardIcon(standardIcon, pOption, pWidget);
		}
	};

	CIconProxyStyle* pStyle = new CIconProxyStyle(QStyleFactory::create("Fusion"));
	qApp->setStyle(pStyle);

	LoadStyleSheet();

	PropertyTreeStyle treeStyle;
	treeStyle.packCheckboxes = false;
	treeStyle.horizontalLines = false;
	treeStyle.firstLevelIndent = 0.6f;
	treeStyle.scrollbarIndent = 0.0f;
	treeStyle.propertySplitter = true;
	treeStyle.doNotIndentSecondLevel = true;
	treeStyle.sliderSaturation = -1.85f;
	treeStyle.alignLabelsToRight = false;
	treeStyle.selectionRectangle = false;
	treeStyle.showSliderCursor = false;
	treeStyle.groupRectangle = true;

	PropertyTreeLegacy::setDefaultTreeStyle(treeStyle);

	CryIcon::SetDefaultTint(QIcon::Normal, GetStyleHelper()->iconTint());
	CryIcon::SetDefaultTint(QIcon::Disabled, GetStyleHelper()->disabledIconTint());
	CryIcon::SetDefaultTint(QIcon::Active, GetStyleHelper()->activeIconTint());
	CryIcon::SetDefaultTint(QIcon::Selected, GetStyleHelper()->iconTint());
}

class CWaitingForDebuggerDialog : public CQuestionTimeoutDialog
{
public:
	CWaitingForDebuggerDialog()
	{
		setWindowIcon(CryIcon("icons:editor_icon.ico"));
		SetupWarning(QObject::tr("Waiting for debugger"), QCoreApplication::applicationName());
	}
};

int main(int argc, char* argv[])
{
#ifdef _DEBUG
	_CrtSetReportMode(_CRT_ASSERT, _CRTDBG_MODE_DEBUG);
#endif

	QCoreApplication::setOrganizationName("Crytek");
	QCoreApplication::setOrganizationDomain("crytek.com");
	QCoreApplication::setApplicationName("CRYENGINE");//Not using Sandbox as this will be the name of the folder in AppData
	QSettings::setDefaultFormat(QSettings::IniFormat);

	bool bDevMode = false;
	int waitForSeconds = 0; // Time in seconds that editor waits on startup.
	QStringList arglist;
	{
		arglist.reserve(argc);
		for (int i = 0; i < argc; i++)
			arglist.append(QString::fromLocal8Bit(argv[i]));

		//Handles sleeping at the beginning of execution to wait for debugger, parameter is integer in seconds
		int waitIndex = arglist.indexOf("-waitfordebugger");
		if (waitIndex >= 0 && arglist.size() > ++waitIndex)
		{
			waitForSeconds = max(0, arglist[waitIndex].toInt());
		}

		int dpiIndex = arglist.indexOf("-nodpiscaling");
		if (dpiIndex == -1)
		{
			QApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
		}
	}

	QApplication qtApp(argc, argv);
	qtApp.setAttribute(Qt::AA_DontCreateNativeWidgetSiblings);

	QDir::setSearchPaths("icons", QStringList(":/icons"));

	// Make sure to load stylesheets before creating the mainframe. If not, any Qt widgets created before the mainframe
	// might be created with erroneous style
	SetVisualStyle();

	if (waitForSeconds > 0)
	{
		CWaitingForDebuggerDialog timeoutDialog;
		timeoutDialog.Execute(waitForSeconds);
	}

	QPixmap pixmap(":/splash.png");
	SplashScreen splash(pixmap);
	splash.show();
	qApp->processEvents();

	qInstallMessageHandler(QtLogToDebug);

	if (!theApp.InitInstance())
	{
		theApp.ExitInstance();
		return 0;
	}

	CRY_PROFILE_SECTION(PROFILE_LOADING_ONLY, "Sanbox::main() after initting app instance");

	WriteSessionData();

	CEditorMainFrame* mainFrame = new CEditorMainFrame(nullptr);

	// We must to [re]load style sheet after creating the main form to display the logo on the title bar.
	// Please see: #1350577. !XB (EditorQt) Restore logo by creating main frame before loading stylesheet.
	{
		CRY_PROFILE_SECTION(PROFILE_LOADING_ONLY, "SetVisualStyle()");
		SetVisualStyle();
	}

	QFileSystemWatcher* watcher = new QFileSystemWatcher();
	if (!watcher->addPath(PathUtil::Make(PathUtil::GetEnginePath(), styleSheetPath).c_str()))
	{
		delete watcher;
		watcher = nullptr;
		CryWarning(VALIDATOR_MODULE_EDITOR, VALIDATOR_ERROR, "Failed to add qss stylesheet to watcher");
	}
	else
	{
		QObject::connect(watcher, &QFileSystemWatcher::fileChanged, UpdateStyleSheet);
	}

	GetIEditorImpl()->EnableDevMode(bDevMode);

	mainFrame->PostLoad();

	splash.close();

	theApp.PostInit();

	const int exitCode = qtApp.exec();

	theApp.ExitInstance();

	if (watcher)
		delete watcher;

	if (CEditorMainFrame::m_pInstance)
		delete mainFrame;

	return exitCode;
}
