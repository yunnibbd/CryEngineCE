// Copyright 2012-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include <Cry3DEngine/I3DEngine.h>
#include "LensFlareView.h"
#include "LensFlareItem.h"
#include "LensFlareEditor.h"

#include <Material/MaterialManager.h>
#include <Objects/EntityObject.h>

#include <Cry3DEngine/I3DEngine.h>
#include <Cry3DEngine/ITimeOfDay.h>
#include <QMouseEvent>
#include <QResizeEvent>

CLensFlareView::CLensFlareView(QWidget* pParent)
	: QPreviewWidget(QString(), pParent)
{
	CLensFlareEditor::GetLensFlareEditor()->RegisterLensFlareItemChangeListener(this);
	SetClearColor(Qt::black);
	SetGrid(false);
	SetAxis(false);
	EnableUpdate(true);
	m_pLensFlareMaterial = GetIEditorImpl()->GetMaterialManager()->LoadMaterial(CEntityObject::s_LensFlareMaterialName);
	m_InitCameraPos = m_camera.GetPosition();
	gEnv->p3DEngine->GetTimeOfDay()->Update();
}

CLensFlareView::~CLensFlareView()
{
	if (CLensFlareEditor* pEditor = CLensFlareEditor::GetLensFlareEditor())
		pEditor->UnregisterLensFlareItemChangeListener(this);
}

void CLensFlareView::RenderObject(IMaterial*, const SRenderingPassInfo& passInfo)
{
	if (m_pLensFlareItem)
	{
		IOpticsElementBasePtr pOptics = m_pLensFlareItem->GetOptics();
		if (pOptics && m_pLensFlareMaterial)
		{
			IMaterial* pMaterial = m_pLensFlareMaterial->GetMatInfo();
			if (pMaterial)
			{
				SShaderItem& shaderItem = pMaterial->GetShaderItem();
				
				SLensFlareRenderParam param(&m_camera, shaderItem.m_pShader, passInfo.GetRenderView());
				pOptics->RenderPreview(&param, Vec3(ZERO));
				return;
			}
		}
	}

	// render empty frame in case no preview was generated
	gEnv->pRenderer->FillFrame(Clr_Empty);
}

void CLensFlareView::OnLensFlareChangeItem(CLensFlareItem* pLensFlareItem)
{
	if (m_pLensFlareItem != pLensFlareItem)
	{
		m_pLensFlareItem = pLensFlareItem;
		IdleUpdate(true);
		m_bHaveAnythingToRender = m_pLensFlareItem != NULL;
	}
}

void CLensFlareView::OnLensFlareDeleteItem(CLensFlareItem* pLensFlareItem)
{
	if (m_pLensFlareItem == pLensFlareItem)
	{
		m_pLensFlareItem = NULL;
		IdleUpdate(true);
		m_bHaveAnythingToRender = false;
	}
}

void CLensFlareView::mouseMoveEvent(QMouseEvent* pEvent)
{
	if (pEvent->buttons() & Qt::MiddleButton)
	{
		const QPoint point = pEvent->pos();
		float dx = static_cast<float>(point.x() - m_prevPoint.x()) * 0.1f;
		float dy = static_cast<float>(point.y() - m_prevPoint.y()) * 0.1f;

		if (fabs(dx) > 0.001f || fabs(dy) > 0.001f)
		{
			Vec3 ydir = m_camera.GetMatrix().GetColumn2().GetNormalized();
			Vec3 xdir = m_camera.GetMatrix().GetColumn0().GetNormalized();
			Vec3 currentPos = m_camera.GetPosition();
			m_camera.SetPosition(currentPos + xdir * dx - ydir * dy);
			IdleUpdate(true);
		}

		m_prevPoint = point;
		pEvent->accept();
		return;
	}
	QPreviewWidget::mouseMoveEvent(pEvent);
}

void CLensFlareView::mousePressEvent(QMouseEvent* pEvent)
{
	if (pEvent->button() == Qt::MiddleButton || pEvent->button() == Qt::RightButton)
	{
		m_prevPoint = pEvent->pos();
		pEvent->accept();
		return;
	}
	QPreviewWidget::mousePressEvent(pEvent);
}

void CLensFlareView::mouseReleaseEvent(QMouseEvent* pEvent)
{
	if (pEvent->button() == Qt::RightButton)
	{
		m_camera.SetPosition(m_InitCameraPos);
		IdleUpdate(true);
		pEvent->accept();
		return;
	}
	if (pEvent->button() == Qt::MiddleButton)
	{
		pEvent->accept();
		return;
	}
	QPreviewWidget::mouseReleaseEvent(pEvent);
}

void CLensFlareView::OnInternalVariableChange(IVariable* pVar)
{
	IdleUpdate(true);
}

void CLensFlareView::OnLensFlareChangeElement(CLensFlareElement* pLensFlareElement)
{
	IdleUpdate(true);
}

void CLensFlareView::OnEditorNotifyEvent(EEditorNotifyEvent event)
{
	switch (event)
	{
	case eNotify_OnClearLevelContents:
		ReleaseObject();
		break;
	}
}

void CLensFlareView::resizeEvent(QResizeEvent* pEvent)
{
	QPreviewWidget::resizeEvent(pEvent);
	IdleUpdate(true);
}
