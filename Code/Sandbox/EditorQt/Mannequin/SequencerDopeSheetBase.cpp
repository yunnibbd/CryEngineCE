// Copyright 2011-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "SequencerDopeSheetBase.h"

#include "IEditorImpl.h"
#include "Mannequin/FragmentTrack.h"
#include "Mannequin/MannequinDialog.h"
#include "Mannequin/MannequinUtil.h"
#include "Mannequin/MannPreferences.h"
#include "Mannequin/SequencerKeyPropertiesDlg.h"
#include "Mannequin/SequencerUndo.h"
#include "QT/Widgets/QVarBlockPropertyTree.h"

#include <Controls/QuestionDialog.h>
#include <Util/Clipboard.h>

#include <QApplication>
#include <QDialogButtonBox>
#include <QDragEnterEvent>
#include <QDragMoveEvent>
#include <QDropEvent>
#include <QFrame>
#include <QKeyEvent>
#include <QMenu>
#include <QMimeData>
#include <QMouseEvent>
#include <QPainter>
#include <QResizeEvent>
#include <QScrollBar>
#include <QShowEvent>
#include <QToolTip>
#include <QVBoxLayout>
#include <QWheelEvent>

namespace
{
enum ETimelineMouseMode
{
	MOUSE_MODE_NONE = 0,
	MOUSE_MODE_SELECT,
	MOUSE_MODE_MOVE,
	MOUSE_MODE_CLONE,
	MOUSE_MODE_DRAGTIME,
	MOUSE_MODE_DRAGSTARTMARKER,
	MOUSE_MODE_DRAGENDMARKER,
	MOUSE_MODE_PASTE_DRAGTIME,
	MOUSE_MODE_SELECT_WITHIN_TIME,
};

constexpr int MagnetMargin = 10;
float TimelineWheelScaleFactor()
{
	return powf(1.25f, clamp_tpl(gMannequinPreferences.timelineWheelZoomSpeed, 0.1f, 5.0f));
}
}

CSequencerDopeSheetBase::CSequencerDopeSheetBase(QWidget* pParent)
	: QWidget(pParent)
	, m_bkgrBrush(palette().color(QPalette::Window))
	, m_bkgrBrushEmpty(190, 190, 190)
	, m_selectedBrush(200, 200, 230)
	, m_timeBkgBrush(224, 224, 224)
	, m_timeHighlightBrush(255, 0, 0)
	, m_visibilityBrush(120, 120, 255)
	, m_selectTrackBrush(100, 190, 255)
{
	setFocusPolicy(Qt::StrongFocus);
	setMouseTracking(true);
	setAcceptDrops(true);
	setAutoFillBackground(false);
	m_descriptionFont = QFont(QStringLiteral("Verdana"), 8);
	UpdateClientGeometry();
	ComputeFrameSteps(GetVisibleRange());
}

CSequencerDopeSheetBase::~CSequencerDopeSheetBase()
{
	if (m_registeredNotify && GetIEditorImpl())
		GetIEditorImpl()->UnregisterNotifyListener(this);
	delete m_pPropsOnSpotPopup;
}

void CSequencerDopeSheetBase::showEvent(QShowEvent* pEvent)
{
	QWidget::showEvent(pEvent);
	if (!m_registeredNotify && GetIEditorImpl())
	{
		GetIEditorImpl()->RegisterNotifyListener(this);
		m_registeredNotify = true;
	}
}

void CSequencerDopeSheetBase::UpdateClientGeometry()
{
	m_rcClient = SSequencerRect(rect());
	m_rcTimeline = m_rcClient;
	m_rcTimeline.bottom = m_rcTimeline.top + gMannequinPreferences.trackSize;
	m_rcSummary = m_rcTimeline;
	m_rcSummary.top = m_rcTimeline.bottom;
	m_rcSummary.bottom = m_rcSummary.top + 8;
}

void CSequencerDopeSheetBase::resizeEvent(QResizeEvent* pEvent)
{
	QWidget::resizeEvent(pEvent);
	UpdateClientGeometry();
	SetHorizontalExtent(m_scrollMin, m_scrollMax);
}

void CSequencerDopeSheetBase::paintEvent(QPaintEvent*)
{
	QPainter painter(this);
	painter.setRenderHint(QPainter::TextAntialiasing);
	CSequencerCanvas canvas(painter);
	DrawControl(&canvas, m_rcClient);
}

unsigned int CSequencerDopeSheetBase::MouseFlags(Qt::MouseButtons buttons, Qt::KeyboardModifiers modifiers)
{
	unsigned int flags = 0;
	if (buttons & Qt::LeftButton)
		flags |= MK_LBUTTON;
	if (buttons & Qt::RightButton)
		flags |= MK_RBUTTON;
	if (buttons & Qt::MiddleButton)
		flags |= MK_MBUTTON;
	if (modifiers & Qt::ControlModifier)
		flags |= MK_CONTROL;
	if (modifiers & Qt::ShiftModifier)
		flags |= MK_SHIFT;
	return flags;
}

void CSequencerDopeSheetBase::wheelEvent(QWheelEvent* pEvent)
{
	const SSequencerPoint point(pEvent->pos());
	const float anchorTime = TimeFromPointUnsnapped(point);
	const float scale = m_timeScale * powf(TimelineWheelScaleFactor(), pEvent->angleDelta().y() / 120.0f);
	SetTimeScale(scale, anchorTime);
	pEvent->accept();
}

void CSequencerDopeSheetBase::mousePressEvent(QMouseEvent* pEvent)
{
	const auto point = SSequencerPoint(pEvent->pos());
	const unsigned int flags = MouseFlags(pEvent->buttons(), pEvent->modifiers());
	if (pEvent->button() == Qt::LeftButton)
		OnLButtonDown(flags, point);
	else if (pEvent->button() == Qt::RightButton)
		OnRButtonDown(flags, point);
	else if (pEvent->button() == Qt::MiddleButton)
		OnMButtonDown(flags, point);
	pEvent->accept();
}

void CSequencerDopeSheetBase::mouseReleaseEvent(QMouseEvent* pEvent)
{
	const auto point = SSequencerPoint(pEvent->pos());
	const unsigned int flags = MouseFlags(pEvent->buttons(), pEvent->modifiers());
	if (pEvent->button() == Qt::LeftButton)
		OnLButtonUp(flags, point);
	else if (pEvent->button() == Qt::MiddleButton)
		OnMButtonUp(flags, point);
	pEvent->accept();
}

void CSequencerDopeSheetBase::mouseDoubleClickEvent(QMouseEvent* pEvent)
{
	if (pEvent->button() == Qt::LeftButton)
		OnLButtonDblClk(MouseFlags(pEvent->buttons(), pEvent->modifiers()), SSequencerPoint(pEvent->pos()));
	pEvent->accept();
}

void CSequencerDopeSheetBase::mouseMoveEvent(QMouseEvent* pEvent)
{
	OnMouseMove(MouseFlags(pEvent->buttons(), pEvent->modifiers()), SSequencerPoint(pEvent->pos()));
	pEvent->accept();
}

void CSequencerDopeSheetBase::keyPressEvent(QKeyEvent* pEvent)
{
	OnKeyDown(pEvent->key(), pEvent->modifiers());
	pEvent->accept();
}

void CSequencerDopeSheetBase::dragEnterEvent(QDragEnterEvent* pEvent)
{
	const SSequencerPoint point(pEvent->pos());
	if (IsPointValidForFragmentInPreviewDrop(point, pEvent->mimeData()) || IsPointValidForAnimationInLayerDrop(point, pEvent->mimeData()))
		pEvent->acceptProposedAction();
}

void CSequencerDopeSheetBase::dragMoveEvent(QDragMoveEvent* pEvent)
{
	const SSequencerPoint point(pEvent->pos());
	if (IsPointValidForFragmentInPreviewDrop(point, pEvent->mimeData()) || IsPointValidForAnimationInLayerDrop(point, pEvent->mimeData()))
		pEvent->acceptProposedAction();
	else
		pEvent->ignore();
}

void CSequencerDopeSheetBase::dropEvent(QDropEvent* pEvent)
{
	const SSequencerPoint point(pEvent->pos());
	if (CreatePointForFragmentInPreviewDrop(point, pEvent->mimeData()) || CreatePointForAnimationInLayerDrop(point, pEvent->mimeData()))
		pEvent->acceptProposedAction();
}

void CSequencerDopeSheetBase::ComputeFrameSteps(const Range& visibleRange)
{
	const float frames = fabsf((visibleRange.end - visibleRange.start) / static_cast<float>(m_snapFrameTime));
	const float steps[] = { 1.0f, 0.5f, 0.2f, 0.1f };
	float factor = 1.0f;
	int selected = 0;
	for (int attempt = 0; attempt < 10; ++attempt)
	{
		bool found = false;
		bool tooFew = true;
		for (int i = 0; i < 4; ++i)
		{
			const float count = frames / (steps[i] * factor);
			if (count >= 3.0f && count <= 9.0f)
			{
				selected = i;
				found = true;
				break;
			}
			tooFew = count < 3.0f;
		}
		if (found)
			break;
		factor *= tooFew ? 0.1f : 10.0f;
	}
	m_fFrameLabelStep = max(1.0, static_cast<double>(factor * steps[selected]));
	int intermediateTicks = TimeToClient(static_cast<float>(m_fFrameLabelStep)) - TimeToClient(0.0f) > 1300 ? 10 : 5;
	while (m_fFrameLabelStep / intermediateTicks < 1.0 && intermediateTicks > 1)
		intermediateTicks /= 2;
	m_fFrameTickStep = m_fFrameLabelStep * m_snapFrameTime / intermediateTicks;
}

void CSequencerDopeSheetBase::DrawTimeLineInFrames(CSequencerCanvas* canvas, SSequencerRect& rect, const QColor&, const QColor& textColor, double)
{
	const Range visible = GetVisibleRange();
	SSequencerPen tickPen(0, 1, QColor(90, 90, 90));
	canvas->SelectObject(tickPen);
	for (double time = TickSnap(m_timeRange.start); time <= m_timeRange.end + m_fFrameTickStep; time += m_fFrameTickStep)
	{
		if (time < visible.start)
			continue;
		if (time > visible.end)
			break;
		const int x = TimeToClient(static_cast<float>(time));
		const float frame = static_cast<float>(time / m_snapFrameTime);
		const bool major = fabsf(frame / static_cast<float>(m_fFrameLabelStep) - pos_directed_rounding(frame / static_cast<float>(m_fFrameLabelStep))) < 0.001f;
		canvas->MoveTo(x, rect.bottom - 2);
		canvas->LineTo(x, rect.bottom - (major ? 14 : 6));
		if (major)
		{
			canvas->SetTextColor(textColor);
			canvas->TextOut(x + 2, rect.top, QString::number(frame, 'g', 5).toUtf8().constData());
		}
	}
}

void CSequencerDopeSheetBase::DrawTimeLineInSeconds(CSequencerCanvas* canvas, SSequencerRect& rect, const QColor&, const QColor& textColor, double step)
{
	const Range visible = GetVisibleRange();
	SSequencerPen tickPen(0, 1, QColor(90, 90, 90));
	canvas->SelectObject(tickPen);
	for (double time = TickSnap(m_timeRange.start); time <= m_timeRange.end + step; time += step)
	{
		const double snapped = min(time, static_cast<double>(m_timeRange.end));
		if (snapped < visible.start)
			continue;
		if (snapped > visible.end)
			break;
		const int x = TimeToClient(static_cast<float>(snapped));
		const bool major = pos_directed_rounding(snapped * m_ticksStep) % 10 == 0;
		canvas->MoveTo(x, rect.bottom - 2);
		canvas->LineTo(x, rect.bottom - (major ? 14 : 6));
		if (major)
		{
			canvas->SetTextColor(textColor);
			canvas->TextOut(x + 2, rect.top, QString::number(snapped, 'g', 5).toUtf8().constData());
		}
	}
}

void CSequencerDopeSheetBase::DrawTimeline(CSequencerCanvas* canvas, const SSequencerRect& updateRect)
{
	SSequencerRect intersection;
	if (!intersection.IntersectRect(m_rcTimeline, updateRect))
		return;
	canvas->GradientFill(m_rcTimeline, QColor(250, 250, 250), QColor(180, 180, 180));
	SSequencerRect timeline = m_rcTimeline;
	const double step = 1.0 / m_ticksStep;
	if (m_tickDisplayMode == SEQTICK_INFRAMES)
		DrawTimeLineInFrames(canvas, timeline, Qt::magenta, Qt::black, step);
	else
		DrawTimeLineInSeconds(canvas, timeline, Qt::magenta, Qt::black, step);

	const int startX = TimeToClient(m_timeMarked.start);
	const int endX = TimeToClient(m_timeMarked.end);
	canvas->Triangle({ startX, timeline.bottom - 9 }, { startX + 8, timeline.bottom - 9 }, { startX, timeline.bottom }, QColor(255, 210, 0));
	canvas->Triangle({ endX - 8, timeline.bottom - 9 }, { endX, timeline.bottom - 9 }, { endX, timeline.bottom }, QColor(255, 210, 0));
	const int currentX = TimeToClient(m_currentTime);
	SSequencerPen currentPen(0, 1, Qt::magenta);
	canvas->SelectObject(currentPen);
	canvas->MoveTo(currentX, 0);
	canvas->LineTo(currentX, m_rcClient.bottom);
}

void CSequencerDopeSheetBase::DrawSummary(CSequencerCanvas* canvas, SSequencerRect updateRect)
{
	if (!m_pSequence)
		return;
	SSequencerRect intersection;
	if (!intersection.IntersectRect(m_rcSummary, updateRect))
		return;
	canvas->FillSolidRect(m_rcSummary, QColor(150, 100, 220));
	SSequencerPen pen(0, 3, Qt::black);
	canvas->SelectObject(pen);
	CSequencerUtils::SelectedKeys keys;
	CSequencerUtils::GetAllKeys(m_pSequence, keys);
	for (const auto& key : keys.keys)
	{
		const int x = TimeToClient(key.pTrack->GetKeyTime(key.nKey));
		canvas->MoveTo(x, m_rcSummary.bottom - 2);
		canvas->LineTo(x, m_rcSummary.top + 2);
	}
}

void CSequencerDopeSheetBase::DrawSelectedKeyIndicators(CSequencerCanvas* canvas)
{
	if (!m_pSequence)
		return;
	SSequencerPen pen(0, 1, Qt::yellow);
	canvas->SelectObject(pen);
	CSequencerUtils::SelectedKeys keys;
	CSequencerUtils::GetSelectedKeys(m_pSequence, keys);
	for (const auto& key : keys.keys)
	{
		const int x = TimeToClient(key.pTrack->GetKeyTime(key.nKey));
		canvas->MoveTo(x, m_rcClient.top);
		canvas->LineTo(x, m_rcClient.bottom);
	}
}

void CSequencerDopeSheetBase::DrawTicks(CSequencerCanvas* canvas, SSequencerRect& rect, Range& timeRange)
{
	SSequencerPen pen(0, 1, QColor(90, 90, 90));
	canvas->SelectObject(pen);
	const double step = 1.0 / m_ticksStep;
	for (double time = TickSnap(timeRange.start); time <= timeRange.end + step; time += step)
	{
		const int x = TimeToClient(static_cast<float>(time));
		if (x < rect.left || x > rect.right)
			continue;
		canvas->MoveTo(x, rect.bottom - 1);
		canvas->LineTo(x, rect.bottom - 4);
	}
}

void CSequencerDopeSheetBase::DrawKeys(CSequencerTrack*, CSequencerCanvas*, SSequencerRect&, Range&, EDSRenderFlags) {}
void CSequencerDopeSheetBase::DrawTrack(int, CSequencerCanvas*, SSequencerRect&) {}

void CSequencerDopeSheetBase::DrawControl(CSequencerCanvas* canvas, const SSequencerRect& updateRect)
{
	canvas->FillSolidRect(m_rcClient, palette().color(QPalette::Window));
	for (int item = 0; item < GetCount(); ++item)
	{
		SSequencerRect rect;
		if (GetItemRect(item, rect) == 0 && rect.bottom >= m_rcSummary.bottom && rect.top <= m_rcClient.bottom)
			DrawTrack(item, canvas, rect);
	}
	DrawTimeline(canvas, updateRect);
	DrawSummary(canvas, updateRect);
	DrawSelectedKeyIndicators(canvas);
	if (!m_rcSelect.IsRectEmpty())
	{
		canvas->Painter().save();
		canvas->Painter().setPen(QPen(QColor(120, 180, 255), 1, Qt::DashLine));
		canvas->Painter().setBrush(QColor(80, 140, 220, 40));
		canvas->Painter().drawRect(m_rcSelect.ToQRect());
		canvas->Painter().restore();
	}
}

int CSequencerDopeSheetBase::TimeToClient(float time) const
{
	return static_cast<int>(m_leftOffset - m_scrollOffset.x + time * m_timeScale);
}

Range CSequencerDopeSheetBase::GetVisibleRange()
{
	Range range;
	range.start = (m_scrollOffset.x - m_leftOffset) / m_timeScale;
	range.end = range.start + m_rcClient.Width() / m_timeScale;
	return m_timeRange & range;
}

Range CSequencerDopeSheetBase::GetTimeRange(SSequencerRect& rect)
{
	Range range;
	const float unsnappedStart = (rect.left - m_leftOffset + m_scrollOffset.x) / m_timeScale;
	range.start = TickSnap(unsnappedStart);
	range.end = TickSnap(unsnappedStart + rect.Width() / m_timeScale);
	return m_timeRange & range;
}

double CSequencerDopeSheetBase::GetTickTime() const
{
	return m_tickDisplayMode == SEQTICK_INFRAMES ? m_fFrameTickStep : 1.0 / m_ticksStep;
}

float CSequencerDopeSheetBase::TickSnap(float time) const
{
	const double tick = m_tickDisplayMode == SEQTICK_INFRAMES ? m_snapFrameTime : GetTickTime();
	return static_cast<float>(floor(time / tick + 0.5) * tick);
}

float CSequencerDopeSheetBase::TimeFromPoint(SSequencerPoint point) const { return TickSnap(TimeFromPointUnsnapped(point)); }
float CSequencerDopeSheetBase::TimeFromPointUnsnapped(SSequencerPoint point) const { return (point.x - m_leftOffset + m_scrollOffset.x) / m_timeScale; }

void CSequencerDopeSheetBase::SetTimeRange(float start, float end)
{
	if (m_timeMarked.start < start)
		m_timeMarked.start = start;
	if (m_timeMarked.end > end)
		m_timeMarked.end = end;
	m_realTimeRange.Set(start, end);
	m_timeRange.Set(start, end);
	SetHorizontalExtent(static_cast<int>(start * m_timeScale - m_leftOffset), static_cast<int>(end * m_timeScale - m_leftOffset));
}

void CSequencerDopeSheetBase::SetTimeScale(float timeScale, float anchorTime)
{
	const double oldOffset = -anchorTime * m_timeScale;
	m_timeScale = clamp_tpl(timeScale, 0.001f, 100000.0f);
	m_ticksStep = m_tickDisplayMode == SEQTICK_INSECONDS ? 10.0 : 1.0 / m_snapFrameTime;
	double pixelsPerTick = 0.0;
	for (int i = 0; i < 100; ++i)
	{
		pixelsPerTick = m_timeScale / m_ticksStep;
		if (pixelsPerTick >= 6.0)
			break;
		m_ticksStep *= 0.5;
		if (m_ticksStep <= 0.0)
		{
			m_ticksStep = 1.0;
			break;
		}
	}
	for (int i = 0; i < 100 && m_timeScale / m_ticksStep >= 12.0; ++i)
		m_ticksStep *= 2.0;
	m_scrollOffset.x += static_cast<int>(oldOffset + anchorTime * m_timeScale);
	SetHorizontalExtent(static_cast<int>(m_timeRange.start * m_timeScale - m_leftOffset), static_cast<int>(m_timeRange.end * m_timeScale));
	ComputeFrameSteps(GetVisibleRange());
	update();
}

void CSequencerDopeSheetBase::SetHorizontalExtent(int minimum, int maximum)
{
	m_scrollMin = minimum;
	m_scrollMax = max(minimum, maximum);
	m_itemWidth = m_scrollMax - m_scrollMin;
	const int maxScroll = max(0, m_scrollMax - m_rcClient.Width() + m_leftOffset * 2);
	m_scrollOffset.x = clamp_tpl(m_scrollOffset.x, 0, maxScroll);
	update();
}

void CSequencerDopeSheetBase::SetScrollOffset(int horizontalPosition)
{
	m_scrollOffset.x = max(0, horizontalPosition);
	update();
}

void CSequencerDopeSheetBase::AddItem(const Item& item)
{
	m_tracks.push_back(item);
	update();
}

const CSequencerDopeSheetBase::Item& CSequencerDopeSheetBase::GetItem(int item) const { return m_tracks[item]; }
CSequencerTrack* CSequencerDopeSheetBase::GetTrack(int item) const { return item >= 0 && item < GetCount() ? m_tracks[item].track.get() : nullptr; }
CSequencerNode* CSequencerDopeSheetBase::GetNode(int item) const { return item >= 0 && item < GetCount() ? m_tracks[item].node.get() : nullptr; }
int CSequencerDopeSheetBase::FirstKeyFromPoint(SSequencerPoint, bool) const { return -1; }
int CSequencerDopeSheetBase::LastKeyFromPoint(SSequencerPoint, bool) const { return -1; }

int CSequencerDopeSheetBase::GetItemRect(int item, SSequencerRect& rect) const
{
	if (item < 0 || item >= GetCount())
		return -1;
	// The node tree and dope sheet share the same row origin. Timeline and
	// summary painting overlays the leading rows instead of shifting every
	// key track down by the header height.
	int y = -m_scrollOffset.y;
	for (int i = 0; i < item; ++i)
		y += m_tracks[i].nHeight;
	rect = SSequencerRect(0, y, m_rcClient.right, y + m_tracks[item].nHeight);
	return 0;
}

int CSequencerDopeSheetBase::ItemFromPoint(SSequencerPoint point) const
{
	SSequencerRect rect;
	for (int item = 0; item < GetCount(); ++item)
		if (GetItemRect(item, rect) == 0 && rect.PtInRect(point))
			return item;
	return -1;
}

void CSequencerDopeSheetBase::RedrawItem(int item) { InvalidateItem(item); }
void CSequencerDopeSheetBase::InvalidateItem(int item)
{
	SSequencerRect rect;
	if (GetItemRect(item, rect) == 0)
		update(rect.ToQRect());
}

bool CSequencerDopeSheetBase::IsDragging() const { return m_mouseMode != MOUSE_MODE_NONE; }

void CSequencerDopeSheetBase::OnLButtonDown(unsigned int flags, SSequencerPoint point)
{
	HideKeyPropertyCtrlOnSpot();
	setFocus(Qt::MouseFocusReason);
	m_mouseDownPos = point;
	if (m_rcTimeline.PtInRect(point))
	{
		m_mouseMode = MOUSE_MODE_DRAGTIME;
		grabMouse();
		SetCurrTime(TimeFromPoint(point));
		return;
	}
	if (m_mouseMode == MOUSE_MODE_PASTE_DRAGTIME)
	{
		FinalizePasteKeys();
		return;
	}
	const int item = ItemFromPoint(point);
	CSequencerTrack* track = GetTrack(item);
	const int key = LastKeyFromPoint(point);
	if (track && key >= 0)
	{
		GetIEditorImpl()->GetIUndoManager()->Begin();
		if (!track->IsKeySelected(key) && !(flags & MK_CONTROL))
			UnselectAllKeys(false);
		track->SelectKey(key, true);
		m_bAnySelected = true;
		m_grabOffset = point.x - TimeToClient(track->GetKeyTime(key));
		m_keyTimeOffset = 0.0f;
		m_secondarySelection = 0;
		m_mouseMode = (flags & MK_SHIFT) && track->CanAddKey(track->GetKeyTime(key)) ? MOUSE_MODE_CLONE : MOUSE_MODE_MOVE;
		if (m_mouseMode == MOUSE_MODE_CLONE)
			CloneSelectedKeys();
		grabMouse();
		SetKeyInfo(track, key);
		update();
		return;
	}
	if (track && m_mouseActionMode == SEQMODE_ADDKEY)
	{
		const float keyTime = TimeFromPoint(point);
		if (IsOkToAddKeyHere(track, keyTime))
		{
			RecordTrackUndo(GetItem(item));
			track->CreateKey(keyTime);
			UpdateAnimation(track);
			update();
		}
		return;
	}
	m_mouseMode = flags & MK_SHIFT ? MOUSE_MODE_SELECT_WITHIN_TIME : MOUSE_MODE_SELECT;
	if (m_bAnySelected && !(flags & MK_CONTROL))
		UnselectAllKeys(true);
	grabMouse();
}

void CSequencerDopeSheetBase::OnLButtonUp(unsigned int, SSequencerPoint)
{
	if (m_mouseMode == MOUSE_MODE_SELECT || m_mouseMode == MOUSE_MODE_SELECT_WITHIN_TIME)
	{
		if (m_mouseMode == MOUSE_MODE_SELECT)
			SelectKeys(m_rcSelect);
		else
			SelectAllKeysWithinTimeFrame(m_rcSelect);
		NotifyKeySelectionUpdate();
		m_rcSelect = {};
	}
	else if (m_mouseMode == MOUSE_MODE_PASTE_DRAGTIME)
	{
		FinalizePasteKeys();
		return;
	}
	else if (m_mouseMode == MOUSE_MODE_MOVE || m_mouseMode == MOUSE_MODE_CLONE)
	{
		GetIEditorImpl()->GetIUndoManager()->Accept("Move/Clone Keys");
		CSequencerUtils::SelectedKeys keys;
		CSequencerUtils::GetSelectedKeys(m_pSequence, keys);
		for (const auto& key : keys.keys)
			UpdateAnimation(key.pTrack);
	}
	if (QWidget::mouseGrabber() == this)
		releaseMouse();
	m_mouseMode = MOUSE_MODE_NONE;
	m_keyTimeOffset = 0.0f;
	m_secondarySelection = 0;
	update();
}

void CSequencerDopeSheetBase::OnLButtonDblClk(unsigned int, SSequencerPoint point)
{
	if (m_rcTimeline.PtInRect(point))
		return;
	const int item = ItemFromPoint(point);
	CSequencerTrack* track = GetTrack(item);
	if (!track)
		return;
	int key = LastKeyFromPoint(point, true);
	if (key < 0 && IsOkToAddKeyHere(track, TimeFromPoint(point)))
	{
		RecordTrackUndo(GetItem(item));
		key = track->CreateKey(TimeFromPoint(point));
		UpdateAnimation(track);
	}
	if (key >= 0)
	{
		UnselectAllKeys(false);
		track->SelectKey(key, true);
		m_bAnySelected = true;
		SetKeyInfo(track, key, true);
		const QPoint global = QCursor::pos();
		ShowKeyPropertyCtrlOnSpot(global.x(), global.y(), false, track == m_pLastTrackSelectedOnSpot);
		m_pLastTrackSelectedOnSpot = track;
		update();
	}
}

void CSequencerDopeSheetBase::OnRButtonDown(unsigned int flags, SSequencerPoint point)
{
	HideKeyPropertyCtrlOnSpot();
	setFocus(Qt::MouseFocusReason);
	if (m_rcTimeline.PtInRect(point))
	{
		const int start = TimeToClient(m_timeMarked.start);
		const int end = TimeToClient(m_timeMarked.end);
		if (abs(point.x - start) < abs(point.x - end))
		{
			SetStartMarker(TimeFromPoint(point));
			m_mouseMode = MOUSE_MODE_DRAGSTARTMARKER;
		}
		else
		{
			SetEndMarker(TimeFromPoint(point));
			m_mouseMode = MOUSE_MODE_DRAGENDMARKER;
		}
		grabMouse();
		return;
	}
	if (flags & MK_SHIFT)
	{
		m_bZoomDrag = true;
		m_mouseDownPos = point;
		grabMouse();
		return;
	}
	const int item = ItemFromPoint(point);
	CSequencerTrack* track = GetTrack(item);
	const int key = LastKeyFromPoint(point);
	if (!track || key < 0)
		return;
	if (!track->IsKeySelected(key))
	{
		UnselectAllKeys(false);
		track->SelectKey(key, true);
	}
	m_bAnySelected = true;
	SetKeyInfo(track, key);
	QMenu menu(this);
	QAction* editAction = menu.addAction(tr("Edit On Spot"));
	menu.addSeparator();
	QAction* copyAction = menu.addAction(tr("Copy"));
	QAction* deleteAction = menu.addAction(tr("Delete"));
	deleteAction->setEnabled(track->CanRemoveKey(key));
	track->InsertKeyMenuOptions(menu, key);
	QAction* selected = menu.exec(QCursor::pos());
	if (selected == editAction)
	{
		CSequencerUtils::SelectedKeys keys;
		CSequencerUtils::GetSelectedKeys(m_pSequence, keys);
		const QPoint global = QCursor::pos();
		ShowKeyPropertyCtrlOnSpot(global.x(), global.y(), keys.keys.size() > 1, keys.keys.size() == 1 && keys.keys[0].pTrack == m_pLastTrackSelectedOnSpot);
		m_pLastTrackSelectedOnSpot = keys.keys.size() == 1 ? keys.keys[0].pTrack : nullptr;
	}
	else if (selected == copyAction)
		CopyKeys();
	else if (selected == deleteAction)
		DelSelectedKeys(true);
}

void CSequencerDopeSheetBase::OnMButtonDown(unsigned int, SSequencerPoint point)
{
	m_mouseDownPos = point;
	m_bMoveDrag = true;
	grabMouse();
}

void CSequencerDopeSheetBase::OnMButtonUp(unsigned int, SSequencerPoint)
{
	m_bMoveDrag = false;
	if (QWidget::mouseGrabber() == this)
		releaseMouse();
}

void CSequencerDopeSheetBase::OnMouseMove(unsigned int flags, SSequencerPoint point)
{
	m_mouseOverPos = point;
	if (m_bMoveDrag)
	{
		m_scrollOffset.x = max(0, m_scrollOffset.x - (point.x - m_mouseDownPos.x));
		m_mouseDownPos = point;
		update();
		return;
	}
	if (m_bZoomDrag)
	{
		const float anchor = TimeFromPointUnsnapped(m_mouseDownPos);
		SetTimeScale(m_timeScale * powf(TimelineWheelScaleFactor(), (point.x - m_mouseDownPos.x) / 20.0f), anchor);
		m_mouseDownPos = point;
		return;
	}
	switch (m_mouseMode)
	{
	case MOUSE_MODE_SELECT:
	case MOUSE_MODE_SELECT_WITHIN_TIME: MouseMoveSelect(point); break;
	case MOUSE_MODE_MOVE:
	case MOUSE_MODE_CLONE: MouseMoveMove(point, flags); break;
	case MOUSE_MODE_DRAGTIME: MouseMoveDragTime(point, flags); break;
	case MOUSE_MODE_DRAGSTARTMARKER: MouseMoveDragStartMarker(point, flags); break;
	case MOUSE_MODE_DRAGENDMARKER: MouseMoveDragEndMarker(point, flags); break;
	case MOUSE_MODE_PASTE_DRAGTIME: MouseMovePaste(point, flags); break;
	default: MouseMoveOver(point); break;
	}
}

void CSequencerDopeSheetBase::MouseMoveSelect(SSequencerPoint point)
{
	m_rcSelect = SSequencerRect(m_mouseDownPos.x, m_mouseDownPos.y, point.x, point.y);
	m_rcSelect.NormalizeRect();
	SSequencerRect clipped;
	clipped.IntersectRect(m_rcSelect, m_rcClient);
	m_rcSelect = clipped;
	if (m_mouseMode == MOUSE_MODE_SELECT_WITHIN_TIME)
	{
		m_rcSelect.top = m_rcClient.top;
		m_rcSelect.bottom = m_rcClient.bottom;
	}
	update();
}

void CSequencerDopeSheetBase::MouseMoveMove(SSequencerPoint point, unsigned int flags)
{
	if (!m_pSequence)
		return;
	if (m_keyTimeOffset != 0.0f)
		OffsetSelectedKeys(-m_keyTimeOffset, false);
	SSequencerPoint keyPoint = point;
	keyPoint.x -= static_cast<int>(m_grabOffset);
	float newTime = TimeFromPointUnsnapped(keyPoint);
	const int key = LastKeyFromPoint(m_mouseDownPos);
	float oldTime = TimeFromPointUnsnapped(m_mouseDownPos);
	CSequencerNode* node = nullptr;
	if (key >= 0)
	{
		const int item = ItemFromPoint(m_mouseDownPos);
		if (CSequencerTrack* track = GetTrack(item))
			oldTime = track->GetKeyTime(key);
		node = GetNode(item);
	}
	if (flags & MK_CONTROL)
		SetSnappingMode(SEQKEY_SNAP_NONE);
	else if (flags & MK_SHIFT)
		SetSnappingMode(SEQKEY_SNAP_TICK);
	else
		SetSnappingMode(SEQKEY_SNAP_MAGNET);
	if (m_snappingMode == SEQKEY_SNAP_TICK)
		newTime = TickSnap(newTime);
	else if (m_snappingMode == SEQKEY_SNAP_MAGNET)
		newTime = MagnetSnap(newTime, node);
	m_realTimeRange.ClipValue(newTime);
	m_keyTimeOffset = newTime - oldTime;
	OffsetSelectedKeys(m_keyTimeOffset, m_snappingMode == SEQKEY_SNAP_TICK);
	update();
}

void CSequencerDopeSheetBase::MouseMoveDragTime(SSequencerPoint point, unsigned int flags)
{
	point.x = clamp_tpl(point.x, m_rcClient.left, m_rcClient.right);
	float time = TimeFromPointUnsnapped(point);
	m_realTimeRange.ClipValue(time);
	const bool control = (flags & MK_CONTROL) != 0;
	if (!(control ^ gMannequinPreferences.bCtrlForScrubSnapping))
		time = TickSnap(time);
	SetCurrTime(time);
}

void CSequencerDopeSheetBase::MouseMoveDragStartMarker(SSequencerPoint point, unsigned int flags)
{
	point.x = clamp_tpl(point.x, m_rcClient.left, m_rcClient.right);
	float time = TimeFromPointUnsnapped(point);
	m_realTimeRange.ClipValue(time);
	if (!(((flags & MK_CONTROL) != 0) ^ gMannequinPreferences.bCtrlForScrubSnapping))
		time = TickSnap(time);
	SetStartMarker(time);
}

void CSequencerDopeSheetBase::MouseMoveDragEndMarker(SSequencerPoint point, unsigned int flags)
{
	point.x = clamp_tpl(point.x, m_rcClient.left, m_rcClient.right);
	float time = TimeFromPointUnsnapped(point);
	m_realTimeRange.ClipValue(time);
	if (!(((flags & MK_CONTROL) != 0) ^ gMannequinPreferences.bCtrlForScrubSnapping))
		time = TickSnap(time);
	SetEndMarker(time);
}

void CSequencerDopeSheetBase::MouseMovePaste(SSequencerPoint point, unsigned int flags)
{
	if (m_prePasteSheetData)
		DeserializeTracks(m_prePasteSheetData);
	float time = TimeFromPointUnsnapped(point) - m_mouseMoveStartTimeOffset;
	m_realTimeRange.ClipValue(time);
	if (!(flags & MK_CONTROL))
		time = TickSnap(time);
	PasteKeys(nullptr, nullptr, time);
}

void CSequencerDopeSheetBase::MouseMoveOver(SSequencerPoint point)
{
	const int item = ItemFromPoint(point);
	CSequencerTrack* track = GetTrack(item);
	const int key = LastKeyFromPoint(point);
	if (track && key >= 0)
	{
		SetMouseCursor(track->CanMoveKey(key) ? m_crsLeftRight : m_crsCross);
		ShowKeyTooltip(track, key, 0, point);
	}
	else
	{
		SetMouseCursor(m_mouseActionMode == SEQMODE_ADDKEY ? m_crsAddKey : Qt::ArrowCursor);
		QToolTip::hideText();
	}
}

void CSequencerDopeSheetBase::SetMouseCursor(Qt::CursorShape cursor)
{
	m_currCursor = cursor;
	setCursor(cursor);
}

void CSequencerDopeSheetBase::OnKeyDown(unsigned int key, Qt::KeyboardModifiers modifiers)
{
	if (key == Qt::Key_Delete)
	{
		if (m_mouseMode == MOUSE_MODE_PASTE_DRAGTIME)
			FinalizePasteKeys();
		DelSelectedKeys(true);
		return;
	}
	if (key == Qt::Key_Left || key == Qt::Key_Right)
	{
		const float direction = key == Qt::Key_Left ? -1.0f : 1.0f;
		SetCurrTime(max(0.0f, TickSnap(GetCurrTime() + direction * (m_tickDisplayMode == SEQTICK_INFRAMES ? static_cast<float>(m_snapFrameTime) : static_cast<float>(GetTickTime())))));
		return;
	}
	if (!(modifiers & Qt::ControlModifier) || m_mouseMode == MOUSE_MODE_PASTE_DRAGTIME)
		return;
	if (key == Qt::Key_C)
		CopyKeys();
	else if (key == Qt::Key_X && CopyKeys())
		DelSelectedKeys(false);
	else if (key == Qt::Key_V)
	{
		m_bUseClipboard = true;
		StartPasteKeys();
	}
	else if (key == Qt::Key_Z)
		GetIEditorImpl()->GetIUndoManager()->Undo();
}

void CSequencerDopeSheetBase::UnselectAllKeys(bool notify)
{
	if (!m_pSequence)
		return;
	CSequencerUtils::SelectedKeys keys;
	CSequencerUtils::GetSelectedKeys(m_pSequence, keys);
	for (const auto& key : keys.keys)
		key.pTrack->SelectKey(key.nKey, false);
	m_bAnySelected = false;
	if (notify)
		NotifyKeySelectionUpdate();
}

void CSequencerDopeSheetBase::SelectKeys(const SSequencerRect&) {}

void CSequencerDopeSheetBase::SelectAllKeysWithinTimeFrame(const SSequencerRect& rect)
{
	if (!m_pSequence)
		return;
	SSequencerRect rangeRect = rect;
	Range range = GetTimeRange(rangeRect);
	for (int nodeIndex = 0; nodeIndex < m_pSequence->GetNodeCount(); ++nodeIndex)
	{
		CSequencerNode* node = m_pSequence->GetNode(nodeIndex);
		for (int trackIndex = 0; trackIndex < node->GetTrackCount(); ++trackIndex)
		{
			CSequencerTrack* track = node->GetTrackByIndex(trackIndex);
			for (int key = 0; key < track->GetNumKeys(); ++key)
				if (range.IsInside(track->GetKeyTime(key)))
				{
					track->SelectKey(key, true);
					m_bAnySelected = true;
				}
		}
	}
}

bool CSequencerDopeSheetBase::SelectFirstKey() { return SelectFirstKey(SEQUENCER_PARAM_TOTAL); }
bool CSequencerDopeSheetBase::SelectFirstKey(ESequencerParamType type)
{
	UnselectAllKeys(false);
	for (int item = 0; item < GetCount(); ++item)
	{
		CSequencerTrack* track = GetTrack(item);
		if (track && track->GetNumKeys() > 0 && (type == SEQUENCER_PARAM_TOTAL || track->GetParameterType() == type))
		{
			track->SelectKey(0, true);
			m_bAnySelected = true;
			NotifyKeySelectionUpdate();
			return true;
		}
	}
	NotifyKeySelectionUpdate();
	return false;
}

void CSequencerDopeSheetBase::DelSelectedKeys(bool prompt, bool allowUndo, bool ignorePermission)
{
	if (!m_pSequence)
		return;
	CSequencerUtils::SelectedKeys keys;
	CSequencerUtils::GetSelectedKeys(m_pSequence, keys);
	if (keys.keys.empty())
		return;
	if (!ignorePermission && std::none_of(keys.keys.begin(), keys.keys.end(), [](const auto& key) { return key.pTrack->CanRemoveKey(key.nKey); }))
	{
		QApplication::beep();
		return;
	}
	if (prompt && CQuestionDialog::SQuestion(tr("Delete Keys"), tr("Delete selected keys?"), QDialogButtonBox::Yes | QDialogButtonBox::Cancel) != QDialogButtonBox::Yes)
		return;
	if (allowUndo)
		CAnimSequenceUndo undo(m_pSequence, "Delete Keys");
	for (int index = static_cast<int>(keys.keys.size()) - 1; index >= 0; --index)
	{
		auto& key = keys.keys[index];
		if (ignorePermission || key.pTrack->CanRemoveKey(key.nKey))
		{
			key.pTrack->RemoveKey(key.nKey);
			UpdateAnimation(key.pTrack);
		}
	}
	m_bAnySelected = false;
	update();
}

void CSequencerDopeSheetBase::OffsetSelectedKeys(float timeOffset, bool)
{
	if (!m_pSequence)
		return;
	CSequencerUtils::SelectedKeys keys;
	CSequencerUtils::GetSelectedKeys(m_pSequence, keys);
	for (const auto& key : keys.keys)
	{
		OffsetKey(key.pTrack, key.nKey, timeOffset);
		UpdateAnimation(key.pTrack);
	}
}

void CSequencerDopeSheetBase::ScaleSelectedKeys(float scale, bool snapKeys)
{
	if (!m_pSequence || scale <= 0.0f)
		return;
	CSequencerUtils::SelectedKeys keys;
	CSequencerUtils::GetSelectedKeys(m_pSequence, keys);
	for (const auto& key : keys.keys)
	{
		float time = key.pTrack->GetKeyTime(key.nKey) * scale;
		key.pTrack->SetKeyTime(key.nKey, snapKeys ? TickSnap(time) : time);
		UpdateAnimation(key.pTrack);
	}
}

void CSequencerDopeSheetBase::CloneSelectedKeys()
{
	if (!m_pSequence)
		return;
	CSequencerUtils::SelectedKeys keys;
	CSequencerUtils::GetSelectedKeys(m_pSequence, keys);
	for (const auto& key : keys.keys)
	{
		if (!key.pTrack->CanMoveKey(key.nKey))
			continue;
		key.pTrack->SelectKey(key.nKey, false);
		key.pTrack->SelectKey(key.pTrack->CloneKey(key.nKey), true);
	}
}

float CSequencerDopeSheetBase::GetCurrTime() const { return m_currentTime; }
void CSequencerDopeSheetBase::SetCurrTime(float time, bool force)
{
	time = clamp_tpl(time, m_timeRange.start, m_timeRange.end);
	if (force || fabsf(time - m_currentTime) >= 0.001f)
	{
		m_currentTime = time;
		update();
	}
}

void CSequencerDopeSheetBase::SetStartMarker(float time)
{
	m_timeMarked.start = clamp_tpl(time, m_timeRange.start, m_timeRange.end);
	if (m_timeMarked.start > m_timeMarked.end)
		m_timeMarked.end = m_timeMarked.start;
	update();
}

void CSequencerDopeSheetBase::SetEndMarker(float time)
{
	m_timeMarked.end = clamp_tpl(time, m_timeRange.start, m_timeRange.end);
	if (m_timeMarked.start > m_timeMarked.end)
		m_timeMarked.start = m_timeMarked.end;
	update();
}

void CSequencerDopeSheetBase::SetMouseActionMode(ESequencerActionMode mode)
{
	m_mouseActionMode = mode;
	SetMouseCursor(mode == SEQMODE_ADDKEY ? m_crsAddKey : Qt::ArrowCursor);
}

bool CSequencerDopeSheetBase::CanCopyPasteKeys()
{
	if (!m_pSequence || !m_bAnySelected)
		return false;
	CSequencerUtils::SelectedKeys keys;
	CSequencerUtils::GetSelectedKeys(m_pSequence, keys);
	CSequencerUtils::SelectedTracks tracks;
	CSequencerUtils::GetSelectedTracks(m_pSequence, tracks);
	if (keys.keys.empty() || tracks.tracks.size() != 1)
		return false;
	CSequencerTrack* source = keys.keys.front().pTrack;
	return std::all_of(keys.keys.begin(), keys.keys.end(), [source](const auto& key) { return key.pTrack == source; }) && tracks.tracks.front().pTrack == source;
}

bool CSequencerDopeSheetBase::CopyPasteKeys()
{
	if (!CanCopyPasteKeys())
		return false;
	CSequencerUtils::SelectedKeys keys;
	CSequencerUtils::GetSelectedKeys(m_pSequence, keys);
	CSequencerUtils::SelectedTracks tracks;
	CSequencerUtils::GetSelectedTracks(m_pSequence, tracks);
	for (const auto& key : keys.keys)
		tracks.tracks.front().pTrack->CopyKey(key.pTrack, key.nKey);
	update();
	return true;
}

bool CSequencerDopeSheetBase::CopyKeys(bool promptAllowed, bool useClipboard, bool copyTrack)
{
	if (!m_pSequence)
		return false;
	CSequencerUtils::SelectedKeys keys;
	CSequencerUtils::GetSelectedKeys(m_pSequence, keys);
	CSequencerUtils::SelectedTracks tracks;
	CSequencerUtils::GetSelectedTracks(m_pSequence, tracks);
	const bool copySelected = !copyTrack && !keys.keys.empty();
	if (!copySelected && !CSequencerUtils::IsOneTrackSelected(tracks))
		return false;
	CSequencerNode* sourceNode = nullptr;
	for (const auto& key : keys.keys)
	{
		if (sourceNode && sourceNode != key.pNode)
		{
			if (promptAllowed)
				CQuestionDialog::SWarning(tr("Copy Keys"), tr("Copying aborted. Select keys in a single node."));
			return false;
		}
		sourceNode = key.pNode;
	}
	XmlNodeRef copyNode = XmlHelpers::CreateXmlNode("CopyKeysNode");
	if (copySelected)
	{
		float startTime = keys.keys.front().fTime;
		for (const auto& key : keys.keys)
			startTime = min(startTime, key.fTime);
		CSequencerTrack* previous = nullptr;
		int firstTrack = -1;
		for (const auto& key : keys.keys)
		{
			if (previous == key.pTrack)
				continue;
			int trackOffset = 0;
			for (int i = 0; i < key.pNode->GetTrackCount(); ++i)
			{
				CSequencerTrack* candidate = key.pNode->GetTrackByIndex(i);
				if (candidate == key.pTrack)
				{
					if (firstTrack < 0)
						firstTrack = trackOffset;
					trackOffset -= firstTrack;
					break;
				}
				if (candidate->GetParameterType() == key.pTrack->GetParameterType())
					++trackOffset;
			}
			XmlNodeRef child = copyNode->newChild("Track");
			child->setAttr("paramId", key.pTrack->GetParameterType());
			child->setAttr("paramIndex", trackOffset);
			key.pTrack->SerializeSelection(child, false, true, -startTime);
			previous = key.pTrack;
		}
	}
	else
	{
		for (const auto& selectedTrack : tracks.tracks)
		{
			XmlNodeRef child = copyNode->newChild("Track");
			child->setAttr("paramId", selectedTrack.pTrack->GetParameterType());
			selectedTrack.pTrack->SerializeSelection(child, false, false, 0.0f);
		}
	}
	m_bUseClipboard = useClipboard;
	if (useClipboard)
	{
		CClipboard clipboard;
		clipboard.Put(copyNode, "Track view keys");
	}
	else
		m_dragClipboard = copyNode;
	return true;
}

void CSequencerDopeSheetBase::CopyTrack() { CopyKeys(true, true, true); }

void CSequencerDopeSheetBase::StartDraggingKeys(SSequencerPoint point)
{
	if (!m_pSequence)
		return;
	CSequencerUtils::SelectedKeys keys;
	CSequencerUtils::GetSelectedKeys(m_pSequence, keys);
	if (keys.keys.empty())
		return;
	for (const auto& key : keys.keys)
		if (!key.pTrack->CanMoveKey(key.nKey) || key.pNode != keys.keys.front().pNode)
			return;
	m_startDragMouseOverItemID = ItemFromPoint(point);
	m_mouseMoveStartTimeOffset = TimeFromPointUnsnapped(point) - std::min_element(keys.keys.begin(), keys.keys.end(), [](const auto& a, const auto& b) { return a.fTime < b.fTime; })->fTime;
	if (CopyKeys(false, false))
	{
		DelSelectedKeys(false, false, true);
		StartPasteKeys();
	}
}

void CSequencerDopeSheetBase::StartPasteKeys()
{
	if (!m_pSequence)
		return;
	CAnimSequenceUndo undo(m_pSequence, "Paste Keys");
	m_prePasteSheetData = XmlHelpers::CreateXmlNode("PrePaste");
	SerializeTracks(m_prePasteSheetData);
	m_mouseMode = MOUSE_MODE_PASTE_DRAGTIME;
	SetMouseCursor(m_crsLeftRight);
	grabMouse();
	PasteKeys(nullptr, nullptr, TimeFromPointUnsnapped(m_mouseOverPos) - m_mouseMoveStartTimeOffset);
}

void CSequencerDopeSheetBase::FinalizePasteKeys()
{
	GetIEditorImpl()->GetIUndoManager()->Accept("Paste Keys");
	if (QWidget::mouseGrabber() == this)
		releaseMouse();
	m_mouseMode = MOUSE_MODE_NONE;
	m_prePasteSheetData = nullptr;
	SetMouseCursor(Qt::ArrowCursor);
}

void CSequencerDopeSheetBase::SerializeTracks(XmlNodeRef& destination)
{
	if (!m_pSequence)
		return;
	for (int nodeIndex = 0; nodeIndex < m_pSequence->GetNodeCount(); ++nodeIndex)
	{
		CSequencerNode* node = m_pSequence->GetNode(nodeIndex);
		XmlNodeRef nodeXml = destination->newChild(node->GetName());
		for (int trackIndex = 0; trackIndex < node->GetTrackCount(); ++trackIndex)
		{
			CSequencerTrack* track = node->GetTrackByIndex(trackIndex);
			XmlNodeRef trackXml = nodeXml->newChild("track");
			if (track->GetParameterType() != SEQUENCER_PARAM_TRANSITIONPROPS)
				track->Serialize(trackXml, false);
		}
	}
}

void CSequencerDopeSheetBase::DeserializeTracks(const XmlNodeRef& source)
{
	if (!m_pSequence || !source)
		return;
	for (int nodeIndex = 0; nodeIndex < m_pSequence->GetNodeCount() && nodeIndex < source->getChildCount(); ++nodeIndex)
	{
		CSequencerNode* node = m_pSequence->GetNode(nodeIndex);
		XmlNodeRef nodeXml = source->getChild(nodeIndex);
		for (int trackIndex = 0; trackIndex < node->GetTrackCount(); ++trackIndex)
		{
			CSequencerTrack* track = node->GetTrackByIndex(trackIndex);
			if (track->GetParameterType() == SEQUENCER_PARAM_TRANSITIONPROPS)
				continue;
			for (int key = track->GetNumKeys() - 1; key >= 0; --key)
				track->RemoveKey(key);
			if (trackIndex < nodeXml->getChildCount())
				track->Serialize(nodeXml->getChild(trackIndex), true);
		}
	}
	m_pSequence->UpdateKeys();
}

bool CSequencerDopeSheetBase::PasteKeys(CSequencerNode* node, CSequencerTrack* destinationTrack, float timeOffset)
{
	if (!m_pSequence)
		return false;
	if (!node)
	{
		int item = ItemFromPoint(m_mouseOverPos);
		if (item < 0)
			item = m_startDragMouseOverItemID;
		if (item < 0 || item >= GetCount())
			return false;
		node = GetNode(item);
		destinationTrack = GetTrack(item);
	}
	if (!node || !destinationTrack)
		return false;
	CClipboard clipboard;
	if (m_bUseClipboard && clipboard.IsEmpty())
		return false;
	XmlNodeRef copyNode = m_bUseClipboard ? clipboard.Get() : m_dragClipboard;
	if (!copyNode || strcmp(copyNode->getTag(), "CopyKeysNode") != 0 || copyNode->getChildCount() == 0)
		return false;
	UnselectAllKeys(false);
	bool newTrackCreated = false;
	for (int index = 0; index < copyNode->getChildCount(); ++index)
	{
		XmlNodeRef trackXml = copyNode->getChild(index);
		int parameterValue = 0;
		uint32 parameterIndex = 0;
		trackXml->getAttr("paramId", parameterValue);
		trackXml->getAttr("paramIndex", parameterIndex);
		const auto parameter = static_cast<ESequencerParamType>(parameterValue);
		CSequencerTrack* track = copyNode->getChildCount() == 1 && destinationTrack->GetParameterType() == parameter
			? destinationTrack
			: node->GetTrackForParameter(parameter, parameterIndex);
		if (!track)
		{
			track = node->CreateTrack(parameter);
			newTrackCreated |= track != nullptr;
		}
		if (track)
			track->SerializeSelection(trackXml, true, true, timeOffset);
	}
	if (newTrackCreated)
		GetIEditorImpl()->Notify(eNotify_OnUpdateSequencer);
	m_bAnySelected = true;
	NotifyKeySelectionUpdate();
	update();
	return true;
}

void CSequencerDopeSheetBase::RecordTrackUndo(const Item& item)
{
	if (item.track)
	{
		CUndo undo("Track Modify");
		CUndo::Record(new CUndoSequencerSequenceModifyObject(item.track, m_pSequence));
	}
}

void CSequencerDopeSheetBase::SetKeyInfo(CSequencerTrack*, int, bool) { NotifyKeySelectionUpdate(); }

bool CSequencerDopeSheetBase::FindSingleSelectedKey(CSequencerTrack*& track, int& key)
{
	CSequencerUtils::SelectedKeys keys;
	CSequencerUtils::GetSelectedKeys(m_pSequence, keys);
	if (keys.keys.size() != 1)
		return false;
	track = keys.keys.front().pTrack;
	key = keys.keys.front().nKey;
	return true;
}

void CSequencerDopeSheetBase::UpdateAnimation(int item) { UpdateAnimation(GetTrack(item)); }
void CSequencerDopeSheetBase::UpdateAnimation(CSequencerTrack* track)
{
	++m_changeCount;
	if (track)
		track->OnChange();
}

void CSequencerDopeSheetBase::ShowKeyTooltip(CSequencerTrack* track, int key, int secondarySelection, SSequencerPoint point)
{
	if (!track || (m_lastTooltipPos.x == point.x && m_lastTooltipPos.y == point.y))
		return;
	m_lastTooltipPos = point;
	float time = secondarySelection ? track->GetSecondaryTime(key, secondarySelection) : track->GetKeyTime(key);
	const char* description = "";
	float duration = 0.0f;
	track->GetTooltip(key, description, duration);
	const QString prefix = m_tickDisplayMode == SEQTICK_INFRAMES
		? QString::number(pos_directed_rounding(time / m_snapFrameTime))
		: QString::number(time, 'f', 3);
	QToolTip::showText(mapToGlobal(point.ToQPoint()), QStringLiteral("%1, %2").arg(prefix, QString::fromUtf8(description)), this);
}

void CSequencerDopeSheetBase::ClearSelection()
{
	for (auto& item : m_tracks)
		item.bSelected = false;
	update();
}

void CSequencerDopeSheetBase::SelectItem(int item)
{
	if (item >= 0 && item < GetCount())
		m_tracks[item].bSelected = true;
	update();
}

bool CSequencerDopeSheetBase::IsSelectedItem(int item) { return item >= 0 && item < GetCount() && m_tracks[item].bSelected; }

bool CSequencerDopeSheetBase::GetSelectedTracks(std::vector<CSequencerTrack*>& tracks) const
{
	if (!m_pSequence)
		return false;
	CSequencerUtils::SelectedKeys keys;
	CSequencerUtils::GetSelectedKeys(m_pSequence, keys);
	for (const auto& key : keys.keys)
		stl::push_back_unique(tracks, key.pTrack);
	CSequencerUtils::SelectedTracks selectedTracks;
	CSequencerUtils::GetSelectedTracks(m_pSequence, selectedTracks);
	for (const auto& selected : selectedTracks.tracks)
		stl::push_back_unique(tracks, selected.pTrack);
	return !tracks.empty();
}

bool CSequencerDopeSheetBase::GetSelectedNodes(std::vector<CSequencerNode*>& nodes) const
{
	if (!m_pSequence)
		return false;
	CSequencerUtils::SelectedKeys keys;
	CSequencerUtils::GetSelectedKeys(m_pSequence, keys);
	for (const auto& key : keys.keys)
		stl::push_back_unique(nodes, key.pNode);
	CSequencerUtils::SelectedTracks tracks;
	CSequencerUtils::GetSelectedTracks(m_pSequence, tracks);
	for (const auto& selected : tracks.tracks)
		stl::push_back_unique(nodes, selected.pNode);
	return !nodes.empty();
}

void CSequencerDopeSheetBase::OffsetKey(CSequencerTrack* track, int keyIndex, float timeOffset) const
{
	if (m_secondarySelection)
		track->SetSecondaryTime(keyIndex, m_secondarySelection, track->GetSecondaryTime(keyIndex, m_secondarySelection) + timeOffset);
	else
		track->SetKeyTime(keyIndex, track->GetKeyTime(keyIndex) + timeOffset);
}

void CSequencerDopeSheetBase::NotifyKeySelectionUpdate()
{
	GetIEditorImpl()->Notify(eNotify_OnUpdateSequencerKeySelection);
	setFocus(Qt::OtherFocusReason);
}

bool CSequencerDopeSheetBase::IsOkToAddKeyHere(const CSequencerTrack* track, float time) const
{
	if (!track || !track->CanAddKey(time))
		return false;
	for (int key = 0; key < track->GetNumKeys(); ++key)
		if (fabsf(track->GetKeyTime(key) - time) < 0.05f)
			return false;
	return true;
}

float CSequencerDopeSheetBase::MagnetSnap(float time, const CSequencerNode*) const
{
	if (!m_pSequence)
		return time;
	CSequencerUtils::SelectedKeys keys;
	CSequencerUtils::GetKeysInTimeRange(m_pSequence, keys, time - MagnetMargin / m_timeScale, time + MagnetMargin / m_timeScale);
	float best = time;
	float difference = FLT_MAX;
	for (const auto& key : keys.keys)
	{
		const float candidate = fabsf(time - key.fTime);
		if (candidate < difference)
		{
			difference = candidate;
			best = key.fTime;
		}
	}
	return best;
}

float CSequencerDopeSheetBase::FrameSnap(float time) const { return static_cast<float>(floor(time / m_snapFrameTime + 0.5) * m_snapFrameTime); }

int CSequencerDopeSheetBase::GetAboveKey(CSequencerTrack*&) { return -1; }
int CSequencerDopeSheetBase::GetBelowKey(CSequencerTrack*&) { return -1; }
int CSequencerDopeSheetBase::GetRightKey(CSequencerTrack*& track)
{
	int key = 0;
	return FindSingleSelectedKey(track, key) && track->GetNumKeys() ? (key + 1) % track->GetNumKeys() : -1;
}
int CSequencerDopeSheetBase::GetLeftKey(CSequencerTrack*& track)
{
	int key = 0;
	return FindSingleSelectedKey(track, key) && track->GetNumKeys() ? (key + track->GetNumKeys() - 1) % track->GetNumKeys() : -1;
}

void CSequencerDopeSheetBase::ShowKeyPropertyCtrlOnSpot(int x, int y, bool multipleKeysSelected, bool keyChangeInSameTrack)
{
	if (!m_keyPropertiesDlg)
		return;
	if (!m_pPropsOnSpotPopup)
	{
		auto* popup = new QFrame(nullptr, Qt::Tool | Qt::FramelessWindowHint);
		popup->setFrameShape(QFrame::StyledPanel);
		auto* layout = new QVBoxLayout(popup);
		layout->setContentsMargins(1, 1, 1, 1);
		m_pPropsOnSpot = new QVarBlockPropertyTree(popup);
		layout->addWidget(m_pPropsOnSpot);
		m_pPropsOnSpotPopup = popup;
		keyChangeInSameTrack = false;
	}
	m_pPropsOnSpotPopup->setGeometry(x, y, 260, 240);
	if (keyChangeInSameTrack)
	{
		m_pPropsOnSpot->ClearSelection();
		m_pPropsOnSpot->ReloadValues();
	}
	else
		m_keyPropertiesDlg->PopulateVariables(*m_pPropsOnSpot);
	m_pPropsOnSpot->SetDisplayOnlyModified(multipleKeysSelected);
	m_pPropsOnSpotPopup->show();
	m_pPropsOnSpotPopup->raise();
}

void CSequencerDopeSheetBase::HideKeyPropertyCtrlOnSpot()
{
	if (m_pPropsOnSpotPopup)
	{
		m_pPropsOnSpotPopup->hide();
		m_pPropsOnSpot->ClearSelection();
	}
}

void CSequencerDopeSheetBase::OnEditorNotifyEvent(EEditorNotifyEvent event)
{
	if (event == eNotify_OnUpdateSequencerKeys)
	{
		++m_changeCount;
		update();
	}
	else if (event == eNotify_OnBeginGameMode)
		m_storedTime = m_currentTime;
}

bool CSequencerDopeSheetBase::IsPointValidForFragmentInPreviewDrop(const SSequencerPoint& point, const QMimeData* data) const
{
	const QByteArray payload = MannequinDragDropHelpers::GetFragmentPayload(data);
	if (payload.isEmpty() || !CMannequinDialog::GetCurrentInstance()->IsPreviewerActive() || m_rcTimeline.PtInRect(point))
		return false;
	if (payload.size() != sizeof(MannequinDragDropHelpers::SFragmentData))
		return false;
	const auto* fragment = reinterpret_cast<const MannequinDragDropHelpers::SFragmentData*>(payload.constData());
	const int item = ItemFromPoint(point);
	CSequencerTrack* track = GetTrack(item);
	if (!track || track->GetParameterType() != SEQUENCER_PARAM_FRAGMENTID || LastKeyFromPoint(point, true) >= 0 || !IsOkToAddKeyHere(track, TimeFromPoint(point)))
		return false;
	auto* fragmentTrack = static_cast<CFragmentTrack*>(track);
	const ActionScopes scopes = CMannequinDialog::GetCurrentInstance()->Contexts()->m_controllerDef->GetScopeMask(fragment->fragID, fragment->tagState);
	return (scopes & BIT64(fragmentTrack->GetScopeData().scopeID)) != 0;
}

bool CSequencerDopeSheetBase::CreatePointForFragmentInPreviewDrop(const SSequencerPoint& point, const QMimeData* data)
{
	if (!IsPointValidForFragmentInPreviewDrop(point, data))
		return false;
	const QByteArray payload = MannequinDragDropHelpers::GetFragmentPayload(data);
	const auto* fragment = reinterpret_cast<const MannequinDragDropHelpers::SFragmentData*>(payload.constData());
	const int item = ItemFromPoint(point);
	CSequencerTrack* track = GetTrack(item);
	const float time = max(0.0f, TimeFromPoint(point));
	RecordTrackUndo(GetItem(item));
	const int key = track->CreateKey(time);
	CFragmentKey fragmentKey;
	fragmentKey.m_time = time;
	fragmentKey.fragmentID = fragment->fragID;
	fragmentKey.fragOptionIdx = fragment->option;
	fragmentKey.tagStateFull = fragment->tagState;
	track->SetKey(key, &fragmentKey);
	UnselectAllKeys(false);
	track->SelectKey(key, true);
	m_bAnySelected = true;
	UpdateAnimation(track);
	update();
	return true;
}

bool CSequencerDopeSheetBase::IsPointValidForAnimationInLayerDrop(const SSequencerPoint& point, const QMimeData* data) const
{
	const QByteArray payload = MannequinDragDropHelpers::GetAnimationPayload(data);
	if (payload.isEmpty() || !CMannequinDialog::GetCurrentInstance()->IsFragmentEditorActive() || m_rcTimeline.PtInRect(point))
		return false;
	const string animationName(payload.constData());
	const int item = ItemFromPoint(point);
	CSequencerTrack* track = GetTrack(item);
	if (animationName.empty() || !track || track->GetParameterType() != SEQUENCER_PARAM_ANIMLAYER || FirstKeyFromPoint(point, true) >= 0 || !IsOkToAddKeyHere(track, TimeFromPoint(point)))
		return false;
	return static_cast<CClipTrack*>(track)->GetContext()->animSet->GetAnimIDByName(animationName) >= 0;
}

bool CSequencerDopeSheetBase::CreatePointForAnimationInLayerDrop(const SSequencerPoint& point, const QMimeData* data)
{
	if (!IsPointValidForAnimationInLayerDrop(point, data))
		return false;
	const QByteArray payload = MannequinDragDropHelpers::GetAnimationPayload(data);
	const int item = ItemFromPoint(point);
	auto* track = static_cast<CClipTrack*>(GetTrack(item));
	const float time = TimeFromPoint(point);
	RecordTrackUndo(GetItem(item));
	const int key = track->CreateKey(time);
	CClipKey clipKey;
	clipKey.m_time = time;
	clipKey.SetAnimation(payload.constData(), track->GetContext()->animSet);
	track->SetKey(key, &clipKey);
	UnselectAllKeys(false);
	track->SelectKey(key, true);
	m_bAnySelected = true;
	UpdateAnimation(track);
	update();
	return true;
}

bool CSequencerDopeSheetBase::AddOrCheckoutFile(const string&) { return false; }
void CSequencerDopeSheetBase::TryOpenFile(const string&, const string&, const string&) const {}
CSequencerDopeSheetBase::EDSSourceControlResponse CSequencerDopeSheetBase::TryGetLatestOnFiles(const std::vector<string>&, bool) const { return SOURCE_CONTROL_UNAVAILABLE; }
CSequencerDopeSheetBase::EDSSourceControlResponse CSequencerDopeSheetBase::TryCheckoutFiles(const std::vector<string>&, bool) const { return SOURCE_CONTROL_UNAVAILABLE; }
