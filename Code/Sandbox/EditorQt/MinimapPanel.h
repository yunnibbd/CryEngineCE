// Copyright 2016-2021 Crytek GmbH / Crytek Group. All rights reserved.
#pragma once

#include <QWidget>
#include "EditToolPanel.h"

class SEditToolFactory;

class QMinimapButtons : public QWidget
{
public:
	QMinimapButtons(QWidget* parent = nullptr);

private:
	void AddTool(SEditToolFactory toolFactory, const char* text);
};

class QMinimapPanel : public QEditToolPanel
{
public:
	QMinimapPanel(QWidget* parent = nullptr);

protected:
	virtual bool CanEditTool(CEditTool* pTool);
};
