// Copyright 2006-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include <QWidget>

class CModelViewport;
class CFacialPreviewDialog;
class CFacialEdContext;
class QVarBlockPropertyTree;
class QWheelEvent;

class CFacialPreviewOptionsDialog : public QWidget
{
public:
	explicit CFacialPreviewOptionsDialog(QWidget* pParent = nullptr);
	~CFacialPreviewOptionsDialog() override;

	void SetViewport(CFacialPreviewDialog* pPreviewDialog);
	void SetContext(CFacialEdContext* pContext);

protected:
	void wheelEvent(QWheelEvent* pEvent) override;

private:
	QVarBlockPropertyTree* m_pPropertyTree;
	CModelViewport*       m_pModelViewportCE;
	CFacialPreviewDialog* m_pPreviewDialog;
	CFacialEdContext*     m_pContext;
};
