// Copyright 2013-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include <Controls/EditorDialog.h>
#include "MannequinBase.h"
#include "Controls/PropertiesPanel.h"
#include "Objects/EntityScript.h"

class QComboBox;

class CMannTransitionSettingsDlg : public CEditorDialog
{
public:
	CMannTransitionSettingsDlg(const string& windowCaption, FragmentID& fromFragID, FragmentID& toFragID,
	                           SFragTagState& fromFragTag, SFragTagState& toFragTag, QWidget* pParent = nullptr);
	int DoModal();

private:
	void Accept();
	void UpdateFragmentIDs();
	void PopulateControls();
	void PopulateComboBoxes();
	void PopulateTagPanels();

	FragmentID&   m_IDFrom;
	FragmentID&   m_IDTo;
	SFragTagState& m_TagsFrom;
	SFragTagState& m_TagsTo;
	QComboBox*    m_pFromComboBox;
	QComboBox*    m_pToComboBox;
	CPropertiesPanel m_tagsFromPanel;
	TSmartPtr<CVarBlock> m_tagFromVars;
	CTagControl          m_tagFromControls;
	CTagControl          m_tagFromFragControls;
	CPropertiesPanel     m_tagsToPanel;
	TSmartPtr<CVarBlock> m_tagToVars;
	CTagControl          m_tagToControls;
	CTagControl          m_tagToFragControls;
};
