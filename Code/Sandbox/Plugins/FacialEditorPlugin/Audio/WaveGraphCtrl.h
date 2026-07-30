// Copyright 2005-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include <CryAnimation/IFacialAnimation.h>
#include "../FacialEdContext.h"
#include "WaveFileReader.h"

#include <QPoint>
#include <QRect>
#include <QWidget>
#include <functional>

class QMouseEvent;
class QPaintEvent;
class QPainter;
class QResizeEvent;
class QTimerEvent;

#define WAVCTRLN_SCROLL_ZOOM          (0x0003)
#define WAVCTRLN_TIME_CHANGE          (0x0004)

struct WaveGraphCtrlWaveformChangeNotification
{
	int   waveformIndex;
	float deltaTime;
};

#define WAVECTRLN_BEGIN_MOVE_WAVEFORM (0x0005)
#define WAVECTRLN_MOVE_WAVEFORMS      (0x0006)
#define WAVECTRLN_RESET_CHANGES       (0x0007)
#define WAVECTRLN_END_MOVE_WAVEFORM   (0x0008)

struct WaveGraphCtrlRClickNotification
{
	int   waveformIndex;
};
#define WAVECTRLN_RCLICK (0x0009)

// Qt waveform/timeline surface. The audio decoding path is intentionally kept
// disabled, matching the legacy control, while timeline interaction remains live.
class CWaveGraphCtrl : public QWidget, public IFacialEdListener
{
public:
	explicit CWaveGraphCtrl(QWidget* pParent = nullptr);
	~CWaveGraphCtrl() override;

	void SetNotifyCallback(std::function<void(int, const void*)> callback);
	explicit operator bool() const { return true; }
	void RedrawWindow() { update(); }

	void  SetContext(CFacialEdContext* pContext);

	int   AddWaveform();
	void  DeleteWaveform(int index);
	int   GetWaveformCount();
	void  SetWaveformTime(int index, float time);
	void  LoadWaveformSound(int index, const string& soundFile);
	void  DeleteUnusedSounds();
	float GetWaveformLength(int waveformIndex);
	void  SetWaveformTextString(int waveformIndex, const string& text);

	void  SetTimeRange(const Range& range) { m_timeRange = range; update(); }
	void  SetTimeMarker(float time);
	float GetTimeMarker();

	float CalculateTimeRange();

	void  StartPlayback();
	void  StopPlayback();
	void  PausePlayback();

	void  BeginScrubbing();
	void  EndScrubbing();

	void  SetPlaybackSpeed(float speed);
	float GetPlaybackSpeed();

	Vec2   ClientToWorld(const QPoint& point);
	QPoint WorldToClient(Vec2 value);
	void   SetZoom(Vec2 zoom, const QPoint& center);
	void   SetZoom(Vec2 zoom);
	Vec2   GetZoom() const         { return m_grid.zoom; }
	void   SetScrollOffset(Vec2 offset);
	Vec2   GetScrollOffset() const { return m_grid.origin; }
	float  SnapTime(float time)    { return time; }
	float  SnapValue(float value)  { return value; }
	void   SetLeftOffset(int left);

	float FindEndOfWaveforms();
	void  UpdatePlayback();

	struct SoundCacheEntry {};
	typedef std::map<string, SoundCacheEntry> SoundCache;

	struct Waveform
	{
		Waveform() : time(0) {}
		float                time;
		string               text;
		SoundCache::iterator itSound;
	};

protected:
	void paintEvent(QPaintEvent* pEvent) override;
	void resizeEvent(QResizeEvent* pEvent) override;
	void mousePressEvent(QMouseEvent* pEvent) override;
	void mouseMoveEvent(QMouseEvent* pEvent) override;
	void mouseReleaseEvent(QMouseEvent* pEvent) override;
	void timerEvent(QTimerEvent* pEvent) override;

	void OnFacialEdEvent(EFacialEdEvent event, IFacialEffector* pEffector, int channelCount, IFacialAnimChannel** ppChannels) override;

private:
	enum EditMode
	{
		eNothingMode,
		eClickingMode,
		eScrubbingMode,
		eWaveDragMode
	};

	void DrawGrid(QPainter& painter);
	void DrawWaveGraph(QPainter& painter);
	void DrawTimeMarker(QPainter& painter);
	int  HitTestWaveforms(const QPoint& point);

	void SendNotification(int code, const void* pDetails = nullptr);
	void StartSoundsAtTime(float time, bool forceStart);
	void SetTimeMarkerInternal(float time);
	void UpdateRects();

	struct Grid
	{
		Grid();
		Vec2   ClientToWorld(const QPoint& point) const;
		QPoint WorldToClient(Vec2 value) const;
		void   SetZoom(Vec2 newZoom, const QPoint& center);
		void   CalculateGridLines();
		int    GetGridLineY(int gridLineY) const;

		Vec2   zoom;
		Vec2   origin;
		Vec2   step;
		Vec2   pixelsPerGrid;
		int    majorLines;
		QRect  rect;
		QPoint minPixelsPerGrid;
		QPoint maxPixelsPerGrid;
		QPoint firstGridLine;
		QPoint numGridLines;
	};

	int               m_nWaveformBeingDragged;
	QPoint            m_startClickPoint;
	QRect             m_rcClient;
	QRect             m_rcWaveGraph;
	EditMode          m_editMode;
	CFacialEdContext* m_pContext;
	std::function<void(int, const void*)> m_notifyCallback;
	Range             m_timeRange;
	float             m_fTimeMarker;
	uint32            m_lastTimeCheck;
	Grid              m_grid;
	int               m_nLeftOffset;
	bool              m_bScrubbing;
	SoundCache        m_soundCache;
	std::vector<Waveform> m_waveforms;
	int               m_nTimer;
	bool              m_bPlaying;
	float             m_fPlaybackSpeed;
};
