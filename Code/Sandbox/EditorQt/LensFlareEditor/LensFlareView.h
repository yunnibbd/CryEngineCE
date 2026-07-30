// Copyright 2012-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include "ILensFlareListener.h"
#include "QT/Widgets/QPreviewWidget.h"

struct IVariable;

class CLensFlareView : public QPreviewWidget, public ILensFlareChangeItemListener, public ILensFlareChangeElementListener
{
public:
	explicit CLensFlareView(QWidget* pParent = nullptr);
	~CLensFlareView() override;

	void OnInternalVariableChange(IVariable* pVar);
	void OnEditorNotifyEvent(EEditorNotifyEvent event) override;

protected:
	void RenderObject(IMaterial* pMaterial, const SRenderingPassInfo& passInfo) override;

	void OnLensFlareChangeItem(CLensFlareItem* pLensFlareItem);
	void OnLensFlareDeleteItem(CLensFlareItem* pLensFlareItem);
	void OnLensFlareChangeElement(CLensFlareElement* pLensFlareElement);

	void mousePressEvent(QMouseEvent* pEvent) override;
	void mouseReleaseEvent(QMouseEvent* pEvent) override;
	void mouseMoveEvent(QMouseEvent* pEvent) override;
	void resizeEvent(QResizeEvent* pEvent) override;

private:
	QPoint                     m_prevPoint;
	Vec3                       m_InitCameraPos;

	_smart_ptr<CMaterial>      m_pLensFlareMaterial;
	_smart_ptr<CLensFlareItem> m_pLensFlareItem;
};
