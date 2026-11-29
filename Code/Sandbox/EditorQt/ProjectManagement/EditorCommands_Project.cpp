// Copyright 2019-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"

#include "ProjectManagement/Utils.h"
#include "QT/QtMainFrame.h"

#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QProcess>

namespace Private_ProjectCommands
{

void RunProjectManager(CSelectProjectDialog::Tab tabToShow)
{
	string newProjectPath = AskUserToSpecifyProject(CEditorMainFrame::GetInstance(), false, tabToShow);
	if (newProjectPath.empty())
	{
		return;
	}

	QString cmd = '\"' + QCoreApplication::applicationDirPath() + "/Sandbox.exe\" -project " + newProjectPath.c_str();
	QProcess::startDetached(cmd);
}

void PyCreateProject()
{
	RunProjectManager(CSelectProjectDialog::Tab::Create);
}

void PyOpenProject()
{
	RunProjectManager(CSelectProjectDialog::Tab::Open);
}

void PyPackageWeb()
{
	CEditorMainFrame* const frame = CEditorMainFrame::GetInstance();
	const QString build = QFileDialog::getExistingDirectory(frame, QObject::tr("Select a Web CMake Build Directory"));
	if (build.isEmpty())
		return;

	QFile cache(QDir(build).filePath("CMakeCache.txt"));
	if (!cache.open(QIODevice::ReadOnly))
	{
		CryWarning(VALIDATOR_MODULE_EDITOR, VALIDATOR_WARNING, "The selected directory does not contain a CMake build.");
		return;
	}
	const QByteArray prefix("CMAKE_COMMAND:INTERNAL=");
	QString cmake;
	while (!cache.atEnd())
	{
		const QByteArray line = cache.readLine().trimmed();
		if (!line.startsWith(prefix))
			continue;
		cmake = QString::fromUtf8(line.mid(prefix.size()));
		break;
	}
	if (cmake.isEmpty())
	{
		CryWarning(VALIDATOR_MODULE_EDITOR, VALIDATOR_WARNING, "The selected build does not record its CMake executable.");
		return;
	}

	QProcess* const process = new QProcess(frame);
	process->setProcessChannelMode(QProcess::MergedChannels);
	QObject::connect(process, &QProcess::readyReadStandardOutput, process, [process]
	{
		const QByteArray output = process->readAllStandardOutput();
		CryLogAlways("%s", output.constData());
	});
	QObject::connect(process, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), process,
		[process, build](int exitCode, QProcess::ExitStatus status)
	{
		if (status == QProcess::NormalExit && exitCode == 0)
			CryLogAlways("Web package created in %s", QDir(build).filePath("WebPackage").toUtf8().constData());
		else
			CryWarning(VALIDATOR_MODULE_EDITOR, VALIDATOR_WARNING, "Web packaging failed. See the CMake output in the console.");
		process->deleteLater();
	});
	QObject::connect(process, &QProcess::errorOccurred, process, [process](QProcess::ProcessError error)
	{
		if (error == QProcess::FailedToStart)
		{
			CryWarning(VALIDATOR_MODULE_EDITOR, VALIDATOR_WARNING, "Unable to start CMake for Web packaging.");
			process->deleteLater();
		}
	});
	process->start(cmake, { "--build", build, "--target", "WebPackage" });
}

}

REGISTER_EDITOR_AND_SCRIPT_COMMAND(Private_ProjectCommands::PyCreateProject, project, new, CCommandDescription("Create New Project..."))
REGISTER_EDITOR_UI_COMMAND_DESC(project, new, "Project...", CKeyboardShortcut("Ctrl+Shift+N"), "", false)

REGISTER_EDITOR_AND_SCRIPT_COMMAND(Private_ProjectCommands::PyOpenProject, project, open, CCommandDescription("Open Existing Project..."))
REGISTER_EDITOR_UI_COMMAND_DESC(project, open, "Project...", CKeyboardShortcut("Ctrl+Shift+O"), "", false)

REGISTER_EDITOR_AND_SCRIPT_COMMAND(Private_ProjectCommands::PyPackageWeb, project, package_web, CCommandDescription("Package the configured Web build"))
REGISTER_EDITOR_UI_COMMAND_DESC(project, package_web, "Package Web Build...", CKeyboardShortcut(), "", false)
