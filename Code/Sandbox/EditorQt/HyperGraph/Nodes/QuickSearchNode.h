// Copyright 2011-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include "HyperGraph/HyperGraphNode.h"

class CQuickSearchNode : public CHyperNode
{
public:
	enum
	{
		SCREEN_WIDTH = 300,
		SCREEN_EDIT_HEIGHT = 22,
		SCREEN_RESULT_HEIGHT = 24,
		SCREEN_COUNT_HEIGHT = 24,
		SCREEN_HEIGHT = SCREEN_EDIT_HEIGHT + SCREEN_RESULT_HEIGHT + SCREEN_COUNT_HEIGHT
	};

	static const char* GetClassType()
	{
		return "QuickSearch";
	}
	CQuickSearchNode();

	// CHyperNode
	void         Init() override                      {}
	CHyperNode*  Clone() override;

	virtual bool IsEditorSpecialNode() const override { return true; }
	virtual bool IsFlowNode() const override          { return false; }
	// ~CHyperNode

	void         SetSearchResultCount(int count)      { m_iSearchResultCount = count; }
	int          GetSearchResultCount() const         { return m_iSearchResultCount; }

	void         SetIndex(int index)                  { m_iIndex = index; }
	int          GetIndex() const                     { return m_iIndex; }

private:
	int m_iSearchResultCount;
	int m_iIndex;
};
