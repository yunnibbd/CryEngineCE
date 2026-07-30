// Copyright 2005-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "FacialSequenceCurveEditor.h"
#include "Resource.h"

#include <CryMath/ISplines.h>
#include <QVBoxLayout>

CFacialSequenceCurveEditor::CFacialSequenceCurveEditor(QWidget* pParent)
	: QWidget(pParent)
	, m_editor(this)
{
	auto* pLayout = new QVBoxLayout(this);
	pLayout->setContentsMargins(0, 0, 0, 0);
	pLayout->addWidget(&m_editor);

	m_editor.SetContent(&m_content);
	m_editor.SetFrameRate(SAnimTime::eFrameRate_30fps);
	m_editor.SetRulerVisible(true);
	m_editor.SetTimeSliderVisible(true);
	m_editor.SetGridVisible(true);
	m_editor.SetHandlesVisible(true);
	m_editor.SetTimeSnapping(true);
	m_editor.SetValueRange(-1.0f, 1.0f, CCurveEditor::ELimit::Clamp);

	QObject::connect(&m_editor, &CCurveEditor::SignalContentAboutToBeChanged, [this]() { StoreUndo(); });
	QObject::connect(&m_editor, &CCurveEditor::SignalContentChanging, [this]()
	{
		ApplyContent();
		if (m_changedCallback)
			m_changedCallback();
	});
	QObject::connect(&m_editor, &CCurveEditor::SignalContentChanged, [this]()
	{
		ApplyContent();
		if (m_changedCallback)
			m_changedCallback();
	});
	QObject::connect(&m_editor, &CCurveEditor::SignalScrub, [this]()
	{
		if (m_scrubCallback)
			m_scrubCallback(GetTimeMarker());
	});
	QObject::connect(&m_editor, &CCurveEditor::SignalZoom, [this]()
	{
		if (m_zoomCallback)
			m_zoomCallback();
	});
	QObject::connect(&m_editor, &CCurveEditor::SignalPan, [this]()
	{
		if (m_zoomCallback)
			m_zoomCallback();
	});
}

void CFacialSequenceCurveEditor::AddSpline(ISplineInterpolator* pSpline, ISplineInterpolator*, const QColor& color)
{
	if (!pSpline)
		return;

	m_content.m_curves.emplace_back();
	SCurveEditorCurve& curve = m_content.m_curves.back();
	curve.FromSpline(*pSpline);
	curve.m_externData = pSpline;
	curve.m_color = ColorB(color.red(), color.green(), color.blue(), color.alpha());
	m_editor.update();
}

void CFacialSequenceCurveEditor::RemoveAllSplines()
{
	m_content.m_curves.clear();
	m_editor.update();
}

void CFacialSequenceCurveEditor::SplinesChanged()
{
	ReloadContent();
}

void CFacialSequenceCurveEditor::StoreUndo()
{
	if (m_storeUndoCallback)
		m_storeUndoCallback();
}

void CFacialSequenceCurveEditor::SetTimeRange(const Range& range)
{
	m_editor.SetTimeRange(SAnimTime(range.start), SAnimTime(range.end), CCurveEditor::ELimit::Clamp);
}

void CFacialSequenceCurveEditor::SetValueRange(const Range& range)
{
	m_editor.SetValueRange(range.start, range.end, CCurveEditor::ELimit::Clamp);
}

void CFacialSequenceCurveEditor::SetTimeMarker(float time)
{
	m_editor.SetTime(SAnimTime(time));
}

float CFacialSequenceCurveEditor::GetTimeMarker() const
{
	return m_editor.Time().ToFloat();
}

Range CFacialSequenceCurveEditor::GetVisibleTimeRange() const
{
	return m_editor.GetVisibleTimeRange();
}

void CFacialSequenceCurveEditor::FitSplineToViewWidth()
{
	m_editor.OnFitCurvesHorizontally();
}

void CFacialSequenceCurveEditor::FitSplineToViewHeight()
{
	m_editor.OnFitCurvesVertically();
}

void CFacialSequenceCurveEditor::SelectAll()
{
	for (SCurveEditorCurve& curve : m_content.m_curves)
		for (SCurveEditorKey& key : curve.m_keys)
			key.m_bSelected = true;
	m_editor.update();
}

void CFacialSequenceCurveEditor::RemoveSelectedKeyTimes()
{
	std::vector<float> selectedTimes;
	for (const SCurveEditorCurve& curve : m_content.m_curves)
		for (const SCurveEditorKey& key : curve.m_keys)
			if (key.m_bSelected)
				selectedTimes.push_back(key.m_time);
	if (selectedTimes.empty())
		return;

	StoreUndo();
	for (SCurveEditorCurve& curve : m_content.m_curves)
	{
		auto* pSpline = static_cast<ISplineInterpolator*>(curve.m_externData);
		for (float time : selectedTimes)
			if (pSpline)
				pSpline->RemoveKeysInRange(time - 0.0001f, time + 0.0001f);
	}
	ReloadContent();
	if (m_changedCallback)
		m_changedCallback();
}

void CFacialSequenceCurveEditor::KeyAll()
{
	InsertCurrentValues(false);
}

void CFacialSequenceCurveEditor::ZeroAll()
{
	InsertCurrentValues(true);
}

void CFacialSequenceCurveEditor::OnUserCommand(unsigned commandId)
{
	switch (commandId)
	{
	case ID_TANGENT_IN_ZERO:    m_editor.OnSetSelectedKeysInTangentZero(); break;
	case ID_TANGENT_IN_STEP:    m_editor.OnSetSelectedKeysInTangentStep(); break;
	case ID_TANGENT_IN_LINEAR:  m_editor.OnSetSelectedKeysInTangentLinear(); break;
	case ID_TANGENT_OUT_ZERO:   m_editor.OnSetSelectedKeysOutTangentZero(); break;
	case ID_TANGENT_OUT_STEP:   m_editor.OnSetSelectedKeysOutTangentStep(); break;
	case ID_TANGENT_OUT_LINEAR: m_editor.OnSetSelectedKeysOutTangentLinear(); break;
	case ID_TANGENT_AUTO:       m_editor.OnSetSelectedKeysTangentAuto(); break;
	case ID_TANGENT_UNIFY:      m_editor.OnUnifyTangents(); break;
	case ID_SPLINE_FIT_X:       FitSplineToViewWidth(); break;
	case ID_SPLINE_FIT_Y:       FitSplineToViewHeight(); break;
	case ID_SPLINE_SNAP_GRID_X: m_snapTime = !m_snapTime; m_editor.SetTimeSnapping(m_snapTime); break;
	case ID_SPLINE_SNAP_GRID_Y: m_snapValue = !m_snapValue; m_editor.SetKeySnapping(m_snapValue); break;
	default: break;
	}
}

void CFacialSequenceCurveEditor::ApplyContent()
{
	for (SCurveEditorCurve& curve : m_content.m_curves)
		if (auto* pSpline = static_cast<ISplineInterpolator*>(curve.m_externData))
			pSpline->FromSpline(curve);
}

void CFacialSequenceCurveEditor::ReloadContent()
{
	for (SCurveEditorCurve& curve : m_content.m_curves)
		if (auto* pSpline = static_cast<ISplineInterpolator*>(curve.m_externData))
			curve.FromSpline(*pSpline);
	m_editor.update();
}

void CFacialSequenceCurveEditor::InsertCurrentValues(bool zeroValues)
{
	if (m_content.m_curves.empty())
		return;

	StoreUndo();
	const float time = GetTimeMarker();
	for (SCurveEditorCurve& curve : m_content.m_curves)
	{
		auto* pSpline = static_cast<ISplineInterpolator*>(curve.m_externData);
		if (!pSpline)
			continue;
		float value = 0.0f;
		if (!zeroValues)
			pSpline->InterpolateFloat(time, value);
		pSpline->InsertKeyFloat(time, value);
	}
	ReloadContent();
	if (m_changedCallback)
		m_changedCallback();
}
