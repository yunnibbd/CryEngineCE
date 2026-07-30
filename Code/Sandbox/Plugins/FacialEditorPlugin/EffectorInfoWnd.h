// Copyright 2005-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include "FacialEdContext.h"

#include <QWidget>

class QAction;
class CCurveEditor;
class QLabel;
class QScrollArea;
class QSlider;
class QStackedWidget;
class QToolBar;
class QVBoxLayout;
class QVarBlockPropertyTree;

//////////////////////////////////////////////////////////////////////////
// Qt window that holds effector info.
//////////////////////////////////////////////////////////////////////////
class CEffectorInfoWnd : public QWidget, public IFacialEdListener, public IEditorNotifyListener
{
public:
	explicit CEffectorInfoWnd(QWidget* pParent = nullptr);
	~CEffectorInfoWnd() override;

	void SetContext(CFacialEdContext* pContext);
	void ResetWeight() { SetWeight(1.0f, 0); }

protected:
	void ReloadCtrls();
	void SetWeight(float fWeight, float fBalance = 0.0f);
	void ClearCtrls();
	void OnSelectEffector(IFacialEffector* pEffector);
	void OnSplineRClick(CCurveEditor* pCurveEditor);
	void OnBeforeSplineChange();
	void OnSplineChange(CCurveEditor* pCurveEditor);

	void OnFacialEdEvent(EFacialEdEvent event, IFacialEffector* pEffector, int nChannelCount, IFacialAnimChannel** ppChannels) override;
	void OnEditorNotifyEvent(EEditorNotifyEvent event) override;

private:
	QToolBar*       m_pToolBar;
	QLabel*         m_pCurrentPosition;
	QAction*        m_pPlayAction;
	QAction*        m_pPlayFromZeroAction;
	QSlider*        m_pWeightSlider;
	QSlider*        m_pBalanceSlider;
	QScrollArea*    m_pControllersScrollArea;
	QWidget*        m_pControllersWidget;
	QVBoxLayout*    m_pControllersLayout;
	QStackedWidget* m_pContentStack;

	bool  m_bAnimation;
	bool  m_bPlayFrom0;
	bool  m_bIgnoreScroll;
	float m_fCurrWeight;
	float m_fCurrBalance;
	int   m_nSplineHeight;

	CFacialEdContext* m_pContext;
	struct ControllerInfo
	{
		IFacialEffCtrl* pCtrl;
		CCurveEditor*   pCurveEditor;
		QWidget*        pContainer;
	};
	std::vector<ControllerInfo> m_controllers;

	QVarBlockPropertyTree*             m_pProperties;
	class CFacialAttachmentEffectorUI* m_pAttachEffectorUI;
};
