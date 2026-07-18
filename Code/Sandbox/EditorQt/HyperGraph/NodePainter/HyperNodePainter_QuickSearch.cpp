// Copyright 2011-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "HyperNodePainter_QuickSearch.h"

#include "HyperGraph/Nodes/QuickSearchNode.h"
#include "HyperGraph/HyperGraph.h"

void CHyperNodePainter_QuickSearch::Paint(CHyperNode* pNode, CDisplayList* pList)
{
	float viewZoom = 1.0f;
	if (pNode->GetGraph())
		viewZoom = static_cast<CHyperGraph*>(pNode->GetGraph())->GetViewZoom();
	if (viewZoom <= 0.0f)
		viewZoom = 1.0f;
	const float inverseZoom = 1.0f / viewZoom;

	const float width = CQuickSearchNode::SCREEN_WIDTH * inverseZoom;
	const float height = CQuickSearchNode::SCREEN_HEIGHT * inverseZoom;

	pList->Add<CDisplayRectangle>()
	  ->SetHitEvent(eSOID_Title)
	  ->SetRect(Gdiplus::RectF(0.0f, 0.0f, width, height));
}
