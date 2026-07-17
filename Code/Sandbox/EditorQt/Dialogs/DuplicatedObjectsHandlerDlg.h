// Copyright 2012-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include <QDialog>

class CDuplicatedObjectsHandlerDlg : public QDialog
{
public:
	enum EResult
	{
		eResult_None,
		eResult_Override,
		eResult_CreateCopies
	};

	explicit CDuplicatedObjectsHandlerDlg(const char* message, QWidget* pParent = nullptr);

	EResult GetResult() const { return m_result; }

private:
	EResult m_result;
};
