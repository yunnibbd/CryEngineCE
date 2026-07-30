// Copyright 2005-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "WaveGraphCtrl.h"

#include <Mmsystem.h>
#include <QMouseEvent>
#include <QPainter>
#include <QPaintEvent>
#include <QResizeEvent>
#include <QTimerEvent>

LINK_SYSTEM_LIBRARY("Winmm.lib")

namespace
{
constexpr int kActiveBackground = 190;
constexpr int kGridColor = 110;

template<typename F>
void IterateGrid(F& callback, float minPixelsPerTick, float zoomX, float originX, float fps, int left, int right)
{
	const float pixelsPerFrame = zoomX / fps;
	float framesPerTick = ceil(minPixelsPerTick / pixelsPerFrame);
	float scale = 1.0f;
	bool foundScale = false;
	int iterations = 0;
	for (float orderOfMagnitude = 1.0f; !foundScale && iterations < 1000; orderOfMagnitude *= 10.0f)
	{
		for (float candidate : { 1.0f, 2.0f, 5.0f })
		{
			scale = candidate * orderOfMagnitude;
			if (framesPerTick <= scale + 0.1f)
			{
				framesPerTick = scale;
				foundScale = true;
				break;
			}
		}
		++iterations;
	}

	const float pixelsPerTick = pixelsPerFrame * framesPerTick;
	const float timeAtLeft = -left / zoomX + originX;
	const float frameAtLeft = ceil(timeAtLeft * fps / framesPerTick) * framesPerTick;
	const float firstTick = floor((frameAtLeft / fps - originX) * zoomX + 0.5f) + left;
	int frame = int(frameAtLeft);
	for (float tickX = firstTick; tickX < right && iterations < 11000; tickX += pixelsPerTick, ++iterations)
	{
		callback(frame, tickX);
		frame += int(framesPerTick);
	}
}

class VerticalLineDrawer
{
public:
	VerticalLineDrawer(QPainter& painter, const QRect& rect)
		: m_painter(painter)
		, m_rect(rect)
	{}

	void operator()(int, int x)
	{
		m_painter.drawLine(x, m_rect.top(), x, m_rect.bottom());
	}

private:
	QPainter&    m_painter;
	const QRect& m_rect;
};
}

CWaveGraphCtrl::Grid::Grid()
	: zoom(1.0f, 1.0f)
	, origin(0.0f, 0.0f)
	, step(10.0f, 10.0f)
	, pixelsPerGrid(10.0f, 10.0f)
	, majorLines(2)
	, minPixelsPerGrid(50, 10)
	, maxPixelsPerGrid(100, 20)
	, firstGridLine(0, 0)
	, numGridLines(0, 0)
{}

Vec2 CWaveGraphCtrl::Grid::ClientToWorld(const QPoint& point) const
{
	return Vec2((point.x() - rect.left()) / zoom.x + origin.x, (point.y() - rect.top()) / zoom.y + origin.y);
}

QPoint CWaveGraphCtrl::Grid::WorldToClient(Vec2 value) const
{
	return QPoint(
		floor((value.x - origin.x) * zoom.x + 0.5f) + rect.left(),
		floor((value.y - origin.y) * zoom.y + 0.5f) + rect.top());
}

void CWaveGraphCtrl::Grid::SetZoom(Vec2 newZoom, const QPoint& center)
{
	newZoom.x = max(newZoom.x, 0.01f);
	newZoom.y = max(newZoom.y, 0.01f);
	const Vec2 previousZoom = zoom;
	zoom = newZoom;
	const float x = center.x() - rect.left();
	const float y = center.y() - rect.top();
	origin.x = -(x / zoom.x - x / previousZoom.x - origin.x);
	origin.y = -(y / zoom.y - y / previousZoom.y - origin.y);
}

void CWaveGraphCtrl::Grid::CalculateGridLines()
{
	pixelsPerGrid = zoom;
	step = Vec2(1.0f, 1.0f);
	majorLines = 2;

	int iterations = 0;
	if (pixelsPerGrid.x <= minPixelsPerGrid.x())
	{
		while (pixelsPerGrid.x <= minPixelsPerGrid.x() && iterations++ < 1000)
		{
			step.x *= majorLines;
			pixelsPerGrid.x = step.x * zoom.x;
		}
	}
	else
	{
		while (pixelsPerGrid.x >= maxPixelsPerGrid.x() && iterations++ < 1000)
		{
			step.x /= majorLines;
			pixelsPerGrid.x = step.x * zoom.x;
		}
	}
	iterations = 0;
	if (pixelsPerGrid.y <= minPixelsPerGrid.y())
	{
		while (pixelsPerGrid.y <= minPixelsPerGrid.y() && iterations++ < 1000)
		{
			step.y *= majorLines;
			pixelsPerGrid.y = step.y * zoom.y;
		}
	}
	else
	{
		while (pixelsPerGrid.y >= maxPixelsPerGrid.y() && iterations++ < 1000)
		{
			step.y /= majorLines;
			pixelsPerGrid.y = step.y * zoom.y;
		}
	}

	firstGridLine = QPoint(origin.x / step.x, origin.y / step.y);
	numGridLines = QPoint((rect.width() / zoom.x) / step.x + 1, (rect.height() / zoom.y) / step.y + 1);
}

int CWaveGraphCtrl::Grid::GetGridLineY(int gridLineY) const
{
	return floor((gridLineY * step.y - origin.y) * zoom.y + 0.5f);
}

CWaveGraphCtrl::CWaveGraphCtrl(QWidget* pParent)
	: QWidget(pParent)
	, m_nWaveformBeingDragged(-1)
	, m_editMode(eNothingMode)
	, m_pContext(nullptr)
	, m_fTimeMarker(0.0f)
	, m_lastTimeCheck(timeGetTime())
	, m_nLeftOffset(40)
	, m_bScrubbing(false)
	, m_nTimer(-1)
	, m_bPlaying(false)
	, m_fPlaybackSpeed(1.0f)
{
	m_timeRange.Set(0, 1);
	setMouseTracking(true);
	setAutoFillBackground(false);
	UpdateRects();
}

CWaveGraphCtrl::~CWaveGraphCtrl()
{
	if (m_nTimer != -1)
		killTimer(m_nTimer);
}

void CWaveGraphCtrl::SetNotifyCallback(std::function<void(int, const void*)> callback)
{
	m_notifyCallback = std::move(callback);
}

int CWaveGraphCtrl::AddWaveform()
{
	const int index = int(m_waveforms.size());
	m_waveforms.resize(m_waveforms.size() + 1);
	m_waveforms[index].itSound = m_soundCache.end();
	update();
	return index;
}

void CWaveGraphCtrl::DeleteWaveform(int index)
{
	if (index < 0 || index >= int(m_waveforms.size()))
		return;
	m_waveforms.erase(m_waveforms.begin() + index);
	update();
}

int CWaveGraphCtrl::GetWaveformCount()
{
	return int(m_waveforms.size());
}

void CWaveGraphCtrl::SetWaveformTime(int index, float time)
{
	if (index < 0 || index >= int(m_waveforms.size()))
		return;
	m_waveforms[index].time = time;
	update();
}

void CWaveGraphCtrl::LoadWaveformSound(int, const string&)
{
	m_bScrubbing = false;
	m_lastTimeCheck = timeGetTime();
}

void CWaveGraphCtrl::DeleteUnusedSounds()
{
}

float CWaveGraphCtrl::GetWaveformLength(int)
{
	return 0.0f;
}

void CWaveGraphCtrl::SetWaveformTextString(int waveformIndex, const string& text)
{
	if (waveformIndex < 0 || waveformIndex >= int(m_waveforms.size()))
		return;
	m_waveforms[waveformIndex].text = text;
	update();
}

void CWaveGraphCtrl::SetContext(CFacialEdContext* pContext)
{
	if (m_pContext == pContext)
		return;
	m_pContext = pContext;
	if (m_pContext)
		m_pContext->RegisterListener(this);
}

void CWaveGraphCtrl::OnFacialEdEvent(EFacialEdEvent, IFacialEffector*, int, IFacialAnimChannel**)
{
}

void CWaveGraphCtrl::UpdateRects()
{
	m_rcClient = rect();
	m_rcWaveGraph = m_rcClient;
	m_rcWaveGraph.setLeft(min(m_nLeftOffset, m_rcWaveGraph.right()));
	m_grid.rect = m_rcWaveGraph;
}

void CWaveGraphCtrl::resizeEvent(QResizeEvent* pEvent)
{
	QWidget::resizeEvent(pEvent);
	UpdateRects();
}

void CWaveGraphCtrl::paintEvent(QPaintEvent* pEvent)
{
	Q_UNUSED(pEvent);
	QPainter painter(this);
	painter.fillRect(rect(), QColor(160, 160, 160));
	m_grid.CalculateGridLines();
	DrawGrid(painter);
	DrawWaveGraph(painter);
	DrawTimeMarker(painter);
}

void CWaveGraphCtrl::DrawTimeMarker(QPainter& painter)
{
	const QPoint point = WorldToClient(Vec2(m_fTimeMarker, 0));
	if (point.x() < m_rcWaveGraph.left() || point.x() > m_rcWaveGraph.right())
		return;
	painter.setPen(QPen(QColor(255, 0, 255), 1));
	painter.drawLine(point.x(), m_rcWaveGraph.top() + 1, point.x(), m_rcWaveGraph.bottom() - 1);
}

void CWaveGraphCtrl::DrawGrid(QPainter& painter)
{
	const QPoint start = WorldToClient(Vec2(m_timeRange.start, 0));
	const QPoint end = WorldToClient(Vec2(m_timeRange.end, 0));
	const QRect activeRect = QRect(QPoint(start.x() - 2, m_rcWaveGraph.top()), QPoint(end.x() + 2, m_rcWaveGraph.bottom())).intersected(m_rcWaveGraph);
	painter.fillRect(activeRect, QColor(kActiveBackground, kActiveBackground, kActiveBackground));

	const QColor gridColor(kGridColor, kGridColor, kGridColor);
	painter.setPen(QPen(gridColor, 1));
	const QRect leftRect(m_rcClient.left(), m_rcClient.top(), m_nLeftOffset, m_rcClient.height());
	painter.fillRect(leftRect, QColor(kActiveBackground, kActiveBackground, kActiveBackground));
	painter.drawLine(m_rcClient.left() + m_nLeftOffset, m_rcClient.top(), m_rcClient.left() + m_nLeftOffset, m_rcClient.bottom());
	painter.setPen(Qt::black);
	painter.drawText(QRect(m_rcClient.left(), m_rcWaveGraph.top(), m_nLeftOffset, m_rcWaveGraph.height()), Qt::AlignCenter, QStringLiteral("WAV"));

	QPen dashedPen(gridColor, 1, Qt::DashLine);
	painter.setPen(dashedPen);
	for (int gy = m_grid.firstGridLine.y(); gy < m_grid.firstGridLine.y() + m_grid.numGridLines.y() + 1; ++gy)
	{
		const int y = m_grid.GetGridLineY(gy);
		if (y < 0)
			continue;
		const int py = m_rcWaveGraph.bottom() - y;
		if (py >= m_rcWaveGraph.top() && py <= m_rcWaveGraph.bottom())
			painter.drawLine(m_rcWaveGraph.left(), py, m_rcWaveGraph.right(), py);
	}

	VerticalLineDrawer verticalLineDrawer(painter, m_rcWaveGraph);
	IterateGrid(verticalLineDrawer, 50.0f, m_grid.zoom.x, m_grid.origin.x, FACIAL_EDITOR_FPS, m_grid.rect.left(), m_grid.rect.right());

	painter.setPen(QPen(QColor(110, 100, 100), 2));
	const QPoint origin = WorldToClient(Vec2(0, 0));
	painter.drawLine(m_rcWaveGraph.left(), origin.y(), m_rcWaveGraph.right(), origin.y());
	if (origin.x() > m_rcWaveGraph.left() && origin.x() < m_rcWaveGraph.right())
		painter.drawLine(origin.x(), m_rcWaveGraph.top(), origin.x(), m_rcWaveGraph.bottom());
}

void CWaveGraphCtrl::DrawWaveGraph(QPainter&)
{
	// Sound waveform decoding is disabled in the legacy implementation too.
}

int CWaveGraphCtrl::HitTestWaveforms(const QPoint&)
{
	return -1;
}

void CWaveGraphCtrl::SendNotification(int code, const void* pDetails)
{
	if (m_notifyCallback)
		m_notifyCallback(code, pDetails);
}

void CWaveGraphCtrl::mousePressEvent(QMouseEvent* pEvent)
{
	const QPoint point = pEvent->pos();
	if (pEvent->button() == Qt::RightButton)
	{
		WaveGraphCtrlRClickNotification notification;
		notification.waveformIndex = HitTestWaveforms(point);
		SendNotification(WAVECTRLN_RCLICK, &notification);
		pEvent->accept();
		return;
	}
	if (pEvent->button() != Qt::LeftButton)
	{
		QWidget::mousePressEvent(pEvent);
		return;
	}

	m_startClickPoint = point;
	if (pEvent->modifiers() & Qt::ControlModifier)
	{
		const int waveformIndex = HitTestWaveforms(point);
		if (waveformIndex >= 0)
		{
			m_editMode = eWaveDragMode;
			m_nWaveformBeingDragged = waveformIndex;
			SendNotification(WAVECTRLN_BEGIN_MOVE_WAVEFORM);
		}
	}
	else
	{
		m_editMode = eClickingMode;
		m_lastTimeCheck = timeGetTime();
		SetTimeMarkerInternal(max(m_timeRange.start, min(m_timeRange.end, FacialEditorSnapTimeToFrame(ClientToWorld(point).x))));
		SendNotification(WAVCTRLN_TIME_CHANGE);
		grabMouse();
	}
	pEvent->accept();
}

void CWaveGraphCtrl::mouseMoveEvent(QMouseEvent* pEvent)
{
	const QPoint point = pEvent->pos();
	switch (m_editMode)
	{
	case eWaveDragMode:
		{
			SendNotification(WAVECTRLN_RESET_CHANGES);
			WaveGraphCtrlWaveformChangeNotification notification;
			notification.waveformIndex = m_nWaveformBeingDragged;
			notification.deltaTime = (point.x() - m_startClickPoint.x()) / m_grid.zoom.x;
			SendNotification(WAVECTRLN_MOVE_WAVEFORMS, &notification);
		}
		break;
	case eClickingMode:
		if (point != m_startClickPoint)
		{
			m_editMode = eScrubbingMode;
			m_bScrubbing = true;
			m_lastTimeCheck = timeGetTime();
			const float time = min(m_timeRange.end, ClientToWorld(point).x);
			SetTimeMarkerInternal(time);
			StartSoundsAtTime(time, true);
			SendNotification(WAVCTRLN_TIME_CHANGE);
		}
		break;
	case eScrubbingMode:
		if (point != m_startClickPoint)
			SetTimeMarkerInternal(min(m_timeRange.end, ClientToWorld(point).x));
		break;
	default:
		break;
	}
	pEvent->accept();
}

void CWaveGraphCtrl::mouseReleaseEvent(QMouseEvent* pEvent)
{
	if (pEvent->button() != Qt::LeftButton)
	{
		QWidget::mouseReleaseEvent(pEvent);
		return;
	}
	const QPoint point = pEvent->pos();
	if (m_editMode == eScrubbingMode)
	{
		m_lastTimeCheck = timeGetTime();
		SetTimeMarkerInternal(min(m_timeRange.end, FacialEditorSnapTimeToFrame(ClientToWorld(point).x)));
		releaseMouse();
	}
	else if (m_editMode == eWaveDragMode)
	{
		SendNotification(WAVECTRLN_END_MOVE_WAVEFORM);
	}
	m_editMode = eNothingMode;
	m_bScrubbing = false;
	UpdatePlayback();
	pEvent->accept();
}

void CWaveGraphCtrl::StartPlayback()
{
	m_bPlaying = true;
	m_bScrubbing = false;
	m_lastTimeCheck = timeGetTime();
	UpdatePlayback();
}

void CWaveGraphCtrl::StopPlayback()
{
	m_bPlaying = false;
	m_fTimeMarker = 0.0f;
	update();
}

void CWaveGraphCtrl::PausePlayback()
{
	m_bPlaying = false;
}

void CWaveGraphCtrl::BeginScrubbing()
{
	m_bScrubbing = true;
}

void CWaveGraphCtrl::EndScrubbing()
{
	m_bScrubbing = false;
}

void CWaveGraphCtrl::SetPlaybackSpeed(float speed)
{
	m_fPlaybackSpeed = speed;
}

float CWaveGraphCtrl::GetPlaybackSpeed()
{
	return m_fPlaybackSpeed;
}

float CWaveGraphCtrl::GetTimeMarker()
{
	return m_fTimeMarker;
}

float CWaveGraphCtrl::CalculateTimeRange()
{
	return 1.0f;
}

void CWaveGraphCtrl::SetTimeMarker(float time)
{
	if (time == m_fTimeMarker)
		return;
	SetTimeMarkerInternal(time);
	StartSoundsAtTime(time, true);
}

void CWaveGraphCtrl::SetTimeMarkerInternal(float time)
{
	if (time == m_fTimeMarker)
		return;
	if (m_bScrubbing)
	{
		if (m_nTimer != -1)
			killTimer(m_nTimer);
		m_nTimer = startTimer(300);
	}
	m_fTimeMarker = time;
	update();
	UpdatePlayback();
}

void CWaveGraphCtrl::timerEvent(QTimerEvent* pEvent)
{
	if (m_nTimer != -1 && pEvent->timerId() == m_nTimer)
	{
		killTimer(m_nTimer);
		m_nTimer = -1;
		return;
	}
	QWidget::timerEvent(pEvent);
}

QPoint CWaveGraphCtrl::WorldToClient(Vec2 value)
{
	QPoint point = m_grid.WorldToClient(value);
	point.setY(m_rcWaveGraph.bottom() - point.y());
	return point;
}

Vec2 CWaveGraphCtrl::ClientToWorld(const QPoint& point)
{
	return m_grid.ClientToWorld(QPoint(point.x(), m_rcWaveGraph.bottom() - point.y()));
}

void CWaveGraphCtrl::SetZoom(Vec2 zoom, const QPoint& center)
{
	m_grid.SetZoom(zoom, QPoint(center.x(), m_rcWaveGraph.bottom() - center.y()));
	SetScrollOffset(m_grid.origin);
}

void CWaveGraphCtrl::SetZoom(Vec2 zoom)
{
	m_grid.zoom = zoom;
	SetScrollOffset(m_grid.origin);
}

void CWaveGraphCtrl::SetScrollOffset(Vec2 offset)
{
	m_grid.origin = offset;
	update();
}

void CWaveGraphCtrl::SetLeftOffset(int left)
{
	m_nLeftOffset = max(0, left);
	UpdateRects();
	update();
}

float CWaveGraphCtrl::FindEndOfWaveforms()
{
	return 0.0f;
}

void CWaveGraphCtrl::UpdatePlayback()
{
	if (!m_bPlaying || m_bScrubbing)
		return;
	const uint32 currentRealTime = timeGetTime();
	const float elapsedTime = float(currentRealTime - m_lastTimeCheck) / 1000.0f;
	float time = m_fTimeMarker + elapsedTime * m_fPlaybackSpeed;
	if (time > m_timeRange.end)
		time = m_timeRange.start;
	StartSoundsAtTime(time, false);
	if (time != m_fTimeMarker)
	{
		m_fTimeMarker = time;
		update();
	}
	m_lastTimeCheck = currentRealTime;
}

void CWaveGraphCtrl::StartSoundsAtTime(float, bool)
{
	// Audio playback is disabled, matching the previous implementation.
}
