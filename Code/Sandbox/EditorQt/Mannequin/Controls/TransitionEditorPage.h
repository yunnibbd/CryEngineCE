// Copyright 2013-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include <ICryMannequin.h>

#include "MannequinEditorPage.h"
#include "../MannequinBase.h"
#include "../MannequinNodes.h"
#include "Controls/PropertiesPanel.h"
#include "../MannKeyPropertiesDlgFE.h"
#include "Objects/EntityScript.h"

#include "MannDopeSheet.h"

struct SMannequinContexts;
class CMannequinModelViewport;
class CSequencerSequence;
class CFragmentSequencePlayback;
class CPropertiesPanel;
class QAction;
class QLabel;
class QShowEvent;
class QSplitter;
class QToolBar;
class QWidget;

class CTransitionEditorPage : public CMannequinEditorPage
{
	Q_OBJECT

public:
	explicit CTransitionEditorPage(QWidget* pParent = nullptr);
	~CTransitionEditorPage() override;
	void Initialize();

	virtual CMannequinModelViewport* ModelViewport() const   { return m_modelViewport; }
	virtual CMannDopeSheet*          TrackPanel()            { return &m_wndTrackPanel; }
	virtual CMannNodesCtrl*          Nodes()                 { return &m_wndNodes; }
	CMannKeyPropertiesDlgFE*         KeyProperties()         { return m_pKeyProperties; }

	CSequencerSequence*              Sequence() const        { return m_sequence.get(); }
	SFragmentHistoryContext*         FragmentHistory() const { return m_fragmentHistory.get(); }

	void                             SaveLayout(const XmlNodeRef& xmlLayout);
	void                             LoadLayout(const XmlNodeRef& xmlLayout);

	virtual void                     ValidateToolbarButtonsState();
	void                             Update();
	void                             PopulateAllClipTracks();
	void                             InsertContextHistoryItems(const SScopeData& scopeData, const float keyTime);
	void                             SetUIFromHistory();
	void                             SetHistoryFromUI();
	void                             OnUpdateTV(bool forceUpdate = false);
	void                             OnSequenceRestart(float newTime);
	void                             InitialiseToPreviewFile(const XmlNodeRef& xmlSequenceRoot);
	void                             SetTagState(const TagState& tagState);

	void                             SetTime(float fTime);

	float                            GetMarkerTimeStart() const;
	float                            GetMarkerTimeEnd() const;

	void                             LoadSequence(const int scopeContextIdx, const FragmentID fromID, const FragmentID toID, const SFragTagState fromFragTag, const SFragTagState toFragTag, const SFragmentBlendUid blendUid);
	void                             ClearSequence();

protected:
	void showEvent(QShowEvent* pEvent) override;

	void         OnGoToStart();
	void         OnGoToEnd();
	void         OnPlay();
	void         OnLoop();
	void         OnToggle1P();
	void         OnShowDebugOptions();
	void         OnToggleTimelineUnits();
	void         OnReloadAnimations();
	void         OnToggleLookat();
	void         OnClickRotateLocator();
	void         OnClickTranslateLocator();
	void         OnToggleShowSceneRoots();
	void         OnToggleAttachToEntity();
	void         OnPlayMenu();
	float        PopulateClipTracks(CSequencerNode* node, const int scopeID);

private:
	void          InitToolbar();

	void          PopulateTagList();
	void          SetTagStateOnCtrl(const SFragTagState& tagState);
	SFragTagState GetTagStateFromCtrl() const;
	void          OnInternalVariableChange(IVariable* pVar);
	void          ResetForcedBlend();
	void          SelectFirstKey();
	void          UpdateToolbarState();
	void          SetTimeDisplay(float time);

	CMannDopeSheet                           m_wndTrackPanel;
	CMannNodesCtrl                           m_wndNodes;
	CPropertiesPanel*                        m_pTagsPanel { nullptr };
	CMannequinModelViewport*                 m_modelViewport;
	QWidget*                                 m_pViewportWidget { nullptr };
	CMannKeyPropertiesDlgFE*                 m_pKeyProperties = nullptr;
	QSplitter*                               m_pMainSplitter { nullptr };
	QSplitter*                               m_pTopSplitter { nullptr };
	QSplitter*                               m_pTrackSplitter { nullptr };
	QToolBar*                                m_pToolBar { nullptr };
	QLabel*                                  m_pTimeLabel { nullptr };
	QAction*                                 m_pPlayAction { nullptr };
	QAction*                                 m_pLoopAction { nullptr };
	QAction*                                 m_pFirstPersonAction { nullptr };
	QAction*                                 m_pLookAtAction { nullptr };
	QAction*                                 m_pRotateAction { nullptr };
	QAction*                                 m_pTranslateAction { nullptr };
	QAction*                                 m_pAttachAction { nullptr };
	QAction*                                 m_pSceneRootsAction { nullptr };
	SMannequinContexts*                      m_contexts;
	CFragmentSequencePlayback*               m_sequencePlayback;

	std::unique_ptr<SFragmentHistoryContext> m_contextHistory;
	std::unique_ptr<SFragmentHistoryContext> m_fragmentHistory;
	_smart_ptr<CSequencerSequence>           m_sequence;

	float                m_fTime;
	float                m_fMaxTime;
	float                m_playSpeed;
	uint32               m_seed;
	bool                 m_bPlay;
	bool                 m_bLoop;
	bool                 m_draggingTime;
	bool                 m_bRestartingSequence;

	SLastChange          m_lastChange;
	TagState             m_tagState;
	bool                 m_bRefreshingTagCtrl;
	TSmartPtr<CVarBlock> m_tagVars;
	CTagControl          m_tagControls;

	SFragmentBlendUid    m_forcedBlendUid;

	FragmentID           m_fromID;
	FragmentID           m_toID;
	SFragTagState        m_fromFragTag;
	SFragTagState        m_toFragTag;
	ActionScopes         m_scopeMaskFrom;
	ActionScopes         m_scopeMaskTo;

};
