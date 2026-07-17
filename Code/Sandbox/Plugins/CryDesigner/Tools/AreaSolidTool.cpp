// Copyright 2015-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "AreaSolidTool.h"
#include "Objects/AreaSolidObject.h"
#include "Tools/BaseTool.h"
#include "ToolFactory.h"

#include <LevelEditor/Tools/EditToolClassDesc.h>

namespace Designer
{

// General area solid tool. Used for editing area solids


class AreaSolidTool_ClassDesc : public TEditToolClassDesc<AreaSolidTool>
{
	virtual ESystemClassID SystemClassID() override   { return ESYSTEM_CLASS_EDITTOOL; }
	virtual const char*    ClassName() override       { return "EditTool.AreaSolidTool"; }
	virtual const char*    Category() override        { return "Brush"; }
};

REGISTER_CLASS_DESC(AreaSolidTool_ClassDesc);

AreaSolidTool::AreaSolidTool()
	: DesignerEditor()
{
	m_Tool = eDesigner_Box;
}

bool AreaSolidTool::OnKeyDown(CViewport* pView, uint32 nChar, uint32 nRepCnt, uint32 nFlags)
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
	if (pTool == nullptr)
		return false;

	if (pTool->OnKeyDown(pView, nChar, nRepCnt, nFlags))
	{
		if (nChar == Qt::Key_Escape)
		{
			GetIEditor()->GetLevelEditorSharedState()->SetEditTool(nullptr);
		}
		return true;
	}

	return false;
}

// Area Solid creation tool


class CreateAreaSolidTool_ClassDesc : public TEditToolClassDesc<CreateAreaSolidTool>
{
	virtual ESystemClassID SystemClassID() override { return ESYSTEM_CLASS_EDITTOOL; }
	virtual const char*    ClassName() override { return "EditTool.CreateAreaSolidTool"; }
	virtual const char*    Category() override { return "Object"; }
};

REGISTER_CLASS_DESC(CreateAreaSolidTool_ClassDesc);

CreateAreaSolidTool::CreateAreaSolidTool()
{
	StartCreation("AreaSolid");
}

} // namespace Designer
