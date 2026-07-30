// Copyright 2011-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include "MannequinBase.h"

#include <QWidget>

class QTreeWidget;
class QTreeWidgetItem;

class CMannErrorRecord
{
public:
	enum ESeverity { ESEVERITY_ERROR, ESEVERITY_WARNING, ESEVERITY_COMMENT };
	enum EFlags
	{
		FLAG_NOFILE = 0x0001,
		FLAG_SCRIPT = 0x0002,
		FLAG_TEXTURE = 0x0004,
		FLAG_OBJECTID = 0x0008,
		FLAG_AI = 0x0010,
	};

	ESeverity                        severity = ESEVERITY_WARNING;
	string                           error;
	SMannequinErrorReport::ErrorType type;
	string                           file;
	int                              count = 0;
	FragmentID                       fragmentID = FRAGMENT_ID_INVALID;
	SFragTagState                    tagState;
	uint32                           fragOptionID = 0;
	FragmentID                       fragmentIDTo = FRAGMENT_ID_INVALID;
	SFragTagState                    tagStateTo;
	const SScopeContextData*         contextDef = nullptr;
	int                              flags = 0;

	CMannErrorRecord(ESeverity severity, const char* error, int flags = 0, int count = 0)
		: severity(severity), error(error), count(count), flags(flags) {}
	CMannErrorRecord() = default;
	string GetErrorText();
};

class CMannErrorReportDialog : public QWidget
{
public:
	explicit CMannErrorReportDialog(QWidget* pParent = nullptr);
	~CMannErrorReportDialog() override;

	void Clear();
	void CopyToClipboard();
	void Refresh();
	void AddError(const CMannErrorRecord& error);
	bool HasErrors() const { return !m_errorRecords.empty(); }
	void SendInMail();
	void OpenInExcel();

protected:
	bool eventFilter(QObject* pObject, QEvent* pEvent) override;

private:
	void ReloadErrors();
	void SelectAllErrors(bool selected);
	void DeleteSelectedFragments();
	void OpenSelectedError(QTreeWidgetItem* pItem);
	void ShowContextMenu(const QPoint& point);

	std::vector<CMannErrorRecord> m_errorRecords;
	QTreeWidget*                  m_pReport;
	SMannequinContexts*           m_contexts;
};
