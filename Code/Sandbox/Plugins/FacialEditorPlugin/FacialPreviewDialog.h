// Copyright 2005-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include "FacialEdContext.h"
#include "Util/Variable.h"

#include <QWidget>

class CModelViewport;
class CModelViewportFE;
class CVarObject;
class QWheelEvent;

enum EyeType
{
	EYE_LEFT,
	EYE_RIGHT
};

class CFacialPreviewDialog : public QWidget, public IFacialEdListener
{
public:
	explicit CFacialPreviewDialog(QWidget* pParent = nullptr);
	~CFacialPreviewDialog() override;

	void            SetContext(CFacialEdContext* pContext);
	void            RedrawPreview();
	CModelViewport* GetViewport();
	CVarObject*     GetVarObject() { return &m_vars; }

	void SetForcedNeckRotation(const Quat& rotation);
	void SetForcedEyeRotation(const Quat& rotation, EyeType eye);
	void SetAnimateCamera(bool bAnimateCamera);
	bool GetAnimateCamera() const;

protected:
	void wheelEvent(QWheelEvent* pEvent) override;

private:
	void OnFacialEdEvent(EFacialEdEvent event, IFacialEffector* pEffector, int nChannelCount, IFacialAnimChannel** ppChannels) override;
	void OnCenterOnHead();
	void OnLookIKChanged(IVariable* var);
	void OnLookIKEyesOnlyChanged(IVariable* var);
	void OnShowEyeVectorsChanged(IVariable* var);
	void OnLookIKOffsetChanged(IVariable* var);
	void OnProceduralAnimationChanged(IVariable* var);

	CModelViewportFE* m_pModelViewport;
	CFacialEdContext* m_pContext;

	CVariable<bool>  m_bLookIK;
	CVariable<bool>  m_bLookIKEyesOnly;
	CVariable<bool>  m_bShowEyeVectors;
	CVariable<float> m_fLookIKOffsetX;
	CVariable<float> m_fLookIKOffsetY;
	CVariable<bool>  m_bProceduralAnimation;
	CVarObject       m_vars;
};
