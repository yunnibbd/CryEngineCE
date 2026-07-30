// Copyright 2007-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include <Controls/EditorDialog.h>

class QCheckBox;
class QDoubleSpinBox;
class QLineEdit;

class CJoystickPropertiesDlg : public CEditorDialog
{
public:
	explicit CJoystickPropertiesDlg(QWidget* pParent = nullptr);

	void  SetChannelName(int axis, const string& channelName);
	void  SetChannelFlipped(int axis, bool flipped);
	bool  GetChannelFlipped(int axis) const;
	void  SetVideoScale(int axis, float offset);
	float GetVideoScale(int axis) const;
	void  SetVideoOffset(int axis, float offset);
	float GetVideoOffset(int axis) const;

	void  SetChannelEnabled(int axis, bool enabled);
	int   DoModal();

private:
	void LoadValues();
	void StoreValues();

	QLineEdit*      m_nameEdits[2];
	QDoubleSpinBox* m_scaleEdits[2];
	QCheckBox*      m_flippedButtons[2];
	QDoubleSpinBox* m_offsetEdits[2];

	string m_names[2];
	float  m_scales[2];
	bool   m_flippeds[2];
	float  m_offsets[2];
	bool   m_enableds[2];
};
