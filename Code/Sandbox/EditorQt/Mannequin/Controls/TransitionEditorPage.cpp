// Copyright 2013-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "TransitionEditorPage.h"

#include <ICryMannequinEditor.h>
#include <CryGame/IGameFramework.h>
#include <CryIcon.h>
#include <QAction>
#include <QCursor>
#include <QLabel>
#include <QMenu>
#include <QSettings>
#include <QShowEvent>
#include <QSplitter>
#include <QToolBar>
#include <QVBoxLayout>

#include "Mannequin/FragmentEditor.h"
#include "Mannequin/MannKeyPropertiesDlgFE.h"
#include "Mannequin/MannequinDialog.h"
#include "Mannequin/MannequinModelViewport.h"
#include "Mannequin/MannequinNodes.h"
#include "Mannequin/SequencerSequence.h"
#include "Mannequin/MannequinPlayback.h"
#include "Mannequin/FragmentTrack.h"
#include "Mannequin/SequenceAnalyzerNodes.h"
#include "Mannequin/MannDebugOptionsDialog.h"
#include <QT/Widgets/QVarBlockPropertyTree.h>
#include <QViewportPane.h>

namespace
{
static const float TRANSITION_MIN_TIME_RANGE = 1.0f;
static const int TRANSITION_CHAR_BUFFER_SIZE = 512;
};

#define SEQUENCE_FILE_FILTER "Sequence XML Files (*.xml)|*.xml"

//////////////////////////////////////////////////////////////////////////

CTransitionEditorPage::CTransitionEditorPage(QWidget* pParent)
	: CMannequinEditorPage(pParent)
	, m_contexts(NULL)
	, m_modelViewport(NULL)
	, m_sequence(NULL)
	, m_seed(0)
	, m_fromID(FRAGMENT_ID_INVALID)
	, m_toID(FRAGMENT_ID_INVALID)
	, m_fromFragTag()
	, m_toFragTag()
	, m_scopeMaskFrom(ACTION_SCOPES_NONE)
	, m_scopeMaskTo(ACTION_SCOPES_NONE)
{
}

CTransitionEditorPage::~CTransitionEditorPage()
{
	QSettings().setValue("Mannequin/TransitionEditor/TimelineUnits", m_wndTrackPanel.GetTickDisplayMode());
}

void CTransitionEditorPage::Initialize()
{
	m_contexts = CMannequinDialog::GetCurrentInstance()->Contexts();

	m_fTime = 0.0f;
	m_fMaxTime = 0.0f;
	m_playSpeed = 1.0f;
	m_bPlay = false;
	m_bLoop = false;
	m_draggingTime = false;
	m_bRefreshingTagCtrl = false;

	m_sequencePlayback = NULL;

	m_tagVars.reset(new CVarBlock());

	const char* SEQUENCE_NAME = "Transition Preview";
	m_sequence = new CSequencerSequence();
	m_sequence->SetName(SEQUENCE_NAME);

	m_modelViewport = new CMannequinModelViewport(eMEM_TransitionEditor);
	m_modelViewport->SetType(ET_ViewportModel);
	m_pViewportWidget = new QViewportWidget(m_modelViewport);
	m_pViewportWidget->setMinimumSize(50, 50);
	m_modelViewport->SetViewWidget(static_cast<QViewportWidget*>(m_pViewportWidget));

	m_wndTrackPanel.SetTimeRange(0, m_fMaxTime);
	m_wndTrackPanel.SetTimeScale(100, 0);
	m_wndTrackPanel.SetCurrTime(0);
	m_wndTrackPanel.SetSequence(m_sequence.get());

	// Nodes tree view
	m_wndNodes.SetKeyListCtrl(&m_wndTrackPanel);
	m_wndNodes.SetSequence(m_sequence.get());

	m_pKeyProperties = new CMannKeyPropertiesDlgFE();
	m_pKeyProperties->SetKeysCtrl(&m_wndTrackPanel);
	m_pKeyProperties->SetSequence(m_sequence.get());
	m_pKeyProperties->SetPropertyHeaderHidden(true);
	m_pTagsPanel = new CPropertiesPanel(this);
	m_pTagsPanel->SetTitle("Preview Filter Tags");
	m_pTagsPanel->GetPropertyCtrl()->setHeaderHidden(true);

	m_pMainSplitter = new QSplitter(Qt::Vertical, this);
	m_pMainSplitter->setChildrenCollapsible(false);
	m_pMainSplitter->setHandleWidth(4);
	m_pTopSplitter = new QSplitter(Qt::Horizontal, m_pMainSplitter);
	m_pTopSplitter->setChildrenCollapsible(false);
	m_pTopSplitter->setHandleWidth(4);
	m_pTopSplitter->addWidget(m_pViewportWidget);
	m_pTopSplitter->addWidget(m_pTagsPanel);
	m_pTopSplitter->setSizes({ 405, 365 });
	m_pTrackSplitter = new QSplitter(Qt::Horizontal, m_pMainSplitter);
	m_pTrackSplitter->setChildrenCollapsible(false);
	m_pTrackSplitter->setHandleWidth(4);
	m_pTrackSplitter->addWidget(&m_wndNodes);
	m_pTrackSplitter->addWidget(&m_wndTrackPanel);
	m_pTrackSplitter->addWidget(m_pKeyProperties);
	m_pTrackSplitter->setSizes({ 200, 290, 275 });
	m_pMainSplitter->addWidget(m_pTopSplitter);
	m_pMainSplitter->addWidget(m_pTrackSplitter);
	m_pMainSplitter->setSizes({ 470, 200 });

	auto* pLayout = new QVBoxLayout(this);
	pLayout->setContentsMargins(0, 0, 0, 0);
	pLayout->setSpacing(0);
	InitToolbar();
	pLayout->addWidget(m_pMainSplitter, 1);
	pLayout->addWidget(m_pToolBar);

	const int timelineUnits = QSettings().value("Mannequin/TransitionEditor/TimelineUnits", m_wndTrackPanel.GetTickDisplayMode()).toInt();
	if (timelineUnits != m_wndTrackPanel.GetTickDisplayMode())
		OnToggleTimelineUnits();
}

void CTransitionEditorPage::InitToolbar()
{
	m_pToolBar = new QToolBar(this);
	m_pToolBar->setMovable(false);
	m_pToolBar->setFloatable(false);
	m_pToolBar->setIconSize(QSize(16, 16));
	m_pToolBar->setToolButtonStyle(Qt::ToolButtonIconOnly);
	m_pToolBar->setFixedHeight(29);
	m_pToolBar->setStyleSheet(QStringLiteral("QToolBar { border-top: 1px solid rgb(28, 28, 28); spacing: 1px; }"));
	auto addAction = [this](const char* szIcon, const char* text, auto callback, bool checkable = false)
	{
		QAction* pAction = m_pToolBar->addAction(CryIcon(szIcon), tr(text));
		pAction->setCheckable(checkable);
		connect(pAction, &QAction::triggered, this, callback);
		return pAction;
	};
	addAction("icons:Trackview/Rewind_Backward_End.ico", "Start", [this]() { OnGoToStart(); });
	addAction("icons:Trackview/Rewind_Forward_End.ico", "End", [this]() { OnGoToEnd(); });
	m_pPlayAction = addAction("icons:common/animation_play.ico", "Play", [this]() { OnPlay(); }, true);
	addAction("icons:ObjectTypes/Time_Clock.ico", "Speed", [this]() { OnPlayMenu(); });
	m_pLoopAction = addAction("icons:Trackview/trackview_time_loop.ico", "Loop", [this]() { OnLoop(); }, true);
	m_pFirstPersonAction = addAction("icons:General/Camera.ico", "1P", [this]() { OnToggle1P(); }, true);
	addAction("icons:General/Debug.ico", "Debug", [this]() { OnShowDebugOptions(); });
	addAction("icons:Trackview/Time_Snapping.ico", "Units", [this]() { OnToggleTimelineUnits(); });
	addAction("icons:General/Reload.ico", "Reload", [this]() { OnReloadAnimations(); });
	m_pLookAtAction = addAction("icons:common/animation_lookpose.ico", "Look At", [this]() { OnToggleLookat(); }, true);
	m_pRotateAction = addAction("icons:Navigation/Basics_Rotate.ico", "Rotate", [this]() { OnClickRotateLocator(); }, true);
	m_pTranslateAction = addAction("icons:Navigation/Basics_Move.ico", "Translate", [this]() { OnClickTranslateLocator(); }, true);
	m_pAttachAction = addAction("icons:common/animation_attachement.ico", "Attach", [this]() { OnToggleAttachToEntity(); }, true);
	m_pSceneRootsAction = addAction("icons:level_explorer_full_hierarchy.ico", "Scene Roots", [this]() { OnToggleShowSceneRoots(); }, true);
	m_pToolBar->addSeparator();
	m_pTimeLabel = new QLabel(m_pToolBar);
	m_pToolBar->addWidget(m_pTimeLabel);
	SetTimeDisplay(m_fTime);
	ValidateToolbarButtonsState();
}

void CTransitionEditorPage::ValidateToolbarButtonsState()
{
	UpdateToolbarState();
}

void CTransitionEditorPage::SaveLayout(const XmlNodeRef& xmlLayout)
{
	const QList<int> mainSizes = m_pMainSplitter->sizes();
	const QList<int> topSizes = m_pTopSplitter->sizes();
	const QList<int> trackSizes = m_pTrackSplitter->sizes();
	xmlLayout->setAttr("TransitionMainTop", mainSizes.value(0));
	xmlLayout->setAttr("TransitionMainBottom", mainSizes.value(1));
	xmlLayout->setAttr("TransitionViewport", topSizes.value(0));
	xmlLayout->setAttr("TransitionTags", topSizes.value(1));
	xmlLayout->setAttr("TransitionNodes", trackSizes.value(0));
	xmlLayout->setAttr("TransitionTimeline", trackSizes.value(1));
	xmlLayout->setAttr("TransitionProperties", trackSizes.value(2));
}

void CTransitionEditorPage::LoadLayout(const XmlNodeRef& xmlLayout)
{
	int mainTop = 470, mainBottom = 200, viewport = 405, tags = 365, nodes = 200, timeline = 290, properties = 275;
	xmlLayout->getAttr("TransitionMainTop", mainTop);
	xmlLayout->getAttr("TransitionMainBottom", mainBottom);
	xmlLayout->getAttr("TransitionViewport", viewport);
	xmlLayout->getAttr("TransitionTags", tags);
	xmlLayout->getAttr("TransitionNodes", nodes);
	xmlLayout->getAttr("TransitionTimeline", timeline);
	xmlLayout->getAttr("TransitionProperties", properties);
	m_pMainSplitter->setSizes({ mainTop, mainBottom });
	m_pTopSplitter->setSizes({ viewport, tags });
	m_pTrackSplitter->setSizes({ nodes, timeline, properties });
}

void CTransitionEditorPage::showEvent(QShowEvent* pEvent)
{
	CMannequinEditorPage::showEvent(pEvent);

	if (auto pMannequinDialog = CMannequinDialog::GetCurrentInstance())
	{
		m_wndNodes.SyncKeyCtrl();

		pMannequinDialog->ShowTransitionsPane();
	}
}

float CTransitionEditorPage::GetMarkerTimeStart() const
{
	return m_wndTrackPanel.GetMarkedTime().start;
}

float CTransitionEditorPage::GetMarkerTimeEnd() const
{
	return m_wndTrackPanel.GetMarkedTime().end;
}

void CTransitionEditorPage::Update()
{
	bool isDraggingTime = m_wndTrackPanel.IsDraggingTime();
	float dsTime = m_wndTrackPanel.GetTime();

	float effectiveSpeed = m_playSpeed;
	if (isDraggingTime)
	{
		m_sequencePlayback->SetTime(dsTime);
		m_fTime = dsTime;
		effectiveSpeed = 0.0f;
	}
	else if (m_draggingTime)
	{
	}

	if (!m_bPlay)
	{
		effectiveSpeed = 0.0f;
	}

	SetTimeDisplay(m_fTime);

	m_modelViewport->SetPlaybackMultiplier(effectiveSpeed);

	m_draggingTime = isDraggingTime;

	float endTime = GetMarkerTimeEnd();
	if (endTime <= 0.0f)
	{
		endTime = m_fMaxTime;
	}

	m_sequencePlayback->Update(gEnv->pTimer->GetFrameTime() * effectiveSpeed, m_modelViewport);

	m_fTime = m_sequencePlayback->GetTime();

	if (m_fTime > endTime)
	{
		if (m_bLoop)
		{
			const float startTime = GetMarkerTimeStart();

			m_fTime = startTime;
			m_sequencePlayback->SetTime(startTime);

			// Set silent mode off.
			m_bRestartingSequence = false;
		}
		else
		{
			m_bPlay = false;
		}
	}

	m_wndTrackPanel.SetCurrTime(m_fTime);

	if (MannUtils::IsSequenceDirty(m_contexts, m_sequence.get(), m_lastChange, eMEM_TransitionEditor))
	{
		if (!TrackPanel()->IsDragging())
		{
			OnUpdateTV();
		}
	}

	m_pKeyProperties->OnUpdate();
	m_bRestartingSequence = false;

	UpdateToolbarState();
}

//////////////////////////////////////////////////////////////////////////
void CTransitionEditorPage::OnGoToStart()
{
	m_fTime = 0.0f;
	m_bPlay = false;

	m_sequencePlayback->SetTime(0.0f);
}

//////////////////////////////////////////////////////////////////////////
void CTransitionEditorPage::OnGoToEnd()
{
	m_fTime = m_fMaxTime;
	m_bPlay = false;

	m_sequencePlayback->SetTime(m_sequence->GetTimeRange().end);
}

//////////////////////////////////////////////////////////////////////////
void CTransitionEditorPage::OnPlay()
{
	m_bPlay = !m_bPlay;

	if (m_bPlay)
	{
		float endTime = GetMarkerTimeEnd();
		if (endTime <= 0.0f)
		{
			endTime = m_fMaxTime;
		}
		if (m_fTime > endTime)
		{
			const float startTime = GetMarkerTimeStart();

			m_fTime = startTime;
			m_sequencePlayback->SetTime(startTime);
		}
	}
}

//////////////////////////////////////////////////////////////////////////
void CTransitionEditorPage::OnLoop()
{
	m_bLoop = !m_bLoop;
}

//////////////////////////////////////////////////////////////////////////
void CTransitionEditorPage::OnPlayMenu()
{
	struct SScales
	{
		const char* pszText;
		float       fScale;
	};
	SScales Scales[] = {
		{ " 2 ", 2.0f   },
		{ " 1 ", 1.0f   },
		{ "1/2", 0.5f   },
		{ "1/4", 0.25f  },
		{ "1/8", 0.125f },
	};

	const int nScales = sizeof(Scales) / sizeof(Scales[0]);
	QMenu menu(this);
	for (int i = 0; i < nScales; i++)
	{
		QAction* pAction = menu.addAction(Scales[i].pszText);
		pAction->setCheckable(true);
		pAction->setChecked(m_playSpeed == Scales[i].fScale);
		pAction->setData(i);
	}

	if (QAction* pSelected = menu.exec(QCursor::pos()))
	{
		m_playSpeed = Scales[pSelected->data().toInt()].fScale;
	}
}

//////////////////////////////////////////////////////////////////////////
void CTransitionEditorPage::OnToggle1P()
{
	m_modelViewport->ToggleCamera();
}

//////////////////////////////////////////////////////////////////////////
void CTransitionEditorPage::OnShowDebugOptions()
{
	CMannequinDebugOptionsDialog dialog(m_modelViewport, this);
	dialog.DoModal();
	UpdateToolbarState();
}

//////////////////////////////////////////////////////////////////////////
void CTransitionEditorPage::OnToggleTimelineUnits()
{
	// Enum has 2 states, so (oldMode + 1) % 2
	m_wndTrackPanel.SetTickDisplayMode((ESequencerTickMode)((m_wndTrackPanel.GetTickDisplayMode() + 1) & 1));
	if (m_modelViewport)
		m_modelViewport->SetTimelineUnits(m_wndTrackPanel.GetTickDisplayMode());
}

//////////////////////////////////////////////////////////////////////////
void CTransitionEditorPage::OnReloadAnimations()
{
	if (m_modelViewport == NULL)
		return;

	CSequencerUtils::SelectedKeys selectedKeys;
	CSequencerUtils::GetAllKeys(m_wndTrackPanel.GetSequence(), selectedKeys);
	for (int i = 0; i < selectedKeys.keys.size(); ++i)
	{
		CSequencerUtils::SelectedKey& selectedKey = selectedKeys.keys[i];

		const ESequencerParamType paramType = selectedKey.pTrack->GetParameterType();
		if (paramType == SEQUENCER_PARAM_ANIMLAYER)
		{
			IEntity* pEntity = selectedKey.pNode->GetEntity();
			CRY_ASSERT(pEntity != NULL);

			ICharacterInstance* pCharInstance = pEntity->GetCharacter(0);
			CRY_ASSERT(pCharInstance != NULL);

			pCharInstance->GetISkeletonAnim()->StopAnimationsAllLayers();
			pCharInstance->ReloadCHRPARAMS();
		}
	}
	//QT_TODO("Animation Browser needed here for Mannequin")
	/*
	   CAnimationBrowser *pAnimationBrowser = m_modelViewport->GetAnimBrowserPanel();
	   if( pAnimationBrowser != NULL )
	   {
	   pAnimationBrowser->ReloadAnimations();
	   }
	 */

	OnSequenceRestart(0.0f);
	SetTime(0.0f);
}

//////////////////////////////////////////////////////////////////////////
void CTransitionEditorPage::OnToggleLookat()
{
	m_modelViewport->ToggleLookingAtCamera();
	UpdateToolbarState();
}

//////////////////////////////////////////////////////////////////////////
void CTransitionEditorPage::OnClickRotateLocator()
{
	m_modelViewport->SetLocatorRotateMode();
	UpdateToolbarState();
}

//////////////////////////////////////////////////////////////////////////
void CTransitionEditorPage::OnClickTranslateLocator()
{
	m_modelViewport->SetLocatorTranslateMode();
	UpdateToolbarState();
}

//////////////////////////////////////////////////////////////////////////
void CTransitionEditorPage::OnToggleShowSceneRoots()
{
	m_modelViewport->SetShowSceneRoots(!m_modelViewport->IsShowingSceneRoots());
	UpdateToolbarState();
}

//////////////////////////////////////////////////////////////////////////
void CTransitionEditorPage::OnToggleAttachToEntity()
{
	if (m_modelViewport->IsAttachedToEntity())
	{
		m_modelViewport->DetachFromEntity();
	}
	else
	{
		m_modelViewport->AttachToEntity();
	}
	UpdateToolbarState();
}

void CTransitionEditorPage::SetTimeDisplay(float time)
{
	m_pTimeLabel->setText(QString::number(time, 'f', 3));
}

void CTransitionEditorPage::UpdateToolbarState()
{
	m_pPlayAction->setChecked(m_bPlay);
	m_pLoopAction->setChecked(m_bLoop);
	m_pLookAtAction->setChecked(m_modelViewport->IsLookingAtCamera());
	m_pRotateAction->setChecked(!m_modelViewport->IsTranslateLocatorMode());
	m_pTranslateAction->setChecked(m_modelViewport->IsTranslateLocatorMode());
	m_pAttachAction->setChecked(m_modelViewport->IsAttachedToEntity());
	m_pSceneRootsAction->setChecked(m_modelViewport->IsShowingSceneRoots());
	m_pFirstPersonAction->setChecked(m_modelViewport->IsCameraAttached());
}

//////////////////////////////////////////////////////////////////////////
float CTransitionEditorPage::PopulateClipTracks(CSequencerNode* node, const int scopeID)
{
	struct SSelectedKey
	{
		SSelectedKey(ESequencerParamType trackParamType, int layerTrackIdx, int keyIdx)
			: m_trackParamType(trackParamType)
			, m_layerTrackIdx(layerTrackIdx)
			, m_keyIdx(keyIdx)
		{}

		ESequencerParamType m_trackParamType;
		int                 m_layerTrackIdx; // index of track of type m_trackParamType (indexing of each type is separated)
		int                 m_keyIdx;
	};

	typedef std::vector<SSelectedKey> TSelectedKeys;
	TSelectedKeys selectedKeys;
	int layerTrackCount[SEQUENCER_PARAM_TOTAL];
	memset(layerTrackCount, 0, sizeof(layerTrackCount));

	IActionController* pActionController = m_contexts->viewData[eMEM_TransitionEditor].m_pActionController;
	IScope* scope = pActionController->GetScope(scopeID);

	for (uint32 l = 0; l < node->GetTrackCount(); )
	{
		CSequencerTrack* track = node->GetTrackByIndex(l);
		switch (track->GetParameterType())
		{
		case SEQUENCER_PARAM_ANIMLAYER:
		case SEQUENCER_PARAM_PROCLAYER:
			for (int keyIdx = track->GetNumKeys() - 1; keyIdx >= 0; --keyIdx)
			{
				if (track->IsKeySelected(keyIdx))
				{
					selectedKeys.push_back(SSelectedKey(track->GetParameterType(), layerTrackCount[track->GetParameterType()], keyIdx));
				}
			}
			layerTrackCount[track->GetParameterType()]++;

			node->RemoveTrack(track);
			break;
		default:
			l++;
			break;
		}
	}

	CFragmentTrack* fragTrack = (CFragmentTrack*)node->GetTrackForParameter(SEQUENCER_PARAM_FRAGMENTID);
	CTransitionPropertyTrack* propsTrack = (CTransitionPropertyTrack*)node->GetTrackForParameter(SEQUENCER_PARAM_TRANSITIONPROPS);

	//--- Strip transition properties track
	const int numPropKeysInitial = propsTrack->GetNumKeys();
	for (int i = numPropKeysInitial - 1; i >= 0; i--)
	{
		propsTrack->RemoveKey(i);
	}

	const ActionScopes scopeFlag = BIT64(scopeID);

	float maxTime = TRANSITION_MIN_TIME_RANGE;
	SClipTrackContext trackContext;
	trackContext.tagState.globalTags = m_tagState;
	trackContext.context = m_contexts->m_scopeData[scopeID].context[eMEM_TransitionEditor];

	const TagState additionalTags = m_contexts->m_controllerDef->m_scopeDef[scopeID].additionalTags;
	const CTagDefinition& tagDef = m_contexts->m_controllerDef->m_tags;

	const uint32 contextID = scope->GetContextID();

	FragmentID lastfragment = FRAGMENT_ID_INVALID;
	SFragTagState lastTagState;
	float lastTime = 0.0f;           // last fragment's insertion time, in 'track time'
	float lastFragmentDuration = 0.0f;
	bool lastPrimaryInstall = false;

	float motionParams[eMotionParamID_COUNT];
	memset(motionParams, 0, sizeof(motionParams));

	for (uint32 h = 0; h < m_fragmentHistory->m_history.m_items.size(); h++)
	{
		CFragmentHistory::SHistoryItem& item = m_fragmentHistory->m_history.m_items[h];

		if (item.type == CFragmentHistory::SHistoryItem::Tag)
		{
			trackContext.tagState.globalTags = tagDef.GetUnion(m_tagState, item.tagState.globalTags);

			trackContext.context = m_contexts->GetContextDataForID(trackContext.tagState.globalTags, contextID, eMEM_TransitionEditor);
		}
		else if (item.type == CFragmentHistory::SHistoryItem::Param)
		{
			EMotionParamID paramID = MannUtils::GetMotionParam(item.paramName);
			if (paramID != eMotionParamID_COUNT)
			{
				motionParams[paramID] = item.param.value.q.v.x;
			}
		}
		else if (item.type == CFragmentHistory::SHistoryItem::Fragment)
		{
			SFragmentQuery fragQuery(tagDef, item.fragment, SFragTagState(trackContext.tagState.globalTags, item.tagState.fragmentTags), additionalTags, item.fragOptionIdxSel);

			ActionScopes scopeMask = m_contexts->potentiallyActiveScopes & item.installedScopeMask;

			if (scopeMask & BIT64(scopeID))
			{
				const int numFragKeys = fragTrack->GetNumKeys();
				for (int i = 0; i < numFragKeys; i++)
				{
					CFragmentKey fragKey;
					fragTrack->GetKey(i, &fragKey);
					if (fragKey.historyItem == h)
					{
						fragKey.scopeMask = item.installedScopeMask;
						fragTrack->SetKey(i, &fragKey);
					}
				}

				if (trackContext.context && trackContext.context->database)
				{
					float nextTime = -1.0f;
					for (uint32 n = h + 1; n < m_fragmentHistory->m_history.m_items.size(); n++)
					{
						const CFragmentHistory::SHistoryItem& nextItem = m_fragmentHistory->m_history.m_items[n];
						if (nextItem.installedScopeMask & item.installedScopeMask)
						{
							//--- This fragment collides with the current one and so will force a flush of it
							nextTime = nextItem.time - m_fragmentHistory->m_history.m_firstTime;
							break;
						}
					}

					trackContext.historyItem = h;
					trackContext.scopeID = scopeID;

					const float time = item.time - m_fragmentHistory->m_history.m_firstTime;

					uint32 rootScope = 0;
					for (uint32 i = 0; i <= scopeID; i++)
					{
						if ((BIT64(i) & scopeMask) != 0)
						{
							rootScope = i;
							break;
						}
					}

					bool primaryInstall = true;
					//--- If this is not the root scope on a cross-scope fragment
					if (rootScope != scopeID)
					{
						if (additionalTags == TAG_STATE_EMPTY)
						{
							//--- Check to see if it should go on an earlier context
							const uint32 numScopes = pActionController->GetTotalScopes();
							const uint32 contextID = pActionController->GetScope(scopeID)->GetContextID();
							for (uint32 i = 0; (i < scopeID) && primaryInstall; i++)
							{
								const uint32 altContextID = pActionController->GetScope(i)->GetContextID();
								primaryInstall = (contextID != altContextID);
							}
						}
					}
					else
					{
						item.fragOptionIdxSel = item.fragOptionIdx;
						if (item.fragOptionIdx == OPTION_IDX_RANDOM)
						{
							item.fragOptionIdxSel = m_contexts->viewData[eMEM_TransitionEditor].m_pAnimContext->randGenerator.GenerateUint32();
						}
					}

					trackContext.tagState.fragmentTags = item.tagState.fragmentTags;

					CClipKey lastClipKey;
					CSequencerTrack* pSeqTrack = node->GetTrackForParameter(SEQUENCER_PARAM_ANIMLAYER, 0);
					if (pSeqTrack)
					{
						const int numKeys = pSeqTrack->GetNumKeys();
						if (numKeys > 0)
						{
							pSeqTrack->GetKey(numKeys - 1, &lastClipKey);
						}
					}

					FragmentID installFragID = item.fragment;
					const float fragmentTime = item.time - lastTime; // how much time has passed relative to the last fragment's insertion time, so 'fragment time'
					SBlendQuery blendQuery;
					blendQuery.fragmentFrom = lastfragment;
					blendQuery.fragmentTo = installFragID;
					blendQuery.tagStateFrom = lastTagState;
					blendQuery.tagStateTo = fragQuery.tagState;
					blendQuery.fragmentTime = fragmentTime;
					blendQuery.prevNormalisedTime = blendQuery.normalisedTime = lastClipKey.ConvertTimeToNormalisedTime(time);
					blendQuery.additionalTags = additionalTags;
					blendQuery.SetFlag(SBlendQuery::fromInstalled, lastPrimaryInstall);
					blendQuery.SetFlag(SBlendQuery::toInstalled, primaryInstall);
					blendQuery.SetFlag(SBlendQuery::higherPriority, item.trumpsPrevious);
					blendQuery.SetFlag(SBlendQuery::noTransitions, !lastPrimaryInstall);

					blendQuery.forceBlendUid = m_forcedBlendUid;

					SFragmentSelection fragmentSelection;
					SFragmentData fragData;
					const bool hasFragment = trackContext.context->database->Query(fragData, blendQuery, item.fragOptionIdxSel, trackContext.context->animSet, &fragmentSelection);
					MannUtils::AdjustFragDataForVEGs(fragData, *trackContext.context, eMEM_TransitionEditor, motionParams);
					SBlendQueryResult blend1, blend2;
					if (lastPrimaryInstall)
					{
						trackContext.context->database->FindBestBlends(blendQuery, blend1, blend2);
					}
					const SFragmentBlend* pFirstBlend = blend1.pFragmentBlend;
					const bool hasTransition = (pFirstBlend != NULL);
					//ADD STUFF

					float blendStartTime = 0.0f;  // in 'track time'
					float blendSelectTime = 0.0f; // in 'track time'
					float transitionStartTime = m_fragmentHistory->m_history.m_startTime;
					float cycleIncrement = 0.0f;
					if (rootScope == scopeID)
					{
						if (!item.trumpsPrevious)
						{
							// by default the blendStartTime is at the 'end' of the previous fragment
							// (for oneshots lastFragmentDuration is at the end of the fragment,
							// for looping frags it's at the end of the next-to-last clip)
							blendStartTime = lastTime + lastFragmentDuration;
							if (hasTransition)
							{
								if (pFirstBlend->flags & SFragmentBlend::Cyclic)
								{
									// In a cyclic transition treat selectTime as normalised time
									// (we assume it's in the first cycle here and adjust it lateron in the CycleLocked case)
									blendSelectTime = lastClipKey.ConvertUnclampedNormalisedTimeToTime(pFirstBlend->selectTime);

									if (pFirstBlend->flags & SFragmentBlend::CycleLocked)
									{
										// Treat the startTime as normalised time.
										// Figure out which cycle we are currently in, and move
										// startTime & selectTime into the same cycle.

										blendStartTime = lastClipKey.ConvertUnclampedNormalisedTimeToTime(pFirstBlend->startTime);
										const float lastPrimeClipDuration = lastClipKey.GetOneLoopDuration();
										for (; blendStartTime + cycleIncrement <= time; cycleIncrement += lastPrimeClipDuration)
											;

										if (blendSelectTime + cycleIncrement > time)
										{
											cycleIncrement = max(cycleIncrement - lastPrimeClipDuration, 0.0f);
										}

										blendStartTime += cycleIncrement;
										blendSelectTime += cycleIncrement;
									}
								}
								else
								{
									blendStartTime += pFirstBlend->startTime;
									blendSelectTime = lastTime + pFirstBlend->selectTime;
								}
								transitionStartTime = pFirstBlend->startTime;
							}
						}

						item.startTime = blendStartTime + fragData.duration[0]; // in 'track time' (duration[0] should probably be the total time of the transition instead)
					}
					else
					{
						blendStartTime = item.startTime - fragData.duration[0];
					}

					const float insertionTime = max(time, blendStartTime); // in 'track time'

					float lastInsertedClipEndTime = 0.0f;
					const bool isLooping = MannUtils::InsertClipTracksToNode(node, fragData, insertionTime, nextTime, lastInsertedClipEndTime, trackContext);
					maxTime = max(maxTime, lastInsertedClipEndTime);

					float firstBlendDuration = 0.0f;
					bool foundReferenceBlend = false;
					if (fragData.animLayers.size() > 0)
					{
						const uint32 numClips = fragData.animLayers[0].size();
						for (uint32 c = 0; c < numClips; c++)
						{
							const SAnimClip& animClip = fragData.animLayers[0][c];
							if (animClip.part != animClip.blendPart)
							{
								firstBlendDuration = animClip.blend.duration;
								foundReferenceBlend = true;
							}
						}
					}
					if ((fragData.procLayers.size() > 0) && !foundReferenceBlend)
					{
						const uint32 numClips = fragData.procLayers[0].size();
						for (uint32 c = 0; c < numClips; c++)
						{
							const SProceduralEntry& procClip = fragData.procLayers[0][c];
							if (procClip.part != procClip.blendPart)
							{
								firstBlendDuration = procClip.blend.duration;
								foundReferenceBlend = true;
							}
						}
					}

					float transitionTime = insertionTime;
					const float transitionClipEffectiveStartTime = lastClipKey.GetEffectiveAssetStartTime();
					const float transitionLastClipDuration = lastClipKey.GetOneLoopDuration();
					int partID = 0;
					if (blend1.pFragmentBlend)
					{
						const float duration = fragData.duration[partID];
						const int id = propsTrack->CreateKey(transitionTime);
						CTransitionPropertyKey transitionKey;
						propsTrack->GetKey(id, &transitionKey);
						transitionKey.duration = duration;
						if (!blend2.pFragmentBlend)
						{
							transitionKey.duration += firstBlendDuration;
						}
						transitionKey.blend = blend1;
						transitionKey.prop = CTransitionPropertyKey::eTP_Transition;
						transitionKey.prevClipStart = lastTime;
						transitionKey.prevClipDuration = transitionLastClipDuration;
						transitionKey.tranFlags = blend1.pFragmentBlend->flags;
						transitionKey.toHistoryItem = h;
						transitionKey.toFragIndex = partID;
						transitionKey.sharedId = 0;
						propsTrack->SetKey(id, &transitionKey);

						const int idSelect = propsTrack->CreateKey(blendSelectTime);
						CTransitionPropertyKey selectKey;
						propsTrack->GetKey(idSelect, &selectKey);
						selectKey.blend = blend1;
						selectKey.prop = CTransitionPropertyKey::eTP_Select;
						selectKey.refTime = lastTime;
						selectKey.prevClipStart = lastTime;
						selectKey.prevClipDuration = transitionLastClipDuration;
						selectKey.tranFlags = blend1.pFragmentBlend->flags;
						selectKey.toHistoryItem = h;
						selectKey.toFragIndex = partID;
						selectKey.sharedId = 0;
						propsTrack->SetKey(idSelect, &selectKey);

						CTransitionPropertyKey startKey;
						const int idStart = propsTrack->CreateKey(cycleIncrement + lastTime + lastFragmentDuration + transitionStartTime);
						propsTrack->GetKey(idStart, &startKey);
						startKey.blend = blend1;
						startKey.prop = CTransitionPropertyKey::eTP_Start;
						startKey.refTime = lastTime + lastFragmentDuration;
						startKey.duration = transitionTime - startKey.m_time;
						startKey.prevClipStart = lastTime;
						startKey.prevClipDuration = transitionLastClipDuration;
						startKey.tranFlags = blend1.pFragmentBlend->flags;
						startKey.toHistoryItem = h;
						startKey.toFragIndex = partID;
						startKey.sharedId = 0;
						propsTrack->SetKey(idStart, &startKey);
						transitionTime += duration;
						++partID;
					}
					if (blend2.pFragmentBlend)
					{
						const float duration = fragData.duration[partID];
						const int id = propsTrack->CreateKey(transitionTime);
						CTransitionPropertyKey transitionKey;
						propsTrack->GetKey(id, &transitionKey);
						transitionKey.duration = duration + firstBlendDuration;
						transitionKey.blend = blend2;
						transitionKey.prop = CTransitionPropertyKey::eTP_Transition;
						transitionKey.prevClipStart = lastTime;
						transitionKey.prevClipDuration = transitionLastClipDuration;
						transitionKey.tranFlags = blend2.pFragmentBlend->flags;
						transitionKey.toHistoryItem = h;
						transitionKey.toFragIndex = partID;
						transitionKey.sharedId = 1;
						propsTrack->SetKey(id, &transitionKey);

						const int idSelect = propsTrack->CreateKey(blendSelectTime);
						CTransitionPropertyKey selectKey;
						propsTrack->GetKey(idSelect, &selectKey);
						selectKey.blend = blend2;
						selectKey.prop = CTransitionPropertyKey::eTP_Select;
						selectKey.refTime = lastTime;
						selectKey.prevClipStart = lastTime;
						selectKey.prevClipDuration = transitionLastClipDuration;
						selectKey.tranFlags = blend2.pFragmentBlend->flags;
						selectKey.toHistoryItem = h;
						selectKey.toFragIndex = partID;
						selectKey.sharedId = 1;
						propsTrack->SetKey(idSelect, &selectKey);

						const int idStart = propsTrack->CreateKey(cycleIncrement + lastTime + lastFragmentDuration + transitionStartTime);
						CTransitionPropertyKey startKey;
						propsTrack->GetKey(idStart, &startKey);
						startKey.blend = blend2;
						startKey.prop = CTransitionPropertyKey::eTP_Start;
						startKey.refTime = lastTime + lastFragmentDuration;
						startKey.duration = transitionTime - startKey.m_time;
						startKey.prevClipStart = lastTime;
						startKey.prevClipDuration = transitionLastClipDuration;
						startKey.tranFlags = blend2.pFragmentBlend->flags;
						startKey.toHistoryItem = h;
						startKey.toFragIndex = partID;
						startKey.sharedId = 1;
						propsTrack->SetKey(idStart, &startKey);
						transitionTime += duration;
						++partID;
					}

					lastFragmentDuration = ((fragData.duration[partID] + transitionTime) - insertionTime);

					const float fragmentClipDuration = lastInsertedClipEndTime - insertionTime;
					for (int i = 0; i < numFragKeys; i++)
					{
						CFragmentKey fragKey;
						fragTrack->GetKey(i, &fragKey);
						if (fragKey.historyItem == trackContext.historyItem)
						{
							const float duration = fragData.duration[partID];

							fragKey.transitionTime = firstBlendDuration;
							fragKey.tagState = fragmentSelection.tagState;
							fragKey.tagStateFull = fragQuery.tagState;
							fragKey.context = trackContext.context;
							fragKey.clipDuration = fragmentClipDuration;
							fragKey.tranStartTime = blendStartTime;
							fragKey.hasFragment = hasFragment;
							fragKey.isLooping = isLooping;
							fragKey.scopeMask = item.installedScopeMask;
							fragKey.fragIndex = partID;
							fragKey.tranStartTimeValue = transitionStartTime;
							fragTrack->SetKey(i, &fragKey);
						}
					}

					lastPrimaryInstall = primaryInstall;
					lastfragment = installFragID;
					lastTagState = fragQuery.tagState;
					lastTime = insertionTime;
				}
			}
		}
	}

	for (TSelectedKeys::const_iterator it = selectedKeys.begin(); it != selectedKeys.end(); ++it)
	{
		int layerTrackCount = 0;
		for (int l = 0; l < node->GetTrackCount(); ++l)
		{
			CSequencerTrack* pTrack = node->GetTrackByIndex(l);
			if (pTrack->GetParameterType() != it->m_trackParamType)
			{
				continue;
			}

			if (layerTrackCount == it->m_layerTrackIdx)
			{
				if (it->m_keyIdx < pTrack->GetNumKeys())
				{
					pTrack->SelectKey(it->m_keyIdx, true);
				}
			}

			layerTrackCount++;
		}
	}

	return maxTime;
}

//////////////////////////////////////////////////////////////////////////
void CTransitionEditorPage::PopulateAllClipTracks()
{
	if (!m_fragmentHistory.get())
		return;

	m_contexts->viewData[eMEM_TransitionEditor].m_pAnimContext->randGenerator.seed(m_seed);

	uint32 numScopes = m_contexts->m_scopeData.size();
	float maxTime = TRANSITION_MIN_TIME_RANGE;
	for (uint32 i = 0; i < numScopes; i++)
	{
		CSequencerNode* animNode = m_contexts->m_scopeData[i].animNode[eMEM_TransitionEditor];
		if (animNode)
		{
			const float maxTimeCur = PopulateClipTracks(animNode, i);
			maxTime = max(maxTime, maxTimeCur);
		}
	}
	maxTime += 1.0f;
	maxTime = max(maxTime, (m_fragmentHistory->m_history.m_endTime - m_fragmentHistory->m_history.m_firstTime));

	Range timeRange(0.0f, maxTime);
	m_sequence->SetTimeRange(timeRange);
	m_wndTrackPanel.SetTimeRange(0.0f, maxTime);
	m_fMaxTime = maxTime;

	//--- Create locators
	m_modelViewport->ClearLocators();

	const CFragmentHistory& history = m_fragmentHistory->m_history;
	const uint32 numHistoryItems = history.m_items.size();
	for (uint32 h = 0; h < numHistoryItems; h++)
	{
		const CFragmentHistory::SHistoryItem& item = history.m_items[h];

		if ((item.type == CFragmentHistory::SHistoryItem::Param) && item.isLocation)
		{
			m_modelViewport->AddLocator(h, item.paramName, item.param.value);
		}
	}
}

//////////////////////////////////////////////////////////////////////////
void CTransitionEditorPage::InsertContextHistoryItems(const SScopeData& scopeData, const float keyTime)
{
	for (uint32 h = 0; h < m_contextHistory->m_history.m_items.size(); h++)
	{
		const CFragmentHistory::SHistoryItem& item = m_contextHistory->m_history.m_items[h];

		if (item.type == CFragmentHistory::SHistoryItem::Fragment)
		{
			ActionScopes scopeMask = item.installedScopeMask;
			scopeMask &= scopeData.mannContexts->potentiallyActiveScopes;

			ActionScopes rootScope = ACTION_SCOPES_ALL;
			for (uint32 i = 0; i <= scopeData.scopeID; i++)
			{
				if ((BIT64(i) & scopeMask) != 0)
				{
					rootScope = i;
					break;
				}
			}

			if (scopeData.scopeID == rootScope)
			{
				CFragmentHistory::SHistoryItem newItem(item);
				newItem.time = keyTime;

				m_fragmentHistory->m_history.m_items.push_back(newItem);
			}
		}
	}
}

//////////////////////////////////////////////////////////////////////////
void CTransitionEditorPage::SetUIFromHistory()
{
	if (!m_fragmentHistory.get())
		return;

	float transitionStartTime = 3.0f; // Default transition start time

	uint32 numScopes = m_contexts->m_scopeData.size();
	m_sequence->RemoveAll();
	m_fragmentHistory->m_tracks.clear();
	if (m_contexts->m_controllerDef)
	{
		CRootNode* rootNode = new CRootNode(m_sequence.get(), *m_contexts->m_controllerDef);
		rootNode->SetName("Globals");
		CTagTrack* tagTrack = (CTagTrack*)rootNode->CreateTrack(SEQUENCER_PARAM_TAGS);
		m_sequence->AddNode(rootNode);

		CParamTrack* paramTrack = (CParamTrack*)rootNode->CreateTrack(SEQUENCER_PARAM_PARAMS);

		m_fragmentHistory->m_tracks.push_back(tagTrack);
		m_fragmentHistory->m_tracks.push_back(paramTrack);

		const uint32 numHistoryItems = m_fragmentHistory->m_history.m_items.size();
		for (uint32 h = 0; h < numHistoryItems; h++)
		{
			const CFragmentHistory::SHistoryItem& item = m_fragmentHistory->m_history.m_items[h];

			if (item.type == CFragmentHistory::SHistoryItem::Tag)
			{
				float time = item.time - m_fragmentHistory->m_history.m_firstTime;
				int newKeyID = tagTrack->CreateKey(time);
				CTagKey newKey;
				newKey.m_time = time;
				newKey.tagState = item.tagState.globalTags;
				tagTrack->SetKey(newKeyID, &newKey);

				if (newKeyID > 0)
				{
					// Store this tag's time as the start of the transition, there should only ever be two tags
					transitionStartTime = time;
				}
			}
			else if (item.type == CFragmentHistory::SHistoryItem::Param)
			{
				float time = item.time - m_fragmentHistory->m_history.m_firstTime;
				int newKeyID = paramTrack->CreateKey(time);
				CParamKey newKey;
				newKey.m_time = time;
				newKey.name = item.paramName;
				newKey.parameter = item.param;
				newKey.isLocation = item.isLocation;
				newKey.historyItem = h;
				paramTrack->SetKey(newKeyID, &newKey);
			}
		}
	}
	for (uint32 i = 0; i < numScopes; i++)
	{
		SScopeData& scopeData = m_contexts->m_scopeData[i];

		if (!(m_scopeMaskFrom & BIT64(i)))
		{
			InsertContextHistoryItems(scopeData, 0.0f);
		}
		else if (!(m_scopeMaskTo & BIT64(i))) // If scope was in "from" then it is already applied - we don't want duplicates
		{
			InsertContextHistoryItems(scopeData, transitionStartTime);
		}

		CScopeNode* animNode = new CScopeNode(m_sequence.get(), &scopeData, eMEM_TransitionEditor);
		m_sequence->AddNode(animNode);

		if (scopeData.context[eMEM_TransitionEditor])
		{
			animNode->SetName(scopeData.name + " (" + scopeData.context[eMEM_TransitionEditor]->name + ")");
		}
		else
		{
			animNode->SetName(scopeData.name + " (none)");
		}

		float maxTime = TRANSITION_MIN_TIME_RANGE;
		MannUtils::InsertFragmentTrackFromHistory(animNode, *m_fragmentHistory, 0.0f, 0.0f, maxTime, scopeData);
		scopeData.fragTrack[eMEM_TransitionEditor] = (CFragmentTrack*)animNode->GetTrackForParameter(SEQUENCER_PARAM_FRAGMENTID);
		scopeData.animNode[eMEM_TransitionEditor] = animNode;
	}

	PopulateAllClipTracks();

	m_wndNodes.SetSequence(m_sequence.get());

	if (m_sequencePlayback)
	{
		m_sequencePlayback->SetTime(m_fTime);
	}
}

//////////////////////////////////////////////////////////////////////////
void CTransitionEditorPage::SetHistoryFromUI()
{
	if (!m_fragmentHistory.get())
		return;
	MannUtils::GetHistoryFromTracks(*m_fragmentHistory);
	m_fragmentHistory->m_history.UpdateScopeMasks(m_contexts, m_tagState);

	Range range = m_sequence->GetTimeRange();
	m_fragmentHistory->m_history.m_startTime = range.start;
	m_fragmentHistory->m_history.m_endTime = range.end;
}

//////////////////////////////////////////////////////////////////////////
void CTransitionEditorPage::OnUpdateTV(bool forceUpdate)
{
	bool anyChanges = false;

	const uint32 numScopes = m_contexts->m_scopeData.size();
	for (uint32 i = 0; i < numScopes; i++)
	{
		uint32 clipChangeCount = 0;
		uint32 fragChangeCount = 0;
		uint32 propChangeCount = 0;

		const SScopeData& scopeData = m_contexts->m_scopeData[i];
		CFragmentTrack* pFragTrack = NULL;
		CTransitionPropertyTrack* pPropsTrack = NULL;
		if (scopeData.animNode[eMEM_TransitionEditor])
		{
			const uint32 numTracks = scopeData.animNode[eMEM_TransitionEditor]->GetTrackCount();

			for (uint32 t = 0; t < numTracks; t++)
			{
				CSequencerTrack* seqTrack = scopeData.animNode[eMEM_TransitionEditor]->GetTrackByIndex(t);
				switch (seqTrack->GetParameterType())
				{
				case SEQUENCER_PARAM_ANIMLAYER:
				case SEQUENCER_PARAM_PROCLAYER:
					clipChangeCount += seqTrack->GetChangeCount();
					break;
				case SEQUENCER_PARAM_FRAGMENTID:
					pFragTrack = (CFragmentTrack*)seqTrack;
					fragChangeCount = pFragTrack->GetChangeCount();
					break;
				case SEQUENCER_PARAM_TRANSITIONPROPS:
					pPropsTrack = (CTransitionPropertyTrack*)seqTrack;
					propChangeCount = pPropsTrack->GetChangeCount();
					break;
				}
			}
		}

		// If there have been changes this time, take note
		if (forceUpdate || clipChangeCount || fragChangeCount || propChangeCount)
		{
			anyChanges = true;
		}

		//--- Transition properties have changed, rebuild any transitions
		if ((clipChangeCount || propChangeCount) && pPropsTrack)
		{
			std::vector<int> overriddenBlends;

			const int numKeys = pPropsTrack->GetNumKeys();
			for (uint32 k = 0; k < numKeys; ++k)
			{
				CTransitionPropertyKey key;
				pPropsTrack->GetKey(k, &key);
				if (std::find(overriddenBlends.begin(), overriddenBlends.end(), key.sharedId) != overriddenBlends.end())
				{
					// Have hit a key pointing at this blend which is overriding the other properties
					continue;
				}
				const SFragmentBlend* blend = pPropsTrack->GetBlendForKey(k);
				if (blend)
				{
					bool updated = false;

					SFragmentBlend blendCopy = *blend;

					if (propChangeCount)
					{
						if (key.overrideProps)
						{
							// This key was updated from the properties panel
							// Copy properties from it then ignore other keys for the same blend
							updated = true;
							overriddenBlends.push_back(key.sharedId);
							key.overrideProps = false;

							// Copy values directly from the key
							blendCopy.flags = key.tranFlags;
							blendCopy.selectTime = max(0.f, key.overrideSelectTime);
							if (key.tranFlags & SFragmentBlend::Cyclic)
							{
								blendCopy.startTime = key.overrideStartTime - (float)(int)key.overrideStartTime;
							}
							else
							{
								blendCopy.startTime = min(0.f, key.overrideStartTime);
							}
							CryLogAlways("Set times from GUI: %f %f", blendCopy.selectTime, blendCopy.startTime);
						}
						else if (key.prop == CTransitionPropertyKey::eTP_Select)
						{
							// This is a select time key, calculate new select time from the key position
							updated = true;
							if (key.tranFlags & SFragmentBlend::Cyclic)
							{
								//clipSelectTime = (fragKey.tranSelectTime - fragKey.tranLastClipEffectiveStart) / fragKey.tranLastClipDuration;
								blendCopy.selectTime = (key.m_time - key.prevClipStart) / key.prevClipDuration;
								CryLogAlways("Pre-clip select time: %f", blendCopy.selectTime);
								blendCopy.selectTime -= (float)(int)blendCopy.selectTime;
								CryLogAlways("Set select time from key %f (%f - %f) / %f", blendCopy.selectTime, key.m_time, key.prevClipStart, key.prevClipDuration);
							}
							else
							{
								blendCopy.selectTime = key.m_time - key.prevClipStart;
								CryLogAlways("Set select time from key %f (%f - %f)", blendCopy.selectTime, key.m_time, key.prevClipStart);
							}
						}
						else if (key.prop == CTransitionPropertyKey::eTP_Start)
						{
							// This is a start time key, calculate new start time from the key position
							updated = true;
							if (key.tranFlags & SFragmentBlend::Cyclic)
							{
								//clipStartTime  = (tranStartTime - fragKey.tranLastClipEffectiveStart) / fragKey.tranLastClipDuration;
								blendCopy.startTime = (key.m_time - key.refTime) / key.prevClipDuration;
								CryLogAlways("Pre-clip start time: %f", blendCopy.startTime);
								blendCopy.startTime -= (float)(int)blendCopy.startTime;
								CryLogAlways("Set start time from key %f (%f - %f) / %f", blendCopy.startTime, key.refTime, key.m_time, key.prevClipDuration);
							}
							else
							{
								blendCopy.startTime = min(0.0f, key.m_time - key.refTime);
								CryLogAlways("Set start time from key %f (%f - %f)", blendCopy.startTime, key.m_time, key.refTime);
							}
						}
					}

					CFragment fragmentNew;
					if (clipChangeCount && key.prop == CTransitionPropertyKey::eTP_Transition)
					{
						MannUtils::GetFragmentFromClipTracks(fragmentNew, scopeData.animNode[eMEM_TransitionEditor], key.toHistoryItem, key.m_time, key.toFragIndex);
						blendCopy.pFragment = &fragmentNew;
						updated = true;
					}

					if (updated)
					{
						pPropsTrack->UpdateBlendForKey(k, blendCopy);
					}
				}
				CRY_ASSERT(blend);
			}
		}

		//--- Clip has changed, rebuild any transition fragments
		if ((clipChangeCount || fragChangeCount) && pFragTrack)
		{
			const int numKeys = pFragTrack->GetNumKeys();

			for (uint32 k = 0; k < numKeys; k++)
			{
				CFragmentKey fragKey;
				pFragTrack->GetKey(k, &fragKey);

				if (fragKey.transition)
				{
					CRY_ASSERT(fragKey.context);

					bool alreadyDoneTransition = false;
					if (fragKey.sharedID != 0)
					{
						for (uint32 s = 0, mask = 1; s < i; s++, mask <<= 1)
						{
							if (fragKey.scopeMask & mask)
							{
								alreadyDoneTransition = true;
								break;
							}
						}
					}

					const float tranStartTime = fragKey.m_time;
					int prevKeyID = pFragTrack->GetPrecedingFragmentKey(k, true);
					const bool hasPrevClip = (prevKeyID >= 0);
					const SFragmentBlend* pFragmentBlend = fragKey.context->database->GetBlend(fragKey.tranFragFrom, fragKey.tranFragTo, fragKey.tranTagFrom, fragKey.tranTagTo, fragKey.tranBlendUid);
					if (pFragmentBlend)
					{
						float clipSelectTime, clipStartTime;

						if (hasPrevClip && !alreadyDoneTransition)
						{
							CFragmentKey prevFragKey;
							pFragTrack->GetKey(prevKeyID, &prevFragKey);

							if (fragKey.tranFlags & SFragmentBlend::Cyclic)
							{
								clipSelectTime = (fragKey.tranSelectTime - fragKey.tranLastClipEffectiveStart) / fragKey.tranLastClipDuration;
								clipStartTime = (tranStartTime - fragKey.tranLastClipEffectiveStart) / fragKey.tranLastClipDuration;
								clipSelectTime -= (float)(int)clipSelectTime;
								clipStartTime -= (float)(int)clipStartTime;
							}
							else
							{
								clipSelectTime = fragKey.tranSelectTime - prevFragKey.m_time;
								clipStartTime = min(tranStartTime - prevFragKey.clipDuration - max(prevFragKey.tranStartTime, prevFragKey.m_time), 0.0f);
							}
						}
						else
						{
							clipSelectTime = pFragmentBlend->selectTime;
							clipStartTime = pFragmentBlend->startTime;
						}
						clipStartTime -= fragKey.tranStartTimeRelative;

						if (clipChangeCount)
						{
							CFragment fragmentNew;
							MannUtils::GetFragmentFromClipTracks(fragmentNew, scopeData.animNode[eMEM_TransitionEditor], fragKey.historyItem, tranStartTime, fragKey.fragIndex);
							SFragmentBlend fragBlend;
							fragBlend.pFragment = &fragmentNew;
							fragBlend.enterTime = 0.0f;
							fragBlend.selectTime = clipSelectTime;
							fragBlend.startTime = clipStartTime;
							fragBlend.flags = fragKey.tranFlags;
							MannUtils::GetMannequinEditorManager().SetBlend(fragKey.context->database, fragKey.tranFragFrom, fragKey.tranFragTo, fragKey.tranTagFrom, fragKey.tranTagTo, fragKey.tranBlendUid, fragBlend);

							CMannequinDialog& mannDialog = *CMannequinDialog::GetCurrentInstance();
							mannDialog.TransitionBrowser()->Refresh();
						}
						else if (hasPrevClip)
						{
							SFragmentBlend fragBlendNew = *pFragmentBlend;
							fragBlendNew.selectTime = clipSelectTime;
							fragBlendNew.startTime = clipStartTime;
							fragBlendNew.flags = fragKey.tranFlags;
							MannUtils::GetMannequinEditorManager().SetBlend(fragKey.context->database, fragKey.tranFragFrom, fragKey.tranFragTo, fragKey.tranTagFrom, fragKey.tranTagTo, fragKey.tranBlendUid, fragBlendNew);

							CMannequinDialog& mannDialog = *CMannequinDialog::GetCurrentInstance();
							mannDialog.TransitionBrowser()->Refresh();
						}
					}
				}
			}
		}
	}

	if (anyChanges)
	{
		SetHistoryFromUI();

		PopulateAllClipTracks();
	}

	if (m_sequence.get())
		m_wndNodes.SetSequence(m_sequence.get());

	if (m_sequencePlayback)
	{
		m_sequencePlayback->SetTime(m_fTime, true);
	}

	//--- Reset the track based change counts
	const uint32 numNodes = m_sequence->GetNodeCount();
	for (uint32 i = 0; i < numNodes; i++)
	{
		CSequencerNode* seqNode = m_sequence->GetNode(i);
		const uint32 numTracks = seqNode->GetTrackCount();
		for (uint32 t = 0; t < numTracks; t++)
		{
			CSequencerTrack* seqTrack = seqNode->GetTrackByIndex(t);
			seqTrack->ResetChangeCount();
		}
	}
}

void CTransitionEditorPage::LoadSequence(const int scopeContextIdx, const FragmentID fromID, const FragmentID toID, const SFragTagState fromFragTag, const SFragTagState toFragTag, const SFragmentBlendUid blendUid)
{
	m_fromID = fromID;
	m_toID = toID;
	m_fromFragTag = fromFragTag;
	m_toFragTag = toFragTag;
	m_scopeMaskFrom = m_contexts->m_controllerDef->GetScopeMask(fromID, fromFragTag);
	m_scopeMaskTo = m_contexts->m_controllerDef->GetScopeMask(toID, toFragTag);

	m_forcedBlendUid = blendUid;

	// load the blend into the history
	m_fragmentHistory->m_history.LoadSequence(scopeContextIdx, fromID, toID, fromFragTag, toFragTag, blendUid, m_tagState);

	// this sets the keys onto each scope (track?)
	m_fragmentHistory->m_history.UpdateScopeMasks(m_contexts, m_tagState);

	m_sequencePlayback->SetTime(0.0f);

	// this goes away and populates everything like magic
	SetUIFromHistory();

	m_wndNodes.SetSequence(m_sequence.get());
	m_pKeyProperties->SetSequence(m_sequence.get());

	PopulateTagList();

	OnUpdateTV(true);
}

//////////////////////////////////////////////////////////////////////////
void CTransitionEditorPage::ClearSequence()
{
	if (m_sequencePlayback != NULL)
	{
		m_sequencePlayback->SetTime(0.0f);
	}

	m_wndNodes.SetSequence(NULL);
	m_pKeyProperties->SetSequence(nullptr);
}

//////////////////////////////////////////////////////////////////////////
void CTransitionEditorPage::OnSequenceRestart(float newTime)
{
	m_modelViewport->OnSequenceRestart(newTime);
	m_bRestartingSequence = true;
}

//////////////////////////////////////////////////////////////////////////
void CTransitionEditorPage::PopulateTagList()
{
	// Make all tags that are used in the transition (from or to) non-zero
	SFragTagState transitionTags;
	transitionTags.globalTags = m_fromFragTag.globalTags | m_toFragTag.globalTags;
	transitionTags.fragmentTags = m_fromFragTag.fragmentTags | m_toFragTag.fragmentTags;

	// Store the current preview tag state
	const TagState globalTags = m_contexts->viewData[eMEM_TransitionEditor].m_pAnimContext->state.GetMask();

	SFragTagState usedTags(TAG_STATE_EMPTY, TAG_STATE_EMPTY);

	// Subtract scope tags from the transition tags
	const uint32 numScopes = m_contexts->m_controllerDef->m_scopeDef.size();
	SFragTagState queryGlobalTags = transitionTags;
	for (uint32 i = 0; i < numScopes; i++)
	{
		queryGlobalTags.globalTags = m_contexts->m_controllerDef->m_tags.GetDifference(queryGlobalTags.globalTags, m_contexts->m_controllerDef->m_scopeDef[i].additionalTags);
	}

	// Determine which tags are used in the history
	const CFragmentHistory& history = m_fragmentHistory->m_history;
	const uint32 numItems = history.m_items.size();
	for (uint32 i = 0; i < numItems; i++)
	{
		const CFragmentHistory::SHistoryItem& item = history.m_items[i];
		FragmentID fragID = item.fragment;

		if (fragID != FRAGMENT_ID_INVALID)
		{
			const uint32 numContexts = m_contexts->m_contextData.size();
			for (uint32 c = 0; c < numContexts; c++)
			{
				const SScopeContextData& context = m_contexts->m_contextData[c];
				if (context.database)
				{
					SFragTagState contextUsedTags;
					context.database->QueryUsedTags(fragID, queryGlobalTags, contextUsedTags);

					usedTags.globalTags = m_contexts->m_controllerDef->m_tags.GetUnion(usedTags.globalTags, contextUsedTags.globalTags);
				}
			}
		}
	}

	// Enable tags that are used in the history but not forced by the transition tags
	TagState enabledControls = m_contexts->m_controllerDef->m_tags.GetDifference(usedTags.globalTags, transitionTags.globalTags, true);

	// Update the properties pane with the relevant tags
	m_tagVars->DeleteAllVariables();
	m_tagControls.Init(m_tagVars, m_contexts->viewData[eMEM_TransitionEditor].m_pAnimContext->state.GetDef(), enabledControls);

	m_pTagsPanel->DeleteVars();
	m_pTagsPanel->SetVarBlock(m_tagVars.get(), functor(*this, &CTransitionEditorPage::OnInternalVariableChange), false);

	// set this up with the initial values we've already got
	SFragTagState fragTagState;
	fragTagState.globalTags = m_tagState;
	SetTagStateOnCtrl(fragTagState);
}

//////////////////////////////////////////////////////////////////////////
void CTransitionEditorPage::OnInternalVariableChange(IVariable* pVar)
{
	if (!m_bRefreshingTagCtrl)
	{
		SFragTagState tagState = GetTagStateFromCtrl();

		const uint32 numContexts = m_contexts->m_controllerDef->m_scopeContexts.GetNum();
		for (uint32 i = 0; i < numContexts; i++)
		{
			const SScopeContextData* contextData = m_contexts->GetContextDataForID(tagState.globalTags, i, eMEM_TransitionEditor);
			if (contextData)
			{
				const bool res = CMannequinDialog::GetCurrentInstance()->EnableContextData(eMEM_TransitionEditor, contextData->dataID);
				if (!res)
				{
					CQuestionDialog::SWarning(tr("Mannequin Error"), tr("Cannot set that value as it has no parent context.\nIs it a scope/barrel attachment that needs a gun tag setting first?"));

					// reset the displayed info?
					CMannequinDialog::GetCurrentInstance()->ClearContextData(eMEM_TransitionEditor, i);
					tagState.globalTags = m_tagState;
					SetTagStateOnCtrl(tagState);
				}
			}
			else
			{
				CMannequinDialog::GetCurrentInstance()->ClearContextData(eMEM_TransitionEditor, i);
			}
		}

		SetUIFromHistory();

		m_tagState = tagState.globalTags;
		m_contexts->viewData[eMEM_TransitionEditor].m_pAnimContext->state = tagState.globalTags;
		OnUpdateTV();
	}
}

//////////////////////////////////////////////////////////////////////////
void CTransitionEditorPage::ResetForcedBlend()
{
	m_forcedBlendUid = SFragmentBlendUid();
}

//////////////////////////////////////////////////////////////////////////
void CTransitionEditorPage::SelectFirstKey()
{
	if (!m_wndTrackPanel.SelectFirstKey(SEQUENCER_PARAM_TRANSITIONPROPS))
	{
		if (!m_wndTrackPanel.SelectFirstKey(SEQUENCER_PARAM_ANIMLAYER))
		{
			if (!m_wndTrackPanel.SelectFirstKey(SEQUENCER_PARAM_PROCLAYER))
			{
				m_wndTrackPanel.SelectFirstKey();
			}
		}
	}
}

//////////////////////////////////////////////////////////////////////////
void CTransitionEditorPage::SetTagStateOnCtrl(const SFragTagState& tagState)
{
	m_bRefreshingTagCtrl = true;
	m_tagControls.Set(tagState.globalTags);
	m_bRefreshingTagCtrl = false;
}

//////////////////////////////////////////////////////////////////////////
SFragTagState CTransitionEditorPage::GetTagStateFromCtrl() const
{
	SFragTagState ret;
	ret.globalTags = m_tagControls.Get();

	return ret;
}

//////////////////////////////////////////////////////////////////////////
void CTransitionEditorPage::InitialiseToPreviewFile(const XmlNodeRef& xmlSequenceRoot)
{
	ResetForcedBlend();

	m_modelViewport->SetActionController(m_contexts->viewData[eMEM_TransitionEditor].m_pActionController);

	m_contextHistory.reset(new SFragmentHistoryContext(*m_contexts->viewData[eMEM_TransitionEditor].m_pActionController));
	m_contextHistory->m_history.LoadSequence(xmlSequenceRoot);
	m_contextHistory->m_history.UpdateScopeMasks(m_contexts, m_tagState);

	m_fragmentHistory.reset(new SFragmentHistoryContext(*m_contexts->viewData[eMEM_TransitionEditor].m_pActionController));

	m_tagState = m_contexts->viewData[eMEM_TransitionEditor].m_pAnimContext->state.GetMask();

	m_fMaxTime = m_fragmentHistory->m_history.m_endTime - m_fragmentHistory->m_history.m_firstTime;

	m_sequencePlayback = new CFragmentSequencePlayback(m_fragmentHistory->m_history, *m_contexts->viewData[eMEM_TransitionEditor].m_pActionController, eMEM_TransitionEditor);
	//m_sequencePlayback = new CActionSequencePlayback(ACTPreviewFileION_SCOPES_ALL, 0, 0, m_fragmentHistory->m_history, true);
	//m_sequencePlayback->SetMaxTime(m_fMaxTime);
	//m_contexts->viewData[eMEM_TransitionEditor].m_pActionController->Queue(m_sequencePlayback);

	SetUIFromHistory();
	PopulateTagList();
}

//////////////////////////////////////////////////////////////////////////
void CTransitionEditorPage::SetTagState(const TagState& tagState)
{
	const CTagDefinition& tagDef = m_contexts->m_controllerDef->m_tags;
	TagState tsNew = tagDef.GetUnion(m_tagState, tagState);
	m_contexts->viewData[eMEM_TransitionEditor].m_pAnimContext->state = tsNew;

	//--- Updated associated contexts
	const uint32 numContexts = m_contexts->m_controllerDef->m_scopeContexts.GetNum();
	for (uint32 i = 0; i < numContexts; i++)
	{
		const SScopeContextData* contextData = m_contexts->GetContextDataForID(tsNew, i, eMEM_TransitionEditor);
		if (contextData)
		{
			CMannequinDialog::GetCurrentInstance()->EnableContextData(eMEM_TransitionEditor, contextData->dataID);
		}
		else
		{
			CMannequinDialog::GetCurrentInstance()->ClearContextData(eMEM_TransitionEditor, i);
		}
	}
}

//////////////////////////////////////////////////////////////////////////
void CTransitionEditorPage::SetTime(float fTime)
{
	if (m_sequencePlayback != NULL)
	{
		m_sequencePlayback->SetTime(fTime, true);
	}

	m_wndTrackPanel.SetCurrTime(fTime, true);
}
