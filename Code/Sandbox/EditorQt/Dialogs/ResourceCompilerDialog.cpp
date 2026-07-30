// Copyright 2012-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "ResourceCompilerDialog.h"
#include "Controls/QuestionDialog.h"

#include <CrySystem/ISystem.h>

#include <QApplication>
#include <QCloseEvent>
#include <QColor>
#include <QDialogButtonBox>
#include <QDir>
#include <QFontDatabase>
#include <QHBoxLayout>
#include <QLabel>
#include <QPalette>
#include <QProcess>
#include <QProgressBar>
#include <QPushButton>
#include <QShowEvent>
#include <QStringList>
#include <QTextCharFormat>
#include <QTextCursor>
#include <QTextEdit>
#include <QVBoxLayout>

#include <utility>

CResourceCompilerDialog::CResourceCompilerDialog(const std::string& fileName, const std::string& additionalSettings,
	std::function<void(CResourceCompilerHelper::ERcCallResult)> finishedCallback, QWidget* pParent)
	: QDialog(pParent ? pParent : QApplication::activeWindow())
	, m_fileName(fileName)
	, m_additionalSettings(additionalSettings)
	, m_pProgressBar(new QProgressBar(this))
	, m_pOutput(new QTextEdit(this))
	, m_pShowLogButton(new QPushButton(tr("Show Log in Explorer"), this))
	, m_pCloseButton(new QPushButton(tr("Close"), this))
	, m_rcCanceled(false)
	, m_workerFinished(false)
	, m_rcCallResult(static_cast<int>(CResourceCompilerHelper::eRcCallResult_error))
	, m_rcFinished(false)
	, m_threadStarted(false)
	, m_finishedCallback(std::move(finishedCallback))
{
	setWindowTitle(tr("Running Resource Compiler"));
	resize(650, 420);

	m_pProgressBar->setRange(0, 100);
	m_pProgressBar->setValue(0);
	m_pOutput->setReadOnly(true);
	m_pOutput->setLineWrapMode(QTextEdit::NoWrap);
	m_pOutput->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
	m_pCloseButton->setDefault(true);

	auto* pMainLayout = new QVBoxLayout(this);
	pMainLayout->addWidget(new QLabel(tr("Progress:"), this));
	pMainLayout->addWidget(m_pProgressBar);
	pMainLayout->addWidget(new QLabel(tr("Resource Compiler Output:"), this));
	pMainLayout->addWidget(m_pOutput, 1);

	auto* pButtonLayout = new QHBoxLayout;
	pButtonLayout->addWidget(m_pShowLogButton);
	pButtonLayout->addStretch();
	pButtonLayout->addWidget(m_pCloseButton);
	pMainLayout->addLayout(pButtonLayout);

	connect(m_pShowLogButton, &QPushButton::clicked, this, &CResourceCompilerDialog::OnShowLog);
	connect(m_pCloseButton, &QPushButton::clicked, this, &QDialog::close);
	connect(this, &CResourceCompilerDialog::CompilerMessage, this,
		[this](int severityValue, const QString& text)
		{
			const MessageSeverity severity = static_cast<MessageSeverity>(severityValue);
			if (severity == MessageSeverity_Info)
			{
				AppendToOutput(text, palette().color(QPalette::Text));
				if (text.contains(QLatin1Char('%')))
					m_pProgressBar->setValue(text.toInt());
			}
			else if (severity == MessageSeverity_Warning)
			{
				AppendToOutput(text, QColor(221, 72, 0));
			}
			else if (severity == MessageSeverity_Error)
			{
				AppendToOutput(text, QColor(150, 0, 0));
			}
		}, Qt::QueuedConnection);
	connect(this, &CResourceCompilerDialog::CompilerFinished, this,
		[this](int result)
		{
			OnCompilerFinished(static_cast<CResourceCompilerHelper::ERcCallResult>(result));
		}, Qt::QueuedConnection);
}

CResourceCompilerDialog::~CResourceCompilerDialog()
{
	if (m_threadStarted)
	{
		if (!m_workerFinished.load(std::memory_order_acquire))
		{
			m_rcCanceled.store(true, std::memory_order_release);
			m_rcHelper.TerminateCalledResourceCompiler();
		}
		gEnv->pThreadManager->JoinThread(this, eJM_Join);
	}
}

void CResourceCompilerDialog::showEvent(QShowEvent* pEvent)
{
	QDialog::showEvent(pEvent);
	if (m_threadStarted)
		return;

	m_threadStarted = true;
	if (!gEnv->pThreadManager->SpawnThread(this, "ResourceCompilerDialog"))
	{
		CryFatalError("Error spawning \"ResourceCompilerDialog\" thread.");
	}
}

void CResourceCompilerDialog::ThreadEntry()
{
	const CResourceCompilerHelper::ERcCallResult result = m_rcHelper.CallResourceCompiler(
		m_fileName.c_str(), m_additionalSettings.c_str(), this, true, CResourceCompilerHelper::eRcExePath_editor);
	m_rcCallResult.store(static_cast<int>(result), std::memory_order_release);
	m_workerFinished.store(true, std::memory_order_release);

	if (!m_rcCanceled.load(std::memory_order_acquire))
		Q_EMIT CompilerFinished(static_cast<int>(result));
}

void CResourceCompilerDialog::OnRCMessage(MessageSeverity severity, const char* pText)
{
	Q_EMIT CompilerMessage(static_cast<int>(severity), QString::fromLocal8Bit(pText ? pText : ""));
}

void CResourceCompilerDialog::AppendToOutput(const QString& text, const QColor& color)
{
	QTextCharFormat format;
	format.setForeground(color);

	QTextCursor cursor = m_pOutput->textCursor();
	cursor.movePosition(QTextCursor::End);
	cursor.insertText(text + QLatin1Char('\n'), format);
	if (!m_pOutput->hasFocus())
	{
		m_pOutput->setTextCursor(cursor);
		m_pOutput->ensureCursorVisible();
	}
}

void CResourceCompilerDialog::OnCompilerFinished(CResourceCompilerHelper::ERcCallResult result)
{
	if (m_rcFinished || m_rcCanceled.load(std::memory_order_acquire))
		return;

	m_rcFinished = true;
	m_pProgressBar->setValue(100);
	if (m_finishedCallback)
		m_finishedCallback(result);
}

void CResourceCompilerDialog::closeEvent(QCloseEvent* pEvent)
{
	if (!m_rcFinished && m_workerFinished.load(std::memory_order_acquire))
	{
		OnCompilerFinished(static_cast<CResourceCompilerHelper::ERcCallResult>(m_rcCallResult.load(std::memory_order_acquire)));
	}

	if (!m_rcFinished && !m_rcCanceled.load(std::memory_order_acquire))
	{
		const auto answer = CQuestionDialog::SQuestion(
			QString(), tr("Do you want to cancel the computation?"),
			QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
		if (answer != QDialogButtonBox::Ok)
		{
			pEvent->ignore();
			return;
		}

		if (m_workerFinished.load(std::memory_order_acquire))
		{
			OnCompilerFinished(static_cast<CResourceCompilerHelper::ERcCallResult>(m_rcCallResult.load(std::memory_order_acquire)));
		}
		else if (!m_rcCanceled.exchange(true, std::memory_order_acq_rel))
		{
			m_rcHelper.TerminateCalledResourceCompiler();
			if (m_finishedCallback)
				m_finishedCallback(CResourceCompilerHelper::eRcCallResult_crash);
		}
	}

	pEvent->accept();
}

void CResourceCompilerDialog::OnShowLog()
{
	const QString logPath = QDir::current().absoluteFilePath(QStringLiteral("Bin64/rc/rc_log.log"));
	QProcess::startDetached(QStringLiteral("explorer.exe"),
		QStringList() << (QStringLiteral("/select,") + QDir::toNativeSeparators(logPath)));
}
