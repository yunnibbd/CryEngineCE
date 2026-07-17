// Copyright 2014-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include <QDialog>

#include <string>
#include <vector>

class QComboBox;

class CMannImportBackgroundDialog : public QDialog
{
public:
	explicit CMannImportBackgroundDialog(const std::vector<std::string>& loadedObjects, QWidget* pParent = nullptr);

	int GetCurrentRoot() const { return m_selectedRoot; }

private:
	QComboBox* m_pRootObject;
	int        m_selectedRoot;
};
