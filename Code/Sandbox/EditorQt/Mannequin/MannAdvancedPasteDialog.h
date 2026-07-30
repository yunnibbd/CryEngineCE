// Copyright 2014-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include <Controls/EditorDialog.h>
#include <ICryMannequin.h>
#include "Controls/TagSelectionControl.h"

class CMannAdvancedPasteDialog : public CEditorDialog
{
public:
	CMannAdvancedPasteDialog(const IAnimationDatabase& animDB, FragmentID fragmentID, const SFragTagState& tagState);
	int DoModal();

	SFragTagState GetTagState() const { return m_tagState; }

private:
	const IAnimationDatabase& m_database;
	const FragmentID          m_fragmentID;
	SFragTagState             m_tagState;
	CTagSelectionControl      m_globalTagsSelectionControl;
	CTagSelectionControl      m_fragTagsSelectionControl;
};
