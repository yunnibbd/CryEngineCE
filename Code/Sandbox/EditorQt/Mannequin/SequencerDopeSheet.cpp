// Copyright 2011-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "SequencerDopeSheet.h"

#include "FragmentTrack.h"
#include "MannPreferences.h"

#include <QLinearGradient>

CSequencerDopeSheet::CSequencerDopeSheet(QWidget* pParent)
	: CSequencerDopeSheetBase(pParent)
{
	m_leftOffset = 30;
	m_itemWidth = 1000;
}

void CSequencerDopeSheet::DrawTrack(int item, CSequencerCanvas* canvas, SSequencerRect& itemRect)
{
	SSequencerPen separator(0, 1, QColor(120, 120, 120));
	canvas->SelectObject(separator);
	canvas->MoveTo(itemRect.left, itemRect.bottom - 1);
	canvas->LineTo(itemRect.right, itemRect.bottom - 1);

	CSequencerTrack* track = GetTrack(item);
	if (!track)
	{
		if (CSequencerNode* node = GetNode(item); node && GetItem(item).paramId == 0)
			DrawNodeItem(node, canvas, itemRect);
		return;
	}

	SSequencerRect inner = itemRect;
	inner.left = max(itemRect.left, m_leftOffset - m_scrollOffset.x);
	inner.right = min(itemRect.right, m_scrollMax - m_scrollOffset.x + m_leftOffset * 2);
	const ColorB trackColor = track->GetColor();
	const QColor color(trackColor.r, trackColor.g, trackColor.b);
	if (IsSelectedItem(item))
		canvas->GradientFill(inner, color.lighter(115), color.darker(180));
	else
		canvas->FillSolidRect(inner, color);

	SSequencerRect outside = itemRect;
	outside.right = inner.left;
	canvas->GradientFill(outside, QColor(210, 210, 210), QColor(180, 180, 180));
	outside = itemRect;
	outside.left = inner.right;
	canvas->GradientFill(outside, QColor(210, 210, 210), QColor(180, 180, 180));

	Range timeRange = GetTimeRange(inner);
	DrawKeys(track, canvas, inner, timeRange, DRAW_BACKGROUND);
	DrawKeys(track, canvas, inner, timeRange, static_cast<EDSRenderFlags>(DRAW_HANDLES | DRAW_NAMES));
	DrawTicks(canvas, inner, timeRange);
}

void CSequencerDopeSheet::DrawKeys(CSequencerTrack* track, CSequencerCanvas* canvas, SSequencerRect& rect, Range&, EDSRenderFlags renderFlags)
{
	canvas->Painter().setFont(m_descriptionFont);
	const ESequencerParamType parameter = track->GetParameterType();
	const int keyCount = track->GetNumKeys();
	for (int key = 0; key < keyCount; ++key)
	{
		const float time = track->GetKeyTime(key);
		const int x = TimeToClient(time);
		if (x < rect.left - 10 || x > rect.right + 10)
			continue;
		const float duration = track->GetKeyDuration(key);
		const int endX = duration > 0.0f ? TimeToClient(min(time + duration, m_timeRange.end)) : x;
		const SKeyColour& keyColor = track->GetKeyColour(key);
		QColor color(keyColor.base[0], keyColor.base[1], keyColor.base[2]);
		if (track->IsKeySelected(key))
			color = color.lighter(145);

		if (renderFlags & DRAW_BACKGROUND)
		{
			if (duration > 0.0f)
			{
				SSequencerRect body(max(x, rect.left), rect.top + 2, min(endX, rect.right), rect.bottom - 1);
				if (!body.IsRectEmpty())
					canvas->GradientFill(body, color.lighter(120), color.darker(130));
			}
			SSequencerPen boundary(0, 1, color.darker(170));
			canvas->SelectObject(boundary);
			canvas->MoveTo(x, rect.top + 1);
			canvas->LineTo(x, rect.bottom - 1);
			if (duration > 0.0f)
			{
				canvas->MoveTo(endX, rect.top + 1);
				canvas->LineTo(endX, rect.bottom - 1);
			}
		}

		if (renderFlags & DRAW_HANDLES)
		{
			const QColor handleColor = track->CanEditKey(key) ? (track->IsKeySelected(key) ? QColor(40, 255, 80) : QColor(40, 40, 80)) : QColor(110, 110, 110);
			if (duration <= 0.0f)
			{
				const int centerY = (rect.top + rect.bottom) / 2;
				canvas->Triangle({ x, centerY - 6 }, { x + 6, centerY }, { x, centerY + 6 }, handleColor);
				canvas->Triangle({ x, centerY - 6 }, { x - 6, centerY }, { x, centerY + 6 }, handleColor);
			}
			for (int secondary = 1; secondary <= track->GetNumSecondarySelPts(key); ++secondary)
			{
				const int secondaryX = TimeToClient(track->GetSecondaryTime(key, secondary));
				canvas->Line(secondaryX, rect.top + 1, secondaryX, rect.bottom - 1, QColor(80, 100, 80));
			}
		}

		if (renderFlags & DRAW_NAMES)
		{
			const char* description = nullptr;
			float ignoredDuration = 0.0f;
			track->GetKeyInfo(key, description, ignoredDuration);
			if (description && *description)
			{
				int nextX = rect.right;
				const int nextKey = track->NextKeyByTime(key);
				if (nextKey >= 0 && nextKey < keyCount)
					nextX = TimeToClient(track->GetKeyTime(nextKey)) - 6;
				if (duration > 0.0f)
					nextX = min(nextX, endX);
				SSequencerRect textRect(max(rect.left, x) + 4, rect.top, max(max(rect.left, x) + 4, nextX), rect.bottom);
				canvas->SetTextColor(parameter == SEQUENCER_PARAM_ANIMLAYER ? QColor(0, 0, 50) : QColor(25, 25, 25));
				canvas->DrawText(description, static_cast<int>(strlen(description)), textRect, 0x00008000);
			}
		}
	}
}

int CSequencerDopeSheet::FirstKeyFromPoint(SSequencerPoint point, bool exact) const
{
	const int item = ItemFromPoint(point);
	CSequencerTrack* track = GetTrack(item);
	if (!track)
		return -1;
	const float start = TimeFromPointUnsnapped({ point.x - 4, point.y });
	const float end = TimeFromPointUnsnapped({ point.x + 4, point.y });
	for (int key = track->GetNumKeys() - 1; key >= 0; --key)
		if (track->GetKeyTime(key) >= start && track->GetKeyTime(key) <= end)
			return key;
	if (!exact)
		for (int key = track->GetNumKeys() - 1; key >= 0; --key)
			if (track->GetKeyTime(key) <= end && track->GetKeyTime(key) + track->GetKeyDuration(key) >= start)
				return key;
	return -1;
}

int CSequencerDopeSheet::LastKeyFromPoint(SSequencerPoint point, bool exact) const
{
	const int item = ItemFromPoint(point);
	CSequencerTrack* track = GetTrack(item);
	if (!track)
		return -1;
	const float start = TimeFromPointUnsnapped({ point.x - 4, point.y });
	const float end = TimeFromPointUnsnapped({ point.x + 4, point.y });
	for (int key = 0; key < track->GetNumKeys(); ++key)
		if (track->GetKeyTime(key) >= start && track->GetKeyTime(key) <= end)
			return key;
	if (!exact)
		for (int key = 0; key < track->GetNumKeys(); ++key)
			if (track->GetKeyTime(key) <= end && track->GetKeyTime(key) + track->GetKeyDuration(key) >= start)
				return key;
	return -1;
}

int CSequencerDopeSheet::NumKeysFromPoint(SSequencerPoint point) const
{
	const int item = ItemFromPoint(point);
	CSequencerTrack* track = GetTrack(item);
	if (!track)
		return 0;
	const float start = TimeFromPointUnsnapped({ point.x - 4, point.y });
	const float end = TimeFromPointUnsnapped({ point.x + 4, point.y });
	int count = 0;
	for (int key = 0; key < track->GetNumKeys(); ++key)
		count += track->GetKeyTime(key) >= start && track->GetKeyTime(key) <= end;
	return count;
}

void CSequencerDopeSheet::SelectKeys(const SSequencerRect& rect)
{
	SSequencerRect selection = rect;
	Range selectedTime = GetTimeRange(selection);
	for (int item = 0; item < GetCount(); ++item)
	{
		SSequencerRect itemRect;
		GetItemRect(item, itemRect);
		if (itemRect.bottom < rect.top || itemRect.top > rect.bottom)
			continue;
		CSequencerTrack* track = GetTrack(item);
		if (!track)
			continue;
		for (int key = 0; key < track->GetNumKeys(); ++key)
			if (selectedTime.IsInside(track->GetKeyTime(key)))
			{
				track->SelectKey(key, true);
				m_bAnySelected = true;
			}
	}
}

void CSequencerDopeSheet::DrawNodeItem(CSequencerNode* node, CSequencerCanvas* canvas, SSequencerRect& itemRect)
{
	SSequencerRect textRect = itemRect;
	textRect.left += 4;
	textRect.right -= 4;
	canvas->Painter().setFont(m_descriptionFont);
	canvas->SetTextColor(QColor(0, 0, 50));
	const string name = node->GetName();
	canvas->DrawText(name.c_str(), static_cast<int>(name.length()), textRect, 0x00008000);
}
