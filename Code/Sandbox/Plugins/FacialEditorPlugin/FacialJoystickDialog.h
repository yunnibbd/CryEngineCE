// Copyright 2006-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include "FacialEdContext.h"
#include "Controls/JoystickCtrl.h"

#include <QWidget>

class QComboBox;
class QEvent;
class QObject;
class QToolButton;
class QWheelEvent;

class CFacialJoystickDialog : public QWidget, public IFacialEdListener, public IJoystickCtrlContainer, public IEditorNotifyListener
{
public:
	explicit CFacialJoystickDialog(QWidget* pParent = nullptr);
	~CFacialJoystickDialog() override;

	void SetContext(CFacialEdContext* pContext);

protected:
	bool eventFilter(QObject* pWatched, QEvent* pEvent) override;
	void wheelEvent(QWheelEvent* pEvent) override;

private:
	void OnFacialEdEvent(EFacialEdEvent event, IFacialEffector* pEffector, int nChannelCount, IFacialAnimChannel** ppChannels) override;
	void OnAction(JoystickAction action) override;
	void OnFreezeLayoutChanged() override;
	IJoystickChannel* GetPotentialJoystickChannel() override;
	float GetCurrentEvaluationTime() override;
	float GetMaxEvaluationTime() override;
	void OnSplineChanged() override;
	void OnJoysticksChanged() override;
	void OnBeginDraggingJoystickKnob(IJoystick* pJoystick) override;
	void OnJoystickSelected(IJoystick* pJoystick, bool exclusive) override;
	bool GetPlaying() const override;
	void SetPlaying(bool playing) override;
	void OnEditorNotifyEvent(EEditorNotifyEvent event) override;

	void OnFreezeLayout();
	void OnAutoCreateKeyChanged();
	void OnKeyAll();
	void OnZeroAll();
	void UpdateFreezeLayoutStatus();
	void UpdateAutoCreateKeyStatus();
	void ReadDisplayedSnapMargin();
	void Update();
	void RefreshControlJoystickSet();
	bool HandleChannelDrop(const QPoint& point, const string& channelDescriptor);

	CFacialEdContext*  m_pContext;
	CJoystickCtrl      m_ctrl;
	QToolButton*       m_pFreezeLayoutButton;
	QToolButton*       m_pAutoCreateKeyButton;
	QComboBox*         m_pSnapMarginCombo;
	std::vector<int>   m_snapMargins;
	int                m_displayedSnapMargin;
	bool               m_bIgnoreSplineChangeEvents;
};
