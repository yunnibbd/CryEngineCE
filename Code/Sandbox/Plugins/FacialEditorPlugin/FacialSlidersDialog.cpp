// Copyright 2005-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "FacialSlidersDialog.h"

#include <QPushButton>
#include <QTabWidget>
#include <QVBoxLayout>
#include <QWheelEvent>

namespace
{
enum
{
	FACIAL_TAB_MORPH_TARGETS = 0,
	FACIAL_TAB_ALL_EFFECTORS = 1
};
}

CFacialSlidersDialog::CFacialSlidersDialog(QWidget* pParent)
	: QWidget(pParent)
	, m_slidersCtrl{ nullptr, nullptr }
	, m_pTabs(new QTabWidget(this))
	, m_pContext(nullptr)
{
	auto* pClearButton = new QPushButton(tr("Clear All"), this);
	connect(pClearButton, &QPushButton::clicked, this, &CFacialSlidersDialog::ClearCurrentSliders);

	for (int index = 0; index < 2; ++index)
	{
		m_slidersCtrl[index] = new CFacialSlidersCtrl(m_pTabs);
	}
	m_slidersCtrl[FACIAL_TAB_ALL_EFFECTORS]->SetShowExpressions(true);
	m_pTabs->addTab(m_slidersCtrl[FACIAL_TAB_MORPH_TARGETS], tr("Morph Targets"));
	m_pTabs->addTab(m_slidersCtrl[FACIAL_TAB_ALL_EFFECTORS], tr("All Effectors"));

	auto* pLayout = new QVBoxLayout(this);
	pLayout->setContentsMargins(0, 0, 0, 0);
	pLayout->addWidget(pClearButton, 0, Qt::AlignLeft);
	pLayout->addWidget(m_pTabs, 1);
}

void CFacialSlidersDialog::SetContext(CFacialEdContext* pContext)
{
	CRY_ASSERT(pContext);
	m_pContext = pContext;
	m_slidersCtrl[FACIAL_TAB_MORPH_TARGETS]->SetContext(pContext);
	m_slidersCtrl[FACIAL_TAB_ALL_EFFECTORS]->SetContext(pContext);
}

void CFacialSlidersDialog::SetMorphWeight(IFacialEffector* pEffector, float fWeight)
{
	m_pTabs->setCurrentIndex(FACIAL_TAB_MORPH_TARGETS);
	m_slidersCtrl[FACIAL_TAB_MORPH_TARGETS]->SetMorphWeight(pEffector, fWeight);
}

void CFacialSlidersDialog::ClearAllMorphs()
{
	m_pTabs->setCurrentIndex(FACIAL_TAB_MORPH_TARGETS);
	m_slidersCtrl[FACIAL_TAB_MORPH_TARGETS]->OnClearAll();
}

void CFacialSlidersDialog::ClearCurrentSliders()
{
	const int index = m_pTabs->currentIndex();
	if (index >= 0 && index < 2)
		m_slidersCtrl[index]->OnClearAll();
}

void CFacialSlidersDialog::wheelEvent(QWheelEvent* pEvent)
{
	if (m_pContext)
	{
		const CFacialEdContext::MoveToKeyDirection direction = pEvent->angleDelta().y() < 0
			? CFacialEdContext::MoveToKeyDirectionBackward
			: CFacialEdContext::MoveToKeyDirectionForward;
		m_pContext->MoveToFrame(direction);
	}
	pEvent->accept();
}
