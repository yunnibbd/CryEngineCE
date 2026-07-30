// Copyright 2006-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "stdafx.h"
#include "FacialPreviewOptionsDialog.h"
#include "FacialPreviewDialog.h"
#include "FacialEdContext.h"
#include "../../EditorQt/QT/Widgets/QVarBlockPropertyTree.h"

#include <QVBoxLayout>
#include <QWheelEvent>

CFacialPreviewOptionsDialog::CFacialPreviewOptionsDialog(QWidget* pParent)
	: QWidget(pParent)
	, m_pPropertyTree(new QVarBlockPropertyTree(this))
	, m_pModelViewportCE(nullptr)
	, m_pPreviewDialog(nullptr)
	, m_pContext(nullptr)
{
	auto* pLayout = new QVBoxLayout(this);
	pLayout->setContentsMargins(0, 0, 0, 0);
	pLayout->addWidget(m_pPropertyTree);
}

CFacialPreviewOptionsDialog::~CFacialPreviewOptionsDialog() = default;

void CFacialPreviewOptionsDialog::SetViewport(CFacialPreviewDialog* pPreviewDialog)
{
	m_pPreviewDialog = pPreviewDialog;
	m_pModelViewportCE = m_pPreviewDialog ? m_pPreviewDialog->GetViewport() : nullptr;
	m_pPropertyTree->Clear();
	if (m_pPreviewDialog)
	{
		m_pPropertyTree->SetVarBlock(m_pPreviewDialog->GetVarObject());
		m_pPropertyTree->expandAll();
	}
}

void CFacialPreviewOptionsDialog::wheelEvent(QWheelEvent* pEvent)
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

void CFacialPreviewOptionsDialog::SetContext(CFacialEdContext* pContext)
{
	m_pContext = pContext;
}
