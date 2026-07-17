// Copyright 2004-2021 Crytek GmbH / Crytek Group. All rights reserved.
#pragma once

#include "EditorCommonAPI.h"
#include "LevelEditor/Tools/EditTool.h"
struct IPickObjectCallback;

class EDITOR_COMMON_API CPickObjectTool : public CEditTool
{
public:

	explicit CPickObjectTool(IPickObjectCallback* callback);

	//! If set to true, pick tool will not stop picking after first pick.
	void SetMultiplePicks(bool bEnable) { m_bMultiPick = bEnable; }

	// Overrides from CEditTool
	virtual string GetDisplayName() const override { return "Pick Object"; }
	bool           MouseCallback(CViewport* view, EMouseEvent event, POINT& point, int flags);

	virtual void   Display(SDisplayContext& dc)                                          {}
	virtual bool   OnKeyDown(CViewport* view, uint32 nChar, uint32 nRepCnt, uint32 nFlags);
	virtual bool   OnKeyUp(CViewport* view, uint32 nChar, uint32 nRepCnt, uint32 nFlags) { return false; }

protected:
	virtual ~CPickObjectTool();
	// Delete itself.
	void DeleteThis() { delete this; }

private:
	bool IsRelevant(CBaseObject* obj);

	//! Object that requested pick.
	IPickObjectCallback* m_callback;

	bool           m_bMultiPick;
};
