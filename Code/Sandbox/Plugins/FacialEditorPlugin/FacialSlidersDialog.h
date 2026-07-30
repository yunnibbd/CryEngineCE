// Copyright 2005-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include "FacialSlidersCtrl.h"

#include <QWidget>

class QTabWidget;
class QWheelEvent;

class CFacialSlidersDialog : public QWidget
{
public:
	explicit CFacialSlidersDialog(QWidget* pParent = nullptr);
	~CFacialSlidersDialog() override = default;

	void SetContext(CFacialEdContext* pContext);
	void SetMorphWeight(IFacialEffector* pEffector, float fWeight);
	void ClearAllMorphs();

protected:
	void wheelEvent(QWheelEvent* pEvent) override;

private:
	void ClearCurrentSliders();

	CFacialSlidersCtrl* m_slidersCtrl[2];
	QTabWidget*         m_pTabs;
	CFacialEdContext*   m_pContext;
};
