// Copyright 2011-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include "SequencerKeyPropertiesDlg.h"

struct IAnimationDatabase;
struct SMannequinContexts;

class SequencerKeys;
class CMannKeyPropertiesDlgFE : public CSequencerKeyPropertiesDlg
{
public:
	CMannKeyPropertiesDlgFE();

	//////////////////////////////////////////////////////////////////////////
	// ISequencerEventsListener interface implementation
	//////////////////////////////////////////////////////////////////////////
	virtual void OnKeySelectionChange();
	//////////////////////////////////////////////////////////////////////////

	void ForceUpdate()
	{
		m_forceUpdate = true;
	}

	void OnUpdate();

	void RedrawProps();

	void RepopulateUI(CSequencerKeyUIControls* controls);

	SMannequinContexts* m_contexts;

protected:
	int  m_lastPropertyType;
	bool m_forceUpdate;
};
