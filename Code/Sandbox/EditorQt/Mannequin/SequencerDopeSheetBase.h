// Copyright 2011-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include "IEditor.h"
#include "ISequencerSystem.h"
#include "SequencerNode.h"
#include "SequencerQtTypes.h"

#include <QWidget>

class CSequencerKeyPropertiesDlg;
class CSequencerNode;
class QDragEnterEvent;
class QDragMoveEvent;
class QDropEvent;
class QKeyEvent;
class QMimeData;
class QMouseEvent;
class QPaintEvent;
class QResizeEvent;
class QShowEvent;
class QVarBlockPropertyTree;
class QWheelEvent;

enum ESequencerActionMode
{
	SEQMODE_MOVEKEY = 1,
	SEQMODE_ADDKEY,
	SEQMODE_SLIDEKEY,
	SEQMODE_SCALEKEY,
};

enum ESequencerSnappingMode
{
	SEQKEY_SNAP_NONE = 0,
	SEQKEY_SNAP_TICK,
	SEQKEY_SNAP_MAGNET,
	SEQKEY_SNAP_FRAME,
};

enum ESequencerTickMode
{
	SEQTICK_INSECONDS = 0,
	SEQTICK_INFRAMES,
};

enum ESequencerKeyBitmaps
{
	SEQBMP_ERROR = 0,
	SEQBMP_TAGS,
	SEQBMP_FRAGMENTID,
	SEQBMP_ANIMLAYER,
	SEQBMP_PROCLAYER,
	SEQBMP_PARAMS,
	SEQBMP_TRANSITION
};

/** Qt timeline used by the Mannequin editors. */
class CSequencerDopeSheetBase : public QWidget, public IEditorNotifyListener
{
public:
	enum EDSRenderFlags
	{
		DRAW_BACKGROUND = 1 << 0,
		DRAW_HANDLES = 1 << 1,
		DRAW_NAMES = 1 << 2,
	};

	enum EDSSourceControlResponse
	{
		SOURCE_CONTROL_UNAVAILABLE = 0,
		USER_ABORTED_OPERATION,
		FAILED_OPERATION,
		SUCCEEDED_OPERATION,
	};

	struct Item
	{
		int nHeight = 16;
		_smart_ptr<CSequencerTrack> track;
		_smart_ptr<CSequencerNode> node;
		int paramId = 0;
		bool bSelected = false;

		Item() = default;
		explicit Item(int height)
			: nHeight(height)
		{}
		Item(CSequencerNode* pNode, int nParamId, CSequencerTrack* pTrack)
			: track(pTrack)
			, node(pNode)
			, paramId(nParamId)
		{}
		Item(int height, CSequencerNode* pNode, int nParamId, CSequencerTrack* pTrack)
			: nHeight(height)
			, track(pTrack)
			, node(pNode)
			, paramId(nParamId)
		{}
		Item(int height, CSequencerNode* pNode)
			: nHeight(height)
			, node(pNode)
		{}
	};

	explicit CSequencerDopeSheetBase(QWidget* pParent = nullptr);
	~CSequencerDopeSheetBase() override;

	bool IsDragging() const;
	void SetSequence(CSequencerSequence* pSequence) { m_pSequence = pSequence; update(); }
	void SetTimeScale(float timeScale, float anchorTime);
	float GetTimeScale() const { return m_timeScale; }
	void SetScrollOffset(int horizontalPosition);
	void SetTimeRange(float start, float end);
	virtual void SetCurrTime(float time, bool force = false);
	float GetCurrTime() const;
	void SetStartMarker(float time);
	void SetEndMarker(float time);
	void DelSelectedKeys(bool prompt, bool allowUndo = true, bool ignorePermission = false);
	void SetMouseActionMode(ESequencerActionMode mode);

	bool CanCopyPasteKeys();
	bool CopyPasteKeys();
	bool CopyKeys(bool promptAllowed = true, bool useClipboard = true, bool copyTrack = false);
	bool PasteKeys(CSequencerNode* pAnimNode, CSequencerTrack* pAnimTrack, float timeOffset);
	void StartDraggingKeys(SSequencerPoint point);
	void StartPasteKeys();
	void FinalizePasteKeys();
	void CopyTrack();
	void SerializeTracks(XmlNodeRef& destination);
	void DeserializeTracks(const XmlNodeRef& source);

	void ShowKeyPropertyCtrlOnSpot(int x, int y, bool multipleKeysSelected, bool keyChangeInSameTrack);
	void HideKeyPropertyCtrlOnSpot();
	bool SelectFirstKey();
	bool SelectFirstKey(ESequencerParamType type);
	void SetKeyPropertiesDlg(CSequencerKeyPropertiesDlg* pDialog) { m_keyPropertiesDlg = pDialog; }

	int GetCount() const { return static_cast<int>(m_tracks.size()); }
	void AddItem(const Item& item);
	const Item& GetItem(int item) const;
	CSequencerTrack* GetTrack(int item) const;
	CSequencerNode* GetNode(int item) const;
	int GetHorizontalExtent() const { return m_itemWidth; }
	bool GetSelectedTracks(std::vector<CSequencerTrack*>& tracks) const;
	bool GetSelectedNodes(std::vector<CSequencerNode*>& nodes) const;
	virtual void SetHorizontalExtent(int minimum, int maximum);
	virtual int ItemFromPoint(SSequencerPoint point) const;
	virtual int GetItemRect(int item, SSequencerRect& rect) const;
	virtual void InvalidateItem(int item);
	virtual void ResetContent() { m_tracks.clear(); update(); }
	void ClearSelection();
	void SelectItem(int item);
	bool IsSelectedItem(int item);

	void SetSnappingMode(ESequencerSnappingMode mode) { m_snappingMode = mode; }
	ESequencerSnappingMode GetSnappingMode() const { return m_snappingMode; }
	void SetSnapFPS(unsigned int fps) { m_snapFrameTime = fps == 0 ? 0.033333f : 1.0f / static_cast<float>(fps); }
	float GetSnapFps() const { return 1.0f / CLAMP(m_snapFrameTime, FLT_EPSILON, FLT_MAX); }
	ESequencerTickMode GetTickDisplayMode() const { return m_tickDisplayMode; }
	void SetTickDisplayMode(ESequencerTickMode mode)
	{
		m_tickDisplayMode = mode;
		SetTimeScale(GetTimeScale(), 0.0f);
	}

	void OnEditorNotifyEvent(EEditorNotifyEvent event) override;
	uint32 GetChangeCount() const { return m_changeCount; }
	const Range& GetMarkedTime() const { return m_timeMarked; }
	CSequencerSequence* GetSequence() { return m_pSequence; }

	bool IsPointValidForFragmentInPreviewDrop(const SSequencerPoint& point, const QMimeData* pData) const;
	bool CreatePointForFragmentInPreviewDrop(const SSequencerPoint& point, const QMimeData* pData);
	bool IsPointValidForAnimationInLayerDrop(const SSequencerPoint& point, const QMimeData* pData) const;
	bool CreatePointForAnimationInLayerDrop(const SSequencerPoint& point, const QMimeData* pData);

protected:
	void showEvent(QShowEvent* pEvent) override;
	void resizeEvent(QResizeEvent* pEvent) override;
	void paintEvent(QPaintEvent* pEvent) override;
	void wheelEvent(QWheelEvent* pEvent) override;
	void mousePressEvent(QMouseEvent* pEvent) override;
	void mouseReleaseEvent(QMouseEvent* pEvent) override;
	void mouseDoubleClickEvent(QMouseEvent* pEvent) override;
	void mouseMoveEvent(QMouseEvent* pEvent) override;
	void keyPressEvent(QKeyEvent* pEvent) override;
	void dragEnterEvent(QDragEnterEvent* pEvent) override;
	void dragMoveEvent(QDragMoveEvent* pEvent) override;
	void dropEvent(QDropEvent* pEvent) override;

	virtual void DrawControl(CSequencerCanvas* canvas, const SSequencerRect& updateRect);
	virtual void DrawTrack(int item, CSequencerCanvas* canvas, SSequencerRect& itemRect);
	virtual void DrawTicks(CSequencerCanvas* canvas, SSequencerRect& rect, Range& timeRange);
	void ComputeFrameSteps(const Range& visibleRange);
	void DrawTimeLineInFrames(CSequencerCanvas* canvas, SSequencerRect& rect, const QColor& lineColor, const QColor& textColor, double step);
	void DrawTimeLineInSeconds(CSequencerCanvas* canvas, SSequencerRect& rect, const QColor& lineColor, const QColor& textColor, double step);
	virtual void DrawTimeline(CSequencerCanvas* canvas, const SSequencerRect& updateRect);
	virtual void DrawSummary(CSequencerCanvas* canvas, SSequencerRect updateRect);
	virtual void DrawSelectedKeyIndicators(CSequencerCanvas* canvas);
	virtual void DrawKeys(CSequencerTrack* track, CSequencerCanvas* canvas, SSequencerRect& rect, Range& timeRange, EDSRenderFlags renderFlags);
	virtual void RedrawItem(int item);
	virtual int FirstKeyFromPoint(SSequencerPoint point, bool exact = false) const;
	virtual int LastKeyFromPoint(SSequencerPoint point, bool exact = false) const;
	virtual void SelectKeys(const SSequencerRect& rect);
	virtual void SelectAllKeysWithinTimeFrame(const SSequencerRect& rect);

	double GetTickTime() const;
	float TickSnap(float time) const;
	float MagnetSnap(float time, const CSequencerNode* node) const;
	float FrameSnap(float time) const;
	Range GetVisibleRange();
	Range GetTimeRange(SSequencerRect& rect);
	int TimeToClient(float time) const;
	float TimeFromPoint(SSequencerPoint point) const;
	float TimeFromPointUnsnapped(SSequencerPoint point) const;
	void UnselectAllKeys(bool notify);
	void OffsetSelectedKeys(float timeOffset, bool snapKeys);
	void ScaleSelectedKeys(float timeOffset, bool snapKeys);
	void CloneSelectedKeys();
	bool FindSingleSelectedKey(CSequencerTrack*& track, int& key);
	void SetKeyInfo(CSequencerTrack* track, int key, bool openWindow = false);
	void UpdateAnimation(int item);
	void UpdateAnimation(CSequencerTrack* track);
	void SetLeftOffset(int offset) { m_leftOffset = offset; }
	void SetMouseCursor(Qt::CursorShape cursor);
	void RecordTrackUndo(const Item& item);
	void ShowKeyTooltip(CSequencerTrack* track, int key, int secondarySelection, SSequencerPoint point);

	QColor m_bkgrBrush;
	QColor m_bkgrBrushEmpty;
	QColor m_selectedBrush;
	QColor m_timeBkgBrush;
	QColor m_timeHighlightBrush;
	QColor m_visibilityBrush;
	QColor m_selectTrackBrush;
	Qt::CursorShape m_currCursor = Qt::ArrowCursor;
	Qt::CursorShape m_crsLeftRight = Qt::SizeHorCursor;
	Qt::CursorShape m_crsAddKey = Qt::CrossCursor;
	Qt::CursorShape m_crsCross = Qt::CrossCursor;
	Qt::CursorShape m_crsMoveBlend = Qt::SplitHCursor;
	SSequencerRect m_rcClient;
	SSequencerPoint m_scrollOffset;
	SSequencerRect m_rcSelect;
	SSequencerRect m_rcTimeline;
	SSequencerRect m_rcSummary;
	SSequencerPoint m_lastTooltipPos;
	SSequencerPoint m_mouseDownPos;
	SSequencerPoint m_mouseOverPos;
	float m_mouseMoveStartTimeOffset = 0.0f;
	int m_mouseMoveStartTrackOffset = 0;
	bool m_bZoomDrag = false;
	bool m_bMoveDrag = false;
	bool m_bMouseOverKey = false;
	float m_timeScale = 1.0f;
	float m_currentTime = 40.0f;
	float m_storedTime = 40.0f;
	Range m_timeRange;
	Range m_realTimeRange;
	Range m_timeMarked;
	double m_ticksStep = 10.0;
	int m_mouseMode = 0;
	int m_mouseActionMode = SEQMODE_MOVEKEY;
	int m_actionMode = 0;
	bool m_bAnySelected = false;
	float m_keyTimeOffset = 0.0f;
	float m_grabOffset = 0.0f;
	int m_secondarySelection = 0;
	bool m_bUseClipboard = true;
	XmlNodeRef m_dragClipboard;
	XmlNodeRef m_prePasteSheetData;
	CSequencerKeyPropertiesDlg* m_keyPropertiesDlg = nullptr;
	QWidget* m_pPropsOnSpotPopup = nullptr;
	QVarBlockPropertyTree* m_pPropsOnSpot = nullptr;
	CSequencerTrack* m_pLastTrackSelectedOnSpot = nullptr;
	QFont m_descriptionFont;
	std::vector<Item> m_tracks;
	int m_itemWidth = 1000;
	int m_leftOffset = 0;
	int m_scrollMin = 0;
	int m_scrollMax = 1000;
	CSequencerSequence* m_pSequence = nullptr;
	bool m_bCursorWasInKey = false;
	float m_fJustSelected = 0.0f;
	bool m_bMouseMovedAfterRButtonDown = false;
	uint32 m_changeCount = 0;
	ESequencerSnappingMode m_snappingMode = SEQKEY_SNAP_NONE;
	double m_snapFrameTime = 1.0 / 30.0;
	ESequencerTickMode m_tickDisplayMode = SEQTICK_INSECONDS;
	double m_fFrameTickStep = 1.0;
	double m_fFrameLabelStep = 1.0;

	void OffsetKey(CSequencerTrack* track, int keyIndex, float timeOffset) const;
	void NotifyKeySelectionUpdate();
	bool IsOkToAddKeyHere(const CSequencerTrack* track, float time) const;
	void MouseMoveSelect(SSequencerPoint point);
	void MouseMoveMove(SSequencerPoint point, unsigned int flags);
	void MouseMoveDragTime(SSequencerPoint point, unsigned int flags);
	void MouseMoveOver(SSequencerPoint point);
	void MouseMovePaste(SSequencerPoint point, unsigned int flags);
	void MouseMoveDragEndMarker(SSequencerPoint point, unsigned int flags);
	void MouseMoveDragStartMarker(SSequencerPoint point, unsigned int flags);
	int GetAboveKey(CSequencerTrack*& track);
	int GetBelowKey(CSequencerTrack*& track);
	int GetRightKey(CSequencerTrack*& track);
	int GetLeftKey(CSequencerTrack*& track);
	bool AddOrCheckoutFile(const string& filename);
	void TryOpenFile(const string& relativePath, const string& fileName, const string& extension) const;
	EDSSourceControlResponse TryGetLatestOnFiles(const std::vector<string>& paths, bool promptUser = true) const;
	EDSSourceControlResponse TryCheckoutFiles(const std::vector<string>& paths, bool promptUser = true) const;

private:
	void UpdateClientGeometry();
	void OnLButtonDown(unsigned int flags, SSequencerPoint point);
	void OnLButtonUp(unsigned int flags, SSequencerPoint point);
	void OnLButtonDblClk(unsigned int flags, SSequencerPoint point);
	void OnRButtonDown(unsigned int flags, SSequencerPoint point);
	void OnMButtonDown(unsigned int flags, SSequencerPoint point);
	void OnMButtonUp(unsigned int flags, SSequencerPoint point);
	void OnMouseMove(unsigned int flags, SSequencerPoint point);
	void OnKeyDown(unsigned int key, Qt::KeyboardModifiers modifiers);
	static unsigned int MouseFlags(Qt::MouseButtons buttons, Qt::KeyboardModifiers modifiers);
	bool m_registeredNotify = false;
	int m_startDragMouseOverItemID = -1;
};
