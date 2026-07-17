// Copyright 2004-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include <QDialog>

class QLineEdit;
class QShowEvent;

class CTerrainFormulaDlg : public QDialog
{
public:
	explicit CTerrainFormulaDlg(QWidget* pParent = nullptr);

	double m_dParam1;
	double m_dParam2;
	double m_dParam3;

protected:
	void showEvent(QShowEvent* pEvent) override;

private:
	void ApplyAndAccept();

	QLineEdit* m_pParam1;
	QLineEdit* m_pParam2;
	QLineEdit* m_pParam3;
};
