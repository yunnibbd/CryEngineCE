// Copyright 2005-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include "FacialEdContext.h"

#include <QPoint>
#include <QTreeWidget>

class QContextMenuEvent;
class QDoubleSpinBox;
class QMouseEvent;
class QSlider;

struct IFacialEffector;

class CFacialSlidersCtrl final : public QTreeWidget, public IFacialEdListener
{
public:
	explicit CFacialSlidersCtrl(QWidget* pParent = nullptr);
	~CFacialSlidersCtrl() override;

	void SetContext(CFacialEdContext* pContext);
	void SetShowExpressions(bool bShowExpressions);
	void OnClearAll();
	void SetMorphWeight(IFacialEffector* pEffector, float fWeight);

protected:
	void contextMenuEvent(QContextMenuEvent* pEvent) override;
	void mousePressEvent(QMouseEvent* pEvent) override;
	void mouseMoveEvent(QMouseEvent* pEvent) override;

private:
	struct SSliderInfo
	{
		bool                 bEnabled = false;
		QTreeWidgetItem*     pItem = nullptr;
		QSlider*             pSlider = nullptr;
		QDoubleSpinBox*      pBalance = nullptr;
		IFacialEffector*      pEffector = nullptr;
	};

	using SliderContainer = std::vector<SSliderInfo>;

	void CreateSliders();
	void ClearSliders();
	void CreateSlider(int index, IFacialEffector* pEffector);
	void OnSliderChanged(int index);
	void UpdateSliderUI(int index);
	void OnItemChanged(QTreeWidgetItem* pItem, int column);
	void OnFacialEdEvent(EFacialEdEvent event, IFacialEffector* pEffector, int channelCount, IFacialAnimChannel** ppChannels) override;

	SliderContainer   m_sliders;
	CFacialEdContext* m_pContext = nullptr;
	bool              m_bIgnoreSliderChange = false;
	bool              m_bShowExpressions = false;
	QPoint            m_dragStartPosition;
	int               m_draggedIndex = -1;
};
