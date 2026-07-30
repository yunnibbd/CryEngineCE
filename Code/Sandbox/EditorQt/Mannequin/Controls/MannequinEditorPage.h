// Copyright 2014-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include <QWidget>

class CMannequinModelViewport;
class CMannDopeSheet;
class CMannNodesCtrl;

class CMannequinEditorPage : public QWidget
{
	Q_OBJECT

public:
	explicit CMannequinEditorPage(QWidget* pParent = nullptr);
	~CMannequinEditorPage() override;

	virtual CMannequinModelViewport* ModelViewport() const { return NULL; }
	virtual CMannDopeSheet*          TrackPanel()          { return NULL; }
	virtual CMannNodesCtrl*          Nodes()               { return NULL; }

protected:
	bool eventFilter(QObject* pObject, QEvent* pEvent) override;
	virtual void ValidateToolbarButtonsState() {}

private:
	void FocusSelection();
};
