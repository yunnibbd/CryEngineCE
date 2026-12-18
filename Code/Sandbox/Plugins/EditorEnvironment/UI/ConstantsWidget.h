// Copyright 2019-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include <CrySystem/ISystem.h>
#include <QWidget>

enum class PlaybackMode;

class CController;
class CPathTracingPanel;
class QPropertyTreeLegacy;

class CConstantsWidget : public QWidget, private ISystemEventListener
{
public:
	CConstantsWidget(CController& controller);
	~CConstantsWidget() override;
	void OnChanged();

private:
	class CUndoConstPropTreeCommand;

	virtual void closeEvent(QCloseEvent* pEvent) override;
	virtual void showEvent(QShowEvent* pEvent) override;
	virtual void OnSystemEvent(ESystemEvent event, UINT_PTR wparam, UINT_PTR lparam) override;

	void         UpdateGiVisibility();
	void         OnAssetOpened();
	void         OnAssetClosed();

	void         OnBeginUndo();
	void         OnEndUndo(bool acceptUndo);
	void         OnPlaybackModeChanged(PlaybackMode newMode);

	CController&         m_controller;
	QPropertyTreeLegacy* m_pPropertyTree;
	CPathTracingPanel*   m_pathTracing;
	bool                 m_staticDDGIActive = false;
};
