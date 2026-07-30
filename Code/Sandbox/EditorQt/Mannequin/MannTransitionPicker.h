// Copyright 2013-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include "MannequinBase.h"
#include <Controls/EditorDialog.h>

class QComboBox;

class CMannTransitionPickerDlg : public CEditorDialog
{
public:
	CMannTransitionPickerDlg(FragmentID& fromFragID, FragmentID& toFragID,
	                         SFragTagState& fromFragTag, SFragTagState& toFragTag,
	                         QWidget* pParent = nullptr);

	int DoModal();

private:
	void PopulateComboBoxes();
	void AcceptSelection();
	FragmentID SelectedFragmentId(const QComboBox* pComboBox) const;

	FragmentID& m_IDFrom;
	FragmentID& m_IDTo;
	SFragTagState& m_TagsFrom;
	SFragTagState& m_TagsTo;
	QComboBox* m_pFromComboBox;
	QComboBox* m_pToComboBox;
};
