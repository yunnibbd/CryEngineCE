// Copyright 2005-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "FacialSlidersCtrl.h"

#include <QApplication>
#include <QContextMenuEvent>
#include <QDoubleSpinBox>
#include <QDrag>
#include <QHeaderView>
#include <QMenu>
#include <QMouseEvent>
#include <QMimeData>
#include <QSignalBlocker>
#include <QSlider>

namespace
{
constexpr int SliderScale = 100;
constexpr int ColumnName = 0;
constexpr int ColumnSlider = 1;
constexpr int ColumnNumber = 2;
constexpr int ColumnBalance = 3;
const char* const kSlidersExpressionMimeType = "application/x-cryengine-facial-expression-name";
const char* const kSlidersLegacyExpressionMimeType = "application/x-qt-windows-mime;value=\"FacialEditorExpression\"";
}

CFacialSlidersCtrl::CFacialSlidersCtrl(QWidget* pParent)
	: QTreeWidget(pParent)
{
	setColumnCount(4);
	setHeaderLabels({ tr("Effector"), tr("Weight"), tr("Val"), tr("Balance") });
	setRootIsDecorated(false);
	setAlternatingRowColors(true);
	setSelectionMode(QAbstractItemView::SingleSelection);
	setUniformRowHeights(true);
	header()->setStretchLastSection(false);
	header()->setSectionResizeMode(ColumnName, QHeaderView::Stretch);
	header()->setSectionResizeMode(ColumnSlider, QHeaderView::Interactive);
	header()->setSectionResizeMode(ColumnNumber, QHeaderView::ResizeToContents);
	header()->setSectionResizeMode(ColumnBalance, QHeaderView::Interactive);
	setColumnWidth(ColumnSlider, 150);
	setColumnWidth(ColumnBalance, 70);

	connect(this, &QTreeWidget::itemChanged, this, &CFacialSlidersCtrl::OnItemChanged);
}

CFacialSlidersCtrl::~CFacialSlidersCtrl() = default;

void CFacialSlidersCtrl::SetContext(CFacialEdContext* pContext)
{
	if (m_pContext == pContext)
		return;

	m_pContext = pContext;
	if (m_pContext)
		m_pContext->RegisterListener(this);
	CreateSliders();
}

void CFacialSlidersCtrl::SetShowExpressions(bool bShowExpressions)
{
	if (m_bShowExpressions == bShowExpressions)
		return;
	m_bShowExpressions = bShowExpressions;
	if (m_pContext)
		CreateSliders();
}

void CFacialSlidersCtrl::ClearSliders()
{
	m_bIgnoreSliderChange = true;
	clear();
	m_sliders.clear();
	m_bIgnoreSliderChange = false;
	m_draggedIndex = -1;
}

void CFacialSlidersCtrl::CreateSliders()
{
	ClearSliders();
	if (!m_pContext)
		return;

	std::vector<IFacialEffector*> effectors;
	if (m_bShowExpressions)
		m_pContext->GetAllEffectors(effectors, 0, EFE_TYPE_EXPRESSION);
	else
		m_pContext->GetAllEffectors(effectors, 0, EFE_TYPE_MORPH_TARGET);

	m_sliders.reserve(effectors.size());
	for (IFacialEffector* pEffector : effectors)
	{
		const int index = static_cast<int>(m_sliders.size());
		m_sliders.emplace_back();
		CreateSlider(index, pEffector);
	}
}

void CFacialSlidersCtrl::CreateSlider(int index, IFacialEffector* pEffector)
{
	SSliderInfo& sliderInfo = m_sliders[index];
	sliderInfo.pEffector = pEffector;
	sliderInfo.pItem = new QTreeWidgetItem(this);
	sliderInfo.pItem->setText(ColumnName, QString::fromUtf8(pEffector->GetName()));
	sliderInfo.pItem->setFlags(sliderInfo.pItem->flags() | Qt::ItemIsUserCheckable);
	sliderInfo.pItem->setCheckState(ColumnName, Qt::Unchecked);

	sliderInfo.pSlider = new QSlider(Qt::Horizontal, this);
	sliderInfo.pSlider->setRange(-SliderScale, SliderScale);
	sliderInfo.pSlider->setSingleStep(1);
	sliderInfo.pSlider->setPageStep(10);
	setItemWidget(sliderInfo.pItem, ColumnSlider, sliderInfo.pSlider);

	sliderInfo.pBalance = new QDoubleSpinBox(this);
	sliderInfo.pBalance->setRange(-1.0, 1.0);
	sliderInfo.pBalance->setDecimals(3);
	sliderInfo.pBalance->setSingleStep(0.01);
	setItemWidget(sliderInfo.pItem, ColumnBalance, sliderInfo.pBalance);

	connect(sliderInfo.pSlider, &QSlider::valueChanged, this, [this, index](int)
	{
		OnSliderChanged(index);
		if (m_pContext)
			m_pContext->SendEvent(EFD_EVENT_REDRAW_PREVIEW);
	});
	connect(sliderInfo.pBalance, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, [this, index](double)
	{
		OnSliderChanged(index);
	});

	UpdateSliderUI(index);
}

void CFacialSlidersCtrl::UpdateSliderUI(int index)
{
	if (index < 0 || index >= static_cast<int>(m_sliders.size()))
		return;

	SSliderInfo& sliderInfo = m_sliders[index];
	const float weight = static_cast<float>(sliderInfo.pSlider->value()) / SliderScale;
	const QColor color = sliderInfo.bEnabled
		? (weight < 0.0f ? QColor(255, 0, 0) : QColor(0, 160, 0))
		: palette().color(QPalette::Text);

	{
		const QSignalBlocker blocker(this);
		sliderInfo.pItem->setCheckState(ColumnName, sliderInfo.bEnabled ? Qt::Checked : Qt::Unchecked);
	}
	for (int column = 0; column < columnCount(); ++column)
		sliderInfo.pItem->setForeground(column, color);

	sliderInfo.pItem->setText(ColumnNumber, fabs(weight) > 0.001f ? QString::number(weight, 'f', 2) : QStringLiteral("0"));
}

void CFacialSlidersCtrl::OnSliderChanged(int index)
{
	if (m_bIgnoreSliderChange || index < 0 || index >= static_cast<int>(m_sliders.size()) || !m_pContext)
		return;

	SSliderInfo& changed = m_sliders[index];
	const float changedWeight = static_cast<float>(changed.pSlider->value()) / SliderScale;
	if ((fabs(changedWeight) > 0.00001f || fabs(changed.pBalance->value()) > 0.00001) && !changed.bEnabled)
		changed.bEnabled = true;
	UpdateSliderUI(index);

	std::vector<float> weights(m_sliders.size(), 0.0f);
	std::vector<float> balances(m_sliders.size(), 0.0f);
	for (size_t sliderIndex = 0; sliderIndex < m_sliders.size(); ++sliderIndex)
	{
		const SSliderInfo& sliderInfo = m_sliders[sliderIndex];
		if (sliderInfo.bEnabled)
		{
			weights[sliderIndex] = static_cast<float>(sliderInfo.pSlider->value()) / SliderScale;
			balances[sliderIndex] = static_cast<float>(sliderInfo.pBalance->value());
		}
	}

	if (!m_bShowExpressions)
	{
		m_pContext->SetFromSliders(weights, balances);
	}
	else if (m_pContext->pInstance && !m_sliders.empty())
	{
		std::vector<IFacialEffector*> effectors;
		effectors.reserve(m_sliders.size());
		for (const SSliderInfo& sliderInfo : m_sliders)
			effectors.push_back(sliderInfo.pEffector);
		m_pContext->pInstance->PreviewEffectors(effectors.data(), weights.data(), balances.data(), static_cast<int>(m_sliders.size()));
	}
}

void CFacialSlidersCtrl::OnItemChanged(QTreeWidgetItem* pItem, int column)
{
	if (m_bIgnoreSliderChange || column != ColumnName)
		return;

	const int index = indexOfTopLevelItem(pItem);
	if (index < 0 || index >= static_cast<int>(m_sliders.size()))
		return;

	SSliderInfo& sliderInfo = m_sliders[index];
	sliderInfo.bEnabled = pItem->checkState(ColumnName) == Qt::Checked;
	if (!sliderInfo.bEnabled)
	{
		const QSignalBlocker sliderBlocker(sliderInfo.pSlider);
		const QSignalBlocker balanceBlocker(sliderInfo.pBalance);
		sliderInfo.pSlider->setValue(0);
		sliderInfo.pBalance->setValue(0.0);
	}
	UpdateSliderUI(index);
	OnSliderChanged(index);
}

void CFacialSlidersCtrl::OnClearAll()
{
	bool anyChanged = false;
	m_bIgnoreSliderChange = true;
	for (int index = 0; index < static_cast<int>(m_sliders.size()); ++index)
	{
		SSliderInfo& sliderInfo = m_sliders[index];
		anyChanged |= sliderInfo.pSlider->value() != 0 || sliderInfo.pBalance->value() != 0.0;
		sliderInfo.pSlider->setValue(0);
		sliderInfo.pBalance->setValue(0.0);
		UpdateSliderUI(index);
	}
	m_bIgnoreSliderChange = false;
	if (anyChanged && !m_sliders.empty())
		OnSliderChanged(0);
}

void CFacialSlidersCtrl::SetMorphWeight(IFacialEffector* pEffector, float fWeight)
{
	for (int index = 0; index < static_cast<int>(m_sliders.size()); ++index)
	{
		SSliderInfo& sliderInfo = m_sliders[index];
		if (stricmp(sliderInfo.pEffector->GetName(), pEffector->GetName()) == 0)
		{
			{
				const QSignalBlocker sliderBlocker(sliderInfo.pSlider);
				const QSignalBlocker balanceBlocker(sliderInfo.pBalance);
				sliderInfo.pSlider->setValue(qRound(fWeight * SliderScale));
				sliderInfo.pBalance->setValue(0.0);
			}
			OnSliderChanged(index);
		}
	}
}

void CFacialSlidersCtrl::contextMenuEvent(QContextMenuEvent* pEvent)
{
	QMenu menu(this);
	QAction* pClearAction = menu.addAction(tr("Clear All"));
	if (menu.exec(pEvent->globalPos()) == pClearAction)
		OnClearAll();
}

void CFacialSlidersCtrl::mousePressEvent(QMouseEvent* pEvent)
{
	QTreeWidget::mousePressEvent(pEvent);
	if (pEvent->button() == Qt::LeftButton)
	{
		m_dragStartPosition = pEvent->pos();
		m_draggedIndex = indexOfTopLevelItem(itemAt(pEvent->pos()));
	}
}

void CFacialSlidersCtrl::mouseMoveEvent(QMouseEvent* pEvent)
{
	if ((pEvent->buttons() & Qt::LeftButton) && m_draggedIndex >= 0
		&& (pEvent->pos() - m_dragStartPosition).manhattanLength() >= QApplication::startDragDistance())
	{
		const int index = m_draggedIndex;
		m_draggedIndex = -1;
		if (index < static_cast<int>(m_sliders.size()) && m_sliders[index].pEffector)
		{
			QByteArray expressionName(m_sliders[index].pEffector->GetName());
			auto* pMimeData = new QMimeData();
			pMimeData->setData(kSlidersExpressionMimeType, expressionName);
			expressionName.append('\0');
			pMimeData->setData(kSlidersLegacyExpressionMimeType, expressionName);
			auto* pDrag = new QDrag(this);
			pDrag->setMimeData(pMimeData);
			pDrag->exec(Qt::CopyAction, Qt::CopyAction);
		}
		return;
	}
	QTreeWidget::mouseMoveEvent(pEvent);
}

void CFacialSlidersCtrl::OnFacialEdEvent(EFacialEdEvent event, IFacialEffector*, int, IFacialAnimChannel**)
{
	if (m_bShowExpressions && (event == EFD_EVENT_ADD || event == EFD_EVENT_REMOVE || event == EFD_EVENT_CHANGE_RELOAD))
		CreateSliders();
}
