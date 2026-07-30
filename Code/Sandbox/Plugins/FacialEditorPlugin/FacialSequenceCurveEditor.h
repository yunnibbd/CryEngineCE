// Copyright 2005-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include <CurveEditor.h>
#include <CurveEditorContent.h>

#include <QColor>
#include <QWidget>
#include <functional>

struct ISplineInterpolator;

class CFacialSequenceCurveEditor final : public QWidget
{
public:
	explicit CFacialSequenceCurveEditor(QWidget* pParent = nullptr);

	void AddSpline(ISplineInterpolator* pSpline, ISplineInterpolator* pBackupSpline, const QColor& color);
	void RemoveAllSplines();
	void SplinesChanged();
	void StoreUndo();
	void SetTimeRange(const Range& range);
	void SetValueRange(const Range& range);
	void SetTimeMarker(float time);
	float GetTimeMarker() const;
	Range GetVisibleTimeRange() const;
	void FitSplineToViewWidth();
	void FitSplineToViewHeight();
	void SelectAll();
	void RemoveSelectedKeyTimes();
	void KeyAll();
	void ZeroAll();
	void OnUserCommand(unsigned commandId);

	bool IsSnapTime() const { return m_snapTime; }
	bool IsSnapValue() const { return m_snapValue; }
	bool GetControlAmplitude() const { return m_controlAmplitude; }
	void SetControlAmplitude(bool enabled) { m_controlAmplitude = enabled; }

	void SetStoreUndoCallback(std::function<void()> callback) { m_storeUndoCallback = std::move(callback); }
	void SetChangedCallback(std::function<void()> callback) { m_changedCallback = std::move(callback); }
	void SetScrubCallback(std::function<void(float)> callback) { m_scrubCallback = std::move(callback); }
	void SetZoomCallback(std::function<void()> callback) { m_zoomCallback = std::move(callback); }

	CCurveEditor& GetEditor() { return m_editor; }
	explicit operator bool() const { return true; }
	void RedrawWindow() { update(); }
	void RedrawWindowAroundMarker() { update(); }

private:
	void ApplyContent();
	void ReloadContent();
	void InsertCurrentValues(bool zeroValues);

	SCurveEditorContent m_content;
	CCurveEditor         m_editor;
	std::function<void()> m_storeUndoCallback;
	std::function<void()> m_changedCallback;
	std::function<void(float)> m_scrubCallback;
	std::function<void()> m_zoomCallback;
	bool m_snapTime = true;
	bool m_snapValue = false;
	bool m_controlAmplitude = false;
};
