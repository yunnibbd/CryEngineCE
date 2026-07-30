// Copyright 2011-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include "SequencerDopeSheetBase.h"

class CSequencerDopeSheet : public CSequencerDopeSheetBase
{
public:
	explicit CSequencerDopeSheet(QWidget* pParent = nullptr);
	~CSequencerDopeSheet() override = default;

protected:
	void DrawTrack(int item, CSequencerCanvas* canvas, SSequencerRect& itemRect) override;
	void DrawKeys(CSequencerTrack* track, CSequencerCanvas* canvas, SSequencerRect& rect, Range& timeRange, EDSRenderFlags renderFlags) override;
	void DrawNodeItem(CSequencerNode* node, CSequencerCanvas* canvas, SSequencerRect& itemRect);
	int FirstKeyFromPoint(SSequencerPoint point, bool exact = false) const override;
	int LastKeyFromPoint(SSequencerPoint point, bool exact = false) const override;
	void SelectKeys(const SSequencerRect& rect) override;
	int NumKeysFromPoint(SSequencerPoint point) const;
};
