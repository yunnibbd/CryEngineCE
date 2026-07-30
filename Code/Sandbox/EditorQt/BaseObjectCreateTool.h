// Copyright 2016-2021 Crytek GmbH / Crytek Group. All rights reserved.
#pragma once

#include "LevelEditor/Tools/EditTool.h"
#include <EditorGeometry.h>

class QMimeData;

class CBaseObjectCreateTool : public CEditTool
{

public:
	CBaseObjectCreateTool();
	virtual ~CBaseObjectCreateTool();

public:
	// Overides from CEditTool
	virtual bool MouseCallback(CViewport* pView, EMouseEvent eventId, POINT& point, int flags) override;
	virtual bool OnDragEvent(CViewport* pView, EDragEvent eventId, QEvent* pEvent, uint32 flags) override;
	virtual bool OnKeyDown(CViewport* pView, uint32 key, uint32 repCnt, uint32 flags) override;

private:
	virtual int  ObjectMouseCallback(CViewport* pView, EMouseEvent eventId, const POINT& point, uint32 flags) = 0;

	virtual bool CanStartCreation() = 0;
	// Has view and click point parameter to calculate a start location for the newly created object
	virtual void StartCreation(CViewport* pView = nullptr, const SEditorPoint& point = SEditorPoint()) = 0;
	virtual void FinishObjectCreation() = 0;
	virtual void CancelCreation(bool clear = true) = 0;
	virtual bool IsValidDragData(const QMimeData* pData, bool acceptValue) = 0;
	virtual bool ObjectWasCreated() const = 0;

	virtual void FinishCreation(bool restart, CViewport* pView = nullptr, const SEditorPoint& point = SEditorPoint());
};
