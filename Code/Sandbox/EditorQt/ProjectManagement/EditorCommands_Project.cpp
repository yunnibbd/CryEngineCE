// Copyright 2019-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"

#include "ProjectManagement/Utils.h"
#include "QT/QtMainFrame.h"

#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFormLayout>
#include <QLabel>
#include <QProcess>
#include <QProcessEnvironment>
#include <QTextCodec>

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

bool SelectWebPackageOptions(QWidget* parent, bool gameSDK, bool supportsLightweight, QString& format, QString& profile, bool& lightweight)
{
	QDialog dialog(parent);
	dialog.setWindowTitle(QObject::tr("Package Web Build"));
	QComboBox packageType(&dialog);
	packageType.addItem(QObject::tr("Compatible (Wasm64 and Wasm32)"), false);
	if (supportsLightweight)
		packageType.addItem(QObject::tr("Lightweight (Wasm64 only)"), true);
	QWidget compatibleOptions(&dialog);
	QComboBox compression(&compatibleOptions), resources(&compatibleOptions), font(&compatibleOptions);
	compression.addItem(QObject::tr("Disabled"), "none");
	compression.addItem("Gzip", "gzip");
	compression.addItem(QObject::tr("Brotli 6 (standard)"), "brotli");
	compression.addItem(QObject::tr("Brotli 11 (maximum)"), "brotli-11");
	compression.setCurrentIndex(qMax(0, compression.findData(format)));
	resources.addItem(QObject::tr("Full project resources"), "full");
	if (!gameSDK)
	{
		resources.addItem(QObject::tr("Standalone (exclude GameSDK assets)"), "standalone");
		resources.addItem(QObject::tr("Project dependencies and enabled effects"), "project");
	}
	resources.setCurrentIndex(qMax(0, resources.findData(profile.section('-', 0, 0))));
	resources.setEnabled(!gameSDK);
	const auto updateFont = [&]()
	{
		const QString previous = font.currentData().toString();
		font.clear();
		font.addItem(QObject::tr("Full fonts at startup"), "");
		if (resources.currentData() != "full")
			font.addItem(QObject::tr("Full fonts on first use"), "-on-demand");
		if (resources.currentData() == "project")
			font.addItem(QObject::tr("Project text subsets on first use"), "-text");
		font.setCurrentIndex(qMax(0, font.findData(previous)));
		font.setEnabled(font.count() > 1);
	};
	QObject::connect(&resources, QOverload<int>::of(&QComboBox::currentIndexChanged), &dialog, updateFont);
	updateFont();
	font.setCurrentIndex(qMax(0, font.findData(profile.mid(resources.currentData().toString().size()))));
	for (QComboBox* box : { &compression, &resources, &font })
		box->setMinimumWidth(box->sizeHint().width() + box->iconSize().width());

	auto* optionsLayout = new QFormLayout(&compatibleOptions);
	optionsLayout->setContentsMargins(0, 0, 0, 0);
	optionsLayout->addRow(QObject::tr("HTTP compression"), &compression);
	optionsLayout->addRow(QObject::tr("Project resources"), &resources);
	font.setToolTip(QObject::tr("Default delivery for fallback fonts. Individual fonts can override it in the project's WebPackage.json."));
	optionsLayout->addRow(QObject::tr("Font resources"), &font);

	auto* layout = new QFormLayout(&dialog);
	if (supportsLightweight)
		layout->addRow(QObject::tr("Package type"), &packageType);
	else
		packageType.hide();
	layout->addRow(&compatibleOptions);
	QLabel lightweightOptions(QObject::tr("Brotli 11, project resources and on-demand font subsets. Requires Memory64. Audio supports WAV and Ogg Vorbis."), &dialog);
	lightweightOptions.setWordWrap(true);
	layout->addRow(&lightweightOptions);
	lightweightOptions.hide();
	QObject::connect(&packageType, QOverload<int>::of(&QComboBox::currentIndexChanged), &dialog, [&]
	{
		const bool selected = packageType.currentData().toBool();
		compatibleOptions.setVisible(!selected);
		lightweightOptions.setVisible(selected);
	});
	QDialogButtonBox buttons(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
	layout->addRow(&buttons);
	QObject::connect(&buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
	QObject::connect(&buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
	if (dialog.exec() != QDialog::Accepted)
		return false;
	lightweight = packageType.currentData().toBool();
	format = lightweight ? QStringLiteral("brotli-11") : compression.currentData().toString();
	profile = lightweight ? QStringLiteral("project-text") : resources.currentData().toString() + font.currentData().toString();
	return true;
}

static void LogWebPackageOutput(QProcess& process, bool finished)
{
	const QTextCodec* const utf8 = QTextCodec::codecForName("UTF-8");
	// Read complete lines so a UTF-8 character split across writes is decoded once.
	while (process.canReadLine() || (finished && process.bytesAvailable() > 0))
	{
		const QByteArray line = process.readLine();
		QTextCodec::ConverterState state;
		QString message = utf8->toUnicode(line.constData(), line.size(), &state);
		// Native tools can emit text in the system code page.
		if (state.invalidChars || state.remainingChars)
			message = QString::fromLocal8Bit(line);
		CryLogAlways("%s", message.toUtf8().constData());
	}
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
	QString cmake, projectType, generator, format, profile;
	bool lightweightBuild = false;
	while (!cache.atEnd())
	{
		const QByteArray line = cache.readLine().trimmed();
		const int separator = line.indexOf('=');
		if (separator < 0)
			continue;
		const QByteArray key = line.left(separator);
		if (key == "CMAKE_COMMAND:INTERNAL")
			cmake = QString::fromUtf8(line.mid(separator + 1));
		else if (key == "CMAKE_GENERATOR:INTERNAL")
			generator = QString::fromUtf8(line.mid(separator + 1));
		else if (key == "CRY_WEB_COMPRESSION:STRING")
			format = QString::fromUtf8(line.mid(separator + 1));
		else if (key == "CRY_WEB_RESOURCE_PROFILE:STRING")
			profile = QString::fromUtf8(line.mid(separator + 1));
		else if (key == "CRY_WEB_PROJECT_TYPE:INTERNAL")
			projectType = QString::fromUtf8(line.mid(separator + 1));
		else if (key == "CRY_WEB_LIGHTWEIGHT_BUILD:INTERNAL")
			lightweightBuild = line.mid(separator + 1) == "ON";
	}
	if (cmake.isEmpty() || projectType.isEmpty())
	{
		CryWarning(VALIDATOR_MODULE_EDITOR, VALIDATOR_WARNING, "Configure a WebLauncher CMake build with the current engine before packaging.");
		return;
	}
	if (lightweightBuild)
	{
		CryWarning(VALIDATOR_MODULE_EDITOR, VALIDATOR_WARNING, "Select the parent Web CMake build directory to package.");
		return;
	}

	bool lightweight = false;
	if (!SelectWebPackageOptions(frame, projectType == "gamesdk", projectType == "standalone" && generator == "Ninja", format, profile, lightweight))
		return;

	const QString target = lightweight ? QStringLiteral("WebPackage-Lite") : QStringLiteral("WebPackage-Sandbox");
	const QString output = QDir(build).filePath(lightweight ? "Lightweight/WebPackage" : "WebPackage");
	QProcess* const process = new QProcess(frame);
	QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
	environment.insert("CRY_WEB_PACKAGE_COMPRESSION", format);
	environment.insert("CRY_WEB_PACKAGE_RESOURCES", profile);
	process->setProcessEnvironment(environment);
	process->setProcessChannelMode(QProcess::MergedChannels);
	QObject::connect(process, &QProcess::readyReadStandardOutput, process, [process]
	{
		LogWebPackageOutput(*process, false);
	});
	QObject::connect(process, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), process,
		[process, output, format, profile](int exitCode, QProcess::ExitStatus status)
	{
		LogWebPackageOutput(*process, true);
		if (status == QProcess::NormalExit && exitCode == 0)
			CryLogAlways("Web package created in %s (compression: %s, resources: %s)", output.toUtf8().constData(), format.toUtf8().constData(), profile.toUtf8().constData());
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
	CryLogAlways("Starting %s in %s (compression: %s, resources: %s)",
	             target.toUtf8().constData(), build.toUtf8().constData(), format.toUtf8().constData(), profile.toUtf8().constData());
	process->start(cmake, { "--build", build, "--target", target });
}

}

REGISTER_EDITOR_AND_SCRIPT_COMMAND(Private_ProjectCommands::PyCreateProject, project, new, CCommandDescription("Create New Project..."))
REGISTER_EDITOR_UI_COMMAND_DESC(project, new, "Project...", CKeyboardShortcut("Ctrl+Shift+N"), "", false)

REGISTER_EDITOR_AND_SCRIPT_COMMAND(Private_ProjectCommands::PyOpenProject, project, open, CCommandDescription("Open Existing Project..."))
REGISTER_EDITOR_UI_COMMAND_DESC(project, open, "Project...", CKeyboardShortcut("Ctrl+Shift+O"), "", false)

REGISTER_EDITOR_AND_SCRIPT_COMMAND(Private_ProjectCommands::PyPackageWeb, project, package_web, CCommandDescription("Package the configured Web build"))
REGISTER_EDITOR_UI_COMMAND_DESC(project, package_web, "Package Web Build...", CKeyboardShortcut(), "", false)
