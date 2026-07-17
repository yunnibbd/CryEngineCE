// Copyright 2015-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include "DesignerEditor.h"

namespace Designer
{
class AreaSolidTool : public DesignerEditor
{
public:
	AreaSolidTool();
	virtual string      GetDisplayName() const override { return "Area Solid"; }
	virtual bool        OnKeyDown(CViewport* view, uint32 nChar, uint32 nRepCnt, uint32 nFlags) override;
};

class CreateAreaSolidTool final : public AreaSolidTool
{
public:

	CreateAreaSolidTool();
};

} // namespace Designer
