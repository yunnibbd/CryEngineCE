// Copyright 2012-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include <CryCore/Platform/platform.h>
#include <CryCore/ToolsHelpers/ResourceCompilerHelper.h>
#include <CryThreading/IThreadManager.h>

#include <QDialog>

#include <atomic>
#include <functional>
#include <string>

class QCloseEvent;
class QColor;
class QProgressBar;
class QPushButton;
class QShowEvent;
class QString;
class QTextEdit;

class CResourceCompilerDialog : public QDialog, public IThread, public IResourceCompilerListener
{
	Q_OBJECT

public:
	CResourceCompilerDialog(const std::string& fileName, const std::string& additionalSettings,
	                        std::function<void(CResourceCompilerHelper::ERcCallResult)> finishedCallback,
	                        QWidget* pParent = nullptr);
	~CResourceCompilerDialog() override;

protected:
	void closeEvent(QCloseEvent* pEvent) override;
	void showEvent(QShowEvent* pEvent) override;

private:
	void ThreadEntry() override;
	void OnRCMessage(MessageSeverity severity, const char* pText) override;

	void AppendToOutput(const QString& text, const QColor& color);
	void OnCompilerFinished(CResourceCompilerHelper::ERcCallResult result);
	void OnShowLog();

signals:
	void CompilerMessage(int severity, const QString& text);
	void CompilerFinished(int result);

private:
	std::string m_fileName;
	std::string m_additionalSettings;

	QProgressBar* m_pProgressBar;
	QTextEdit*    m_pOutput;
	QPushButton*  m_pShowLogButton;
	QPushButton*  m_pCloseButton;

	CResourceCompilerHelper m_rcHelper;
	std::atomic_bool        m_rcCanceled;
	std::atomic_bool        m_workerFinished;
	std::atomic_int         m_rcCallResult;
	bool                    m_rcFinished;
	bool                    m_threadStarted;

	std::function<void(CResourceCompilerHelper::ERcCallResult)> m_finishedCallback;
};
