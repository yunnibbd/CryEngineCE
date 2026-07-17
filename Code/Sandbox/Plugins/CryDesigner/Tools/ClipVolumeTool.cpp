// Copyright 2015-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "ClipVolumeTool.h"
#include "Core/Helper.h"
#include "Tools/AreaSolidTool.h"
#include "Tools/BaseTool.h"
#include "ToolFactory.h"
#include "Objects/ClipVolumeObject.h"
#include "DesignerSession.h"

#include <LevelEditor/Tools/EditToolClassDesc.h>

namespace Designer
{

// General clip volume tool. Used for editing clip volumes


class ClipVolumeTool_ClassDesc : public TEditToolClassDesc<ClipVolumeTool>
{
	ESystemClassID SystemClassID()   { return ESYSTEM_CLASS_EDITTOOL; }
	const char*    ClassName()       { return "EditTool.ClipVolumeTool"; }
	const char*    Category()        { return "Brush"; }
};

REGISTER_CLASS_DESC(ClipVolumeTool_ClassDesc);

ClipVolumeTool::ClipVolumeTool()
	: DesignerEditor()
{
	m_Tool = eDesigner_Box;
}

bool ClipVolumeTool::OnKeyDown(CViewport* pView, uint32 nChar, uint32 nRepCnt, uint32 nFlags)
{
	if (nChar == Qt::Key_Delete)
		return false;

	if (nChar == Qt::Key_Escape)
	{
		if (IsSelectElementMode(m_Tool))
		{
			LeaveCurrentTool();
			return false;
		}
		else if (m_Tool == eDesigner_Pivot)
		{
			SwitchToSelectTool();
			return true;
		}
	}

	BaseTool* pTool = GetTool(m_Tool);
	if (pTool == NULL)
		return false;

	if (pTool->OnKeyDown(pView, nChar, nRepCnt, nFlags))
	{
		if (nChar == Qt::Key_Escape)
		{
			// Release the current tool by ending the current session
			DesignerSession::GetInstance()->EndSession();
		}
		return true;
	}

	return false;
}

// Clip Volume creation tool


class CreateClipVolumeTool_ClassDesc : public TEditToolClassDesc<CreateClipVolumeTool>
{
	ESystemClassID SystemClassID() { return ESYSTEM_CLASS_EDITTOOL; }
	const char*    ClassName() { return "EditTool.CreateClipVolumeTool"; }
	const char*    Category() { return "Object"; }

};

REGISTER_CLASS_DESC(CreateClipVolumeTool_ClassDesc);

CreateClipVolumeTool::CreateClipVolumeTool()
{
	StartCreation("ClipVolume");
}

}
