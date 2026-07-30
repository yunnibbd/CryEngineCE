// Copyright 2012-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include <ICryMannequin.h>

#include "MannequinEditorPage.h"
#include "Mannequin/MannequinBase.h"
#include "Mannequin/MannequinNodes.h"
#include "Mannequin/MannKeyPropertiesDlgFE.h"
#include "Mannequin/FragmentEditor.h"
#include "Objects/EntityScript.h"

struct SMannequinContexts;
class CMannequinModelViewport;
class CFragmentPlayback;
class CFragmentSequencePlayback;
class CPropertiesPanel;
class QAction;
class QLabel;
class QShowEvent;
class QSplitter;
class QToolBar;
class QWidget;

class CFragmentEditorPage : public CMannequinEditorPage
{
	Q_OBJECT

public:
	explicit CFragmentEditorPage(QWidget* pParent = nullptr);
	~CFragmentEditorPage() override;
	void Initialize();

	virtual CMannequinModelViewport* ModelViewport() const { return m_modelViewport; }
	virtual CMannFragmentEditor*     TrackPanel()          { return &m_wndTrackPanel; }
	virtual CMannNodesCtrl*          Nodes()               { return &m_wndNodes; }
	CMannKeyPropertiesDlgFE*         KeyProperties()       { return m_pKeyProperties; }

	void                             SaveLayout(const XmlNodeRef& xmlLayout);
	void                             LoadLayout(const XmlNodeRef& xmlLayout);

	virtual void                     ValidateToolbarButtonsState();
	void                             Update();
	void                             UpdateSelectedFragment();
	void                             CreateLocators();
	void                             CheckForLocatorChanges(const float lastTime, const float newTime);
	void                             OnSequenceRestart(float timePassed);
	void                             InitialiseToPreviewFile(const XmlNodeRef& xmlSequenceRoot);
	void                             Reset();

	void                             SetTimeToSelectedKey();
	void                             SetTime(float fTime);

	float                            GetMarkerTimeStart() const;
	float                            GetMarkerTimeEnd() const;

	void                             SetTagState(const FragmentID fragID, const SFragTagState& tagState);
	TagState                         GetGlobalTags() const { return m_globalTags; }

protected:
	void showEvent(QShowEvent* pEvent) override;

	void OnGoToStart();
	void OnGoToEnd();
	void OnPlay();
	void OnLoop();
	void OnToggle1P();
	void OnShowDebugOptions();
	void OnSetTimeToKey();
	void OnToggleTimelineUnits();
	void OnReloadAnimations();
	void OnToggleLookat();
	void OnClickRotateLocator();
	void OnClickTranslateLocator();
	void OnToggleShowSceneRoots();
	void OnToggleAttachToEntity();
	void OnPlayMenu();

private:
	void          InitToolbar();
	void          InstallAction(float time);
	void          PopulateTagList();
	void          SetTagStateOnCtrl(const SFragTagState& tagState);
	SFragTagState GetTagStateFromCtrl() const;
	void          OnInternalVariableChange(IVariable* pVar);
	void          UpdateToolbarState();
	void          SetTimeDisplay(float time);

	CPropertiesPanel*          m_pTagsPanel { nullptr };
	CMannFragmentEditor        m_wndTrackPanel;
	CMannNodesCtrl             m_wndNodes;
	CMannequinModelViewport*   m_modelViewport;
	QWidget*                   m_pViewportWidget { nullptr };
	CMannKeyPropertiesDlgFE*   m_pKeyProperties = nullptr;
	QSplitter*                 m_pMainSplitter { nullptr };
	QSplitter*                 m_pTopSplitter { nullptr };
	QSplitter*                 m_pTrackSplitter { nullptr };
	QToolBar*                  m_pToolBar { nullptr };
	QLabel*                    m_pTimeLabel { nullptr };
	QAction*                   m_pPlayAction { nullptr };
	QAction*                   m_pLoopAction { nullptr };
	QAction*                   m_pFirstPersonAction { nullptr };
	QAction*                   m_pLookAtAction { nullptr };
	QAction*                   m_pRotateAction { nullptr };
	QAction*                   m_pTranslateAction { nullptr };
	QAction*                   m_pAttachAction { nullptr };
	QAction*                   m_pSceneRootsAction { nullptr };

	SMannequinContexts*        m_contexts;

	float                      m_fTime;
	float                      m_playSpeed;
	bool                       m_bPlay;
	bool                       m_bLoop;
	bool                       m_draggingTime;
	bool                       m_bRestartingSequence;
	bool                       m_bRefreshingTagCtrl;
	bool                       m_bReadingTagCtrl;
	bool                       m_bTimeWasChanged;

	SLastChange                m_lastChange;
	TagState                   m_globalTags;
	TSmartPtr<CVarBlock>       m_tagVars;
	CTagControl                m_tagControls;

	CFragmentPlayback*         m_fragmentPlayback;
	CFragmentSequencePlayback* m_sequencePlayback;

};
