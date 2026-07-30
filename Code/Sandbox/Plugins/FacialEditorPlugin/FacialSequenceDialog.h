// Copyright 2005-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include "FacialSlidersCtrl.h"
#include "FacialSequenceCurveEditor.h"
#include "Audio/WaveGraphCtrl.h"
#include "PhonemesCtrl.h"

#include <QTreeWidget>
#include <QWidget>

class QAction;
class QLineEdit;
class QToolButton;
class QWheelEvent;

//////////////////////////////////////////////////////////////////////////
class CFacialChannelTreeCtrl : public QTreeWidget
{
public:
	explicit CFacialChannelTreeCtrl(QWidget* pParent = nullptr);

	void                Reload();

	IFacialAnimChannel* GetSelectedChannel();
	IFacialAnimChannel* GetItemChannel(const QTreeWidgetItem* pItem) const;

	void                SetContext(CFacialEdContext* pContext);
	void                SelectChannel(IFacialAnimChannel* pChannel, bool bExclusive);

	std::vector<string> m_selectedChannelIDs;

private:
	void startDrag(Qt::DropActions supportedActions) override;
	void dragEnterEvent(QDragEnterEvent* pEvent) override;
	void dragMoveEvent(QDragMoveEvent* pEvent) override;
	void dropEvent(QDropEvent* pEvent) override;

	std::map<IFacialAnimChannel*, QTreeWidgetItem*> m_itemsMap;
	CFacialEdContext*                              m_pContext;
};

//////////////////////////////////////////////////////////////////////////
class CFacialSequenceDialog : public QWidget, public IFacialEdListener, public IEditorNotifyListener
{
public:
	explicit CFacialSequenceDialog(QWidget* pParent = nullptr);
	~CFacialSequenceDialog();

	void                            SetContext(CFacialEdContext* pContext);
	void                            LipSync(int waveformIndex);
	void                            RemoveSoundEntry(int waveformIndex);
	void                            ClearAllSoundEntries();
	IFacialAnimChannel*             GetLipSyncGroup();
	IFacialAnimChannel*             GetBakedLipSyncGroup();
	bool                            DoPhonemeExtraction(const string& wavFile, const string& text, struct IFacialAnimSequence* pSeq, int soundEntryIndex);
	_smart_ptr<IFacialAnimSequence> CreateSequenceWithSelectedExpressions();

	// IEditorNotifyListener implementation
	virtual void OnEditorNotifyEvent(EEditorNotifyEvent event);

	void         SetSmoothingSigma(float smoothingSigma)           { m_fSmoothingSigma = smoothingSigma; UpdateSmoothSplineSigma(); }
	float        GetSmoothingSigma() const                         { return m_fSmoothingSigma; }
	void         SetNoiseThreshold(float noiseThreshold)           { m_fNoiseThreshold = noiseThreshold; UpdateRemoveNoiseSigma(); }
	float        GetNoiseThreshold() const                         { return m_fNoiseThreshold; }
	void         SetKeyCleanupThreshold(float keyCleanupThreshold) { m_fKeyCleanupThreshold = keyCleanupThreshold; UpdateKeyCleanupErrorMax(); }
	float        GetKeyCleanupThreshold() const                    { return m_fKeyCleanupThreshold; }

	void         LoadSequenceSound(const string& filename);
	void         KeyAllSplines();
	void         SelectAllKeys();

protected:
	void         Update();

	void OnTreeRClick(const QPoint& point);
	void OnTreeSelChanged();
	void OnTreeItemExpanded(QTreeWidgetItem* pItem, bool expanded);
	void OnAddSelectedEffector();
	void OnNewFolder();
	void OnRenameFolder();
	void OnRemoveSelected();
	void OnWaveCtrlTimeChange();
	void OnSplineTimeChange(float time);
	void OnWaveScrollZoom();
	void OnWaveRClick(const WaveGraphCtrlRClickNotification& notification);
	void OnBeginMoveWaveform();
	void OnMoveWaveforms(const WaveGraphCtrlWaveformChangeNotification& notification);
	void OnResetWaveformChanges();
	void OnEndWaveformChanges();
	void OnSplineChange();
	void OnSplineBeginChange();

	void OnPhonemesBeforeChange();
	void OnPhonemesChange();
	void OnPhonemesPreview();
	void OnPhonemesClear();
	void OnPhonemesBake();

	void OnSplineCmd(unsigned cmd);

	void OnPlay();
	void OnStop();
	void OnSequenceProperties();
	void OnSpeedChange();
	void OnFrameChange();

	void OnZeroAll();
	void OnKeyAll();
	void OnSkeletonAnim();
	void OnCameraAnim();
	void OnOverlapSounds();
	void OnControlAmplitude();
	void OnSmoothSplineSigmaChange();
	void OnKeyCleanupErrorMaxChange();
	void OnRemoveNoiseSigmaChange();

	void wheelEvent(QWheelEvent* pEvent) override;

	//////////////////////////////////////////////////////////////////////////
	void SelectChannel(IFacialAnimChannel* pChannel, bool bExclusive);
	void SelectChannels(int numChannels, IFacialAnimChannel** ppChannels, bool bExclusive = true);
	void OnSelectionChange();
	void SyncZoom();
	void ReloadPhonemeCtrl();

	void OnTimeChanged();
	void OnSoundChanged();
	void AddPhonemeStrengthChannel();
	void AddVertexDragChannel();
	void AddBalanceChannel();
	void AddCategoryBalanceChannel();
	void AddLipsyncCategoryStrengthChannel();
	void AddProceduralStrengthChannel();
	void CleanupKeys();
	void SmoothKeys();
	void RemoveNoiseFromKeys();
	void AddLayerToChannel();
	void DeleteLayerOfChannel();
	void CollapseLayersForChannel();
	void InsertShapeIntoChannel();
	void InsertVisimeSeriesIntoChannel();

protected:
	virtual void        OnFacialEdEvent(EFacialEdEvent event, IFacialEffector* pEffector, int nChannelCount, IFacialAnimChannel** ppChannels);

	void                DisplayPlaybackSpeedInToolbar();
	float               ReadPlaybackSpeedFromToolbar();
	float               ReadFrameFromToolbar();
	float               ReadSmoothSigmaFromToolbar();
	float               ReadKeyCleanupErrorMaxFromToolbar();
	float               ReadRemoveNoiseSigmaFromToolbar();
	void                UpdateSkeletonAnimationStatus();
	void                UpdateCameraAnimationStatus();
	void                UpdateOverlapSoundStatus();
	void                UpdateControlAmplitudeStatus();
	void                UpdateSmoothSplineSigma();
	void                UpdateKeyCleanupErrorMax();
	void                UpdateRemoveNoiseSigma();

	void                ReloadWaveCtrlSounds();

private:
	void BuildUi();

	CFacialChannelTreeCtrl m_channelsCtrl;
	CFacialSequenceCurveEditor m_splineCtrl;
	IFacialAnimChannel*    m_pCurrent;
	QLineEdit*             m_pTimeEdit;
	QLineEdit*             m_pFrameEdit;
	QLineEdit*             m_pSpeedEdit;
	QAction*               m_pPlayAction;
	QAction*               m_pAnimSkeletonButton;
	QAction*               m_pAnimCameraButton;
	QAction*               m_pOverlapSoundsButton;
	QAction*               m_pControlAmplitudeButton;
	QLineEdit*             m_pSmoothValueEdit;
	QLineEdit*             m_pCleanupKeysValueEdit;
	QLineEdit*             m_pRemoveNoiseValueEdit;
	CWaveGraphCtrl         m_waveCtrl;
	CPhonemesCtrl          m_phonemesCtrl;

	CFacialEdContext*      m_pContext;
	bool                   m_bIgnoreSplineChangeEvents;

	float                  m_fSmoothingSigma;
	float                  m_fNoiseThreshold;
	float                  m_fKeyCleanupThreshold;
};
