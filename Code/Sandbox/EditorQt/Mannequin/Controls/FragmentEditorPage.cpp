// Copyright 2012-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "FragmentEditorPage.h"

#include <ICryMannequinEditor.h>
#include <CryIcon.h>
#include <QAction>
#include <QCursor>
#include <QLabel>
#include <QMenu>
#include <QPalette>
#include <QSettings>
#include <QShowEvent>
#include <QSplitter>
#include <QToolBar>
#include <QVBoxLayout>

#include "FragmentBrowser.h"
#include "PreviewerPage.h"
#include "Mannequin/FragmentTrack.h"
#include "Mannequin/FragmentEditor.h"
#include "Mannequin/MannKeyPropertiesDlgFE.h"
#include "Mannequin/MannequinDialog.h"
#include "Mannequin/MannequinModelViewport.h"
#include "Mannequin/MannequinNodes.h"
#include "Controls/PropertiesPanel.h"
#include "Mannequin/MannequinPlayback.h"
#include "Mannequin/MannDebugOptionsDialog.h"
#include <QT/Widgets/QVarBlockPropertyTree.h>
#include <QViewportPane.h>
// For persistent debugging
#include <CryGame/IGameFramework.h>

//////////////////////////////////////////////////////////////////////////

CFragmentEditorPage::CFragmentEditorPage(QWidget* pParent)
	: CMannequinEditorPage(pParent),
	m_contexts(nullptr),
	m_bTimeWasChanged(false),
	m_modelViewport(nullptr)
{
}

void CFragmentEditorPage::Initialize()
{
	m_contexts = CMannequinDialog::GetCurrentInstance()->Contexts();

	m_fTime = 0.0f;
	m_playSpeed = 1.0f;
	m_bPlay = false;
	m_bLoop = false;
	m_draggingTime = false;
	m_bRestartingSequence = false;
	m_bRefreshingTagCtrl = false;
	m_bReadingTagCtrl = false;

	m_fragmentPlayback = NULL;
	m_sequencePlayback = NULL;

	m_tagVars.reset(new CVarBlock());

	m_wndTrackPanel.SetMannequinContexts(m_contexts);
	m_wndTrackPanel.SetTimeRange(0, 2.0f);
	m_wndTrackPanel.SetTimeScale(100, 0);
	m_wndTrackPanel.SetCurrTime(0);
	QPalette trackPalette = m_wndTrackPanel.palette();
	trackPalette.setColor(QPalette::Window, QColor(248, 248, 248));
	trackPalette.setColor(QPalette::Base, QColor(248, 248, 248));
	trackPalette.setColor(QPalette::WindowText, QColor(25, 25, 25));
	trackPalette.setColor(QPalette::Text, QColor(25, 25, 25));
	m_wndTrackPanel.setPalette(trackPalette);

	m_modelViewport = new CMannequinModelViewport(eMEM_FragmentEditor);
	m_modelViewport->SetType(ET_ViewportModel);
	m_modelViewport->SetTimelineUnits(m_wndTrackPanel.GetTickDisplayMode());
	m_pViewportWidget = new QViewportWidget(m_modelViewport);
	m_pViewportWidget->setMinimumSize(50, 50);
	m_modelViewport->SetViewWidget(static_cast<QViewportWidget*>(m_pViewportWidget));

	m_wndNodes.SetKeyListCtrl(&m_wndTrackPanel);
	m_wndNodes.SetSequence(m_wndTrackPanel.GetSequence());

	m_pKeyProperties = new CMannKeyPropertiesDlgFE();
	m_pKeyProperties->SetKeysCtrl(&m_wndTrackPanel);
	m_pKeyProperties->SetSequence(m_wndTrackPanel.GetSequence());
	m_pKeyProperties->SetPropertyHeaderHidden(true);

	m_pTagsPanel = new CPropertiesPanel(this);
	m_pTagsPanel->SetTitle("Preview Filter Tags");
	m_pTagsPanel->GetPropertyCtrl()->setHeaderHidden(true);
	const auto titleLabels = m_pTagsPanel->findChildren<QLabel*>(QString(), Qt::FindDirectChildrenOnly);
	if (!titleLabels.isEmpty())
	{
		QLabel* pTitle = titleLabels.front();
		pTitle->setText(tr("Preview Filter Tags"));
		pTitle->setFixedHeight(20);
		pTitle->setStyleSheet(QStringLiteral(
			"background-color: rgb(51, 51, 51); color: white; padding-left: 4px;"
			"border: 1px solid rgb(24, 24, 24);"));
	}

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

	// Set up timeline units
	int nTimelineUnits = QSettings().value("Mannequin/FragmentEditor/TimelineUnits", m_wndTrackPanel.GetTickDisplayMode()).toInt();
	if (nTimelineUnits != m_wndTrackPanel.GetTickDisplayMode())
	{
		OnToggleTimelineUnits();
	}

}

CFragmentEditorPage::~CFragmentEditorPage()
{
	QSettings().setValue("Mannequin/FragmentEditor/TimelineUnits", m_wndTrackPanel.GetTickDisplayMode());
}

void CFragmentEditorPage::InitToolbar()
{
	m_pToolBar = new QToolBar(this);
	m_pToolBar->setMovable(false);
	m_pToolBar->setFloatable(false);
	m_pToolBar->setIconSize(QSize(16, 16));
	m_pToolBar->setToolButtonStyle(Qt::ToolButtonIconOnly);
	m_pToolBar->setFixedHeight(29);
	m_pToolBar->setStyleSheet(QStringLiteral("QToolBar { border-top: 1px solid rgb(28, 28, 28); spacing: 1px; }"));
	m_pTimeLabel = new QLabel(m_pToolBar);
	m_pTimeLabel->setMinimumWidth(98);
	m_pTimeLabel->setAlignment(Qt::AlignCenter);
	m_pTimeLabel->setStyleSheet(QStringLiteral(
		"background-color: rgb(242, 242, 242); color: rgb(20, 20, 20);"
		"border: 1px solid rgb(120, 120, 120); padding: 1px 5px; font-weight: bold;"));
	m_pToolBar->addWidget(m_pTimeLabel);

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
	addAction("icons:Trackview/Go_To_Next_Key.ico", "Time to Key", [this]() { OnSetTimeToKey(); });
	addAction("icons:Trackview/Time_Snapping.ico", "Units", [this]() { OnToggleTimelineUnits(); });
	addAction("icons:General/Reload.ico", "Reload", [this]() { OnReloadAnimations(); });
	m_pLookAtAction = addAction("icons:common/animation_lookpose.ico", "Look At", [this]() { OnToggleLookat(); }, true);
	m_pRotateAction = addAction("icons:Navigation/Basics_Rotate.ico", "Rotate", [this]() { OnClickRotateLocator(); }, true);
	m_pTranslateAction = addAction("icons:Navigation/Basics_Move.ico", "Translate", [this]() { OnClickTranslateLocator(); }, true);
	m_pAttachAction = addAction("icons:common/animation_attachement.ico", "Attach", [this]() { OnToggleAttachToEntity(); }, true);
	m_pSceneRootsAction = addAction("icons:level_explorer_full_hierarchy.ico", "Scene Roots", [this]() { OnToggleShowSceneRoots(); }, true);
	SetTimeDisplay(m_fTime);
	ValidateToolbarButtonsState();
}

void CFragmentEditorPage::ValidateToolbarButtonsState()
{
	UpdateToolbarState();
}

void CFragmentEditorPage::SaveLayout(const XmlNodeRef& xmlLayout)
{
	const QList<int> mainSizes = m_pMainSplitter->sizes();
	const QList<int> topSizes = m_pTopSplitter->sizes();
	const QList<int> trackSizes = m_pTrackSplitter->sizes();
	xmlLayout->setAttr("FragmentMainTop", mainSizes.value(0));
	xmlLayout->setAttr("FragmentMainBottom", mainSizes.value(1));
	xmlLayout->setAttr("FragmentViewport", topSizes.value(0));
	xmlLayout->setAttr("FragmentTags", topSizes.value(1));
	xmlLayout->setAttr("FragmentNodes", trackSizes.value(0));
	xmlLayout->setAttr("FragmentTimeline", trackSizes.value(1));
	xmlLayout->setAttr("FragmentProperties", trackSizes.value(2));
}

void CFragmentEditorPage::LoadLayout(const XmlNodeRef& xmlLayout)
{
	int mainTop = 470, mainBottom = 200, viewport = 405, tags = 365, nodes = 200, timeline = 290, properties = 275;
	xmlLayout->getAttr("FragmentMainTop", mainTop);
	xmlLayout->getAttr("FragmentMainBottom", mainBottom);
	xmlLayout->getAttr("FragmentViewport", viewport);
	xmlLayout->getAttr("FragmentTags", tags);
	xmlLayout->getAttr("FragmentNodes", nodes);
	xmlLayout->getAttr("FragmentTimeline", timeline);
	xmlLayout->getAttr("FragmentProperties", properties);
	m_pMainSplitter->setSizes({ mainTop, mainBottom });
	m_pTopSplitter->setSizes({ viewport, tags });
	m_pTrackSplitter->setSizes({ nodes, timeline, properties });
}

void CFragmentEditorPage::showEvent(QShowEvent* pEvent)
{
	CMannequinEditorPage::showEvent(pEvent);

	if (auto pMannequinDialog = CMannequinDialog::GetCurrentInstance())
	{
		m_wndNodes.SyncKeyCtrl();

		pMannequinDialog->ShowFragmentsPane();
	}
}

float CFragmentEditorPage::GetMarkerTimeStart() const
{
	return m_wndTrackPanel.GetMarkedTime().start;
}

float CFragmentEditorPage::GetMarkerTimeEnd() const
{
	return m_wndTrackPanel.GetMarkedTime().end;
}

void CFragmentEditorPage::InstallAction(float time)
{
	OnSequenceRestart(time);

	if (m_fragmentPlayback)
	{
		m_fragmentPlayback->Release();
	}
	ActionScopes fragmentScopeMask = m_wndTrackPanel.GetFragmentScopeMask();
	m_fragmentPlayback = new CFragmentPlayback(fragmentScopeMask, 0);
	SFragTagState tagState = m_wndTrackPanel.GetTagState();
	m_fragmentPlayback->SetFragment(m_wndTrackPanel.GetFragmentID(), tagState.fragmentTags, m_wndTrackPanel.GetFragmentOptionIdx(), m_wndTrackPanel.GetMaxTime());
	m_contexts->viewData[eMEM_FragmentEditor].m_pActionController->Queue(*m_fragmentPlayback);

	m_sequencePlayback->SetTime(time, true);
	m_fragmentPlayback->SetTime(time);
	CreateLocators();
}

void CFragmentEditorPage::Update()
{
	const float lastTime = m_fTime;
	bool isDraggingTime = m_wndTrackPanel.IsDraggingTime();
	float dsTime = m_wndTrackPanel.GetTime();
	if (m_bTimeWasChanged)
		dsTime = m_fTime;

	float effectiveSpeed = m_playSpeed;
	if (isDraggingTime || !m_bPlay)
		effectiveSpeed = 0.0f;

	// important to call before InstallAction (for sound muting through m_bPaused)
	m_modelViewport->SetPlaybackMultiplier(effectiveSpeed);
	if (isDraggingTime || m_bTimeWasChanged)
	{
		if (m_fTime != dsTime || m_bTimeWasChanged)
		{
			InstallAction(dsTime);
		}

		m_fTime = dsTime;
		m_bTimeWasChanged = false;
	}

	SetTimeDisplay(m_fTime);

	m_sequencePlayback->Update(gEnv->pTimer->GetFrameTime() * effectiveSpeed, ModelViewport());

	m_draggingTime = isDraggingTime;

	if (m_fragmentPlayback)
	{
		if (m_fragmentPlayback->ReachedEnd())
		{
			if (m_bLoop)
			{
				const float startTime = GetMarkerTimeStart();

				InstallAction(startTime);

				// Set silent mode off.
				m_bRestartingSequence = false;
			}
			else
			{
				m_bPlay = false;
			}
		}

		m_fTime = m_fragmentPlayback->GetTimeSinceInstall();
	}
	m_wndTrackPanel.SetCurrTime(m_fTime);
	CheckForLocatorChanges(lastTime, m_fTime);

	if (MannUtils::IsSequenceDirty(m_contexts, m_wndTrackPanel.GetSequence(), m_lastChange, eMEM_FragmentEditor))
	{
		m_wndTrackPanel.OnAccept();

		InstallAction(m_fTime);

		m_wndTrackPanel.SetCurrTime(m_fTime, true);
	}

	m_pKeyProperties->OnUpdate();

	m_bRestartingSequence = false;

	UpdateToolbarState();
}

//////////////////////////////////////////////////////////////////////////
void CFragmentEditorPage::OnGoToStart()
{
	SetTime(0.0f);
	m_bPlay = false;
	m_bTimeWasChanged = true;
}

//////////////////////////////////////////////////////////////////////////
void CFragmentEditorPage::OnGoToEnd()
{
	SetTime(m_fragmentPlayback->GetTimeMax());
	m_bPlay = false;
}

//////////////////////////////////////////////////////////////////////////
void CFragmentEditorPage::OnPlay()
{
	m_bPlay = !m_bPlay;

	if (m_bPlay)
	{
		if (m_fragmentPlayback && m_fragmentPlayback->ReachedEnd())
		{
			const float startTime = GetMarkerTimeStart();
			m_fTime = startTime;
		}
		// important to trigger InstallAction for audio to play
		m_bTimeWasChanged = true;
	}
}

//////////////////////////////////////////////////////////////////////////
void CFragmentEditorPage::OnLoop()
{
	m_bLoop = !m_bLoop;
}

//////////////////////////////////////////////////////////////////////////
void CFragmentEditorPage::OnToggle1P()
{
	m_modelViewport->ToggleCamera();
}

//////////////////////////////////////////////////////////////////////////
void CFragmentEditorPage::OnShowDebugOptions()
{
	CMannequinDebugOptionsDialog dialog(ModelViewport(), this);
	dialog.DoModal();
	UpdateToolbarState();
}

//////////////////////////////////////////////////////////////////////////
void CFragmentEditorPage::SetTimeToSelectedKey()
{
	CSequencerUtils::SelectedKeys selectedKeys;
	CSequencerUtils::GetSelectedKeys(m_wndTrackPanel.GetSequence(), selectedKeys);

	if (selectedKeys.keys.size() == 1)
	{
		CSequencerUtils::SelectedKey& key = selectedKeys.keys[0];
		CRY_ASSERT(key.pTrack != NULL);

		CSequencerKey* pKey = key.pTrack->GetKey(key.nKey);
		CRY_ASSERT(pKey != NULL);

		float fTime = pKey->m_time;
		SetTime(fTime);
		m_wndTrackPanel.SetCurrTime(fTime, true);
	}
}

void CFragmentEditorPage::OnSetTimeToKey()
{
	SetTimeToSelectedKey();
}

//////////////////////////////////////////////////////////////////////////
void CFragmentEditorPage::SetTime(float fTime)
{
	m_fTime = fTime;
	m_bTimeWasChanged = true;
}

//////////////////////////////////////////////////////////////////////////
void CFragmentEditorPage::OnToggleTimelineUnits()
{
	// Enum has 2 states, so (oldMode + 1) % 2
	m_wndTrackPanel.SetTickDisplayMode((ESequencerTickMode)((m_wndTrackPanel.GetTickDisplayMode() + 1) & 1));
	if (m_modelViewport)
		m_modelViewport->SetTimelineUnits(m_wndTrackPanel.GetTickDisplayMode());
}

//////////////////////////////////////////////////////////////////////////
void CFragmentEditorPage::OnReloadAnimations()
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
	//QT_TODO("Need other Animation Browser")
	/*
	   CAnimationBrowser *pAnimationBrowser = m_modelViewport->GetAnimBrowserPanel();
	   if( pAnimationBrowser != NULL )
	   {
	   pAnimationBrowser->ReloadAnimations();
	   }
	 */

	SetTime(0.0f);
}

//////////////////////////////////////////////////////////////////////////
void CFragmentEditorPage::OnToggleLookat()
{
	m_modelViewport->ToggleLookingAtCamera();
	UpdateToolbarState();
}

//////////////////////////////////////////////////////////////////////////
void CFragmentEditorPage::OnClickRotateLocator()
{
	m_modelViewport->SetLocatorRotateMode();
	UpdateToolbarState();
}

//////////////////////////////////////////////////////////////////////////
void CFragmentEditorPage::OnClickTranslateLocator()
{
	m_modelViewport->SetLocatorTranslateMode();
	UpdateToolbarState();
}

//////////////////////////////////////////////////////////////////////////
void CFragmentEditorPage::OnToggleAttachToEntity()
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

//////////////////////////////////////////////////////////////////////////
void CFragmentEditorPage::OnPlayMenu()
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
//////////////////////////////////////////////////////////////////////////
void CFragmentEditorPage::OnToggleShowSceneRoots()
{
	m_modelViewport->SetShowSceneRoots(!m_modelViewport->IsShowingSceneRoots());
	UpdateToolbarState();
}

void CFragmentEditorPage::SetTimeDisplay(float time)
{
	const int fps = qMax(1, qRound(m_wndTrackPanel.GetSnapFps()));
	const int totalFrames = qMax(0, qRound(time * fps));
	const int frame = totalFrames % fps;
	const int totalSeconds = totalFrames / fps;
	const int seconds = totalSeconds % 60;
	const int minutes = (totalSeconds / 60) % 60;
	const int hours = totalSeconds / 3600;
	m_pTimeLabel->setText(QStringLiteral("%1:%2:%3 (%4)")
		.arg(hours, 2, 10, QLatin1Char('0'))
		.arg(minutes, 2, 10, QLatin1Char('0'))
		.arg(seconds, 2, 10, QLatin1Char('0'))
		.arg(frame, 2, 10, QLatin1Char('0')));
}

void CFragmentEditorPage::UpdateToolbarState()
{
	const bool enabled = CMannequinDialog::GetCurrentInstance()->PreviewFileLoaded();
	m_pPlayAction->setEnabled(enabled);
	m_pLoopAction->setEnabled(enabled);
	m_pPlayAction->setChecked(m_bPlay);
	m_pLoopAction->setChecked(m_bLoop);
	m_pLookAtAction->setChecked(m_modelViewport->IsLookingAtCamera());
	m_pRotateAction->setChecked(!m_modelViewport->IsTranslateLocatorMode());
	m_pTranslateAction->setChecked(m_modelViewport->IsTranslateLocatorMode());
	m_pAttachAction->setChecked(m_modelViewport->IsAttachedToEntity());
	m_pSceneRootsAction->setChecked(m_modelViewport->IsShowingSceneRoots());
	m_pFirstPersonAction->setChecked(m_modelViewport->IsCameraAttached());
}

void CFragmentEditorPage::UpdateSelectedFragment()
{
	const SFragTagState tagState = m_wndTrackPanel.GetTagState();
	SetTagState(m_wndTrackPanel.GetFragmentID(), tagState);

	ActionScopes fragmentScopeMask = m_wndTrackPanel.GetFragmentScopeMask();
	ActionScopes sequenceScopeMask = (~fragmentScopeMask) & m_contexts->viewData[eMEM_FragmentEditor].m_pActionController->GetActiveScopeMask();

	m_sequencePlayback->SetScopeMask(sequenceScopeMask);
	SetTime(0.0f);

	CMannequinDialog::GetCurrentInstance()->PopulateTagList();
	CMannequinDialog::GetCurrentInstance()->SetTagStateOnCtrl();

	m_wndNodes.SetSequence(m_wndTrackPanel.GetSequence());

	CreateLocators();
}

void CFragmentEditorPage::CreateLocators()
{
	m_modelViewport->ClearLocators();

	if (m_wndTrackPanel.GetFragmentID() != FRAGMENT_ID_INVALID)
	{
		const CFragmentHistory& history = m_wndTrackPanel.GetFragmentHistory()->m_history;
		const uint32 numHistoryItems = history.m_items.size();
		for (uint32 h = 0; h < numHistoryItems; h++)
		{
			const CFragmentHistory::SHistoryItem& item = history.m_items[h];

			if ((item.type == CFragmentHistory::SHistoryItem::Param) && item.isLocation)
			{
				m_modelViewport->AddLocator(h, item.paramName, item.param.value);
			}
		}

		CSequencerUtils::SelectedKeys selectedKeys;
		CSequencerUtils::GetSelectedKeys(m_wndTrackPanel.GetSequence(), selectedKeys);

		for (int i = 0; i < selectedKeys.keys.size(); ++i)
		{
			CSequencerUtils::SelectedKey& selectedKey = selectedKeys.keys[i];

			const ESequencerParamType paramType = selectedKey.pTrack->GetParameterType();
			if (paramType == SEQUENCER_PARAM_PROCLAYER)
			{
				CProcClipKey key;
				selectedKey.pTrack->GetKey(selectedKey.nKey, &key);

				const float startTime = key.m_time;
				const float endTime = startTime + selectedKey.pTrack->GetKeyDuration(selectedKey.nKey);
				const bool currentlyActive = startTime <= m_fTime && m_fTime < endTime;

				if (currentlyActive && key.pParams)
				{
					QuatT transform;

					IEntity* pEntity = selectedKey.pNode->GetEntity();
					CRY_ASSERT(pEntity != NULL);

					IProceduralParamsEditor::SEditorCreateTransformGizmoResult result = key.pParams->OnEditorCreateTransformGizmo(*pEntity);
					if (result.createGizmo)
					{
						m_modelViewport->AddLocator(numHistoryItems + i, "ProcClip", result.gizmoLocation, pEntity, result.jointId, result.pAttachment, result.paramCRC, result.helperName);
					}
				}
			}
		}
	}
}

//////////////////////////////////////////////////////////////////////////
void CFragmentEditorPage::CheckForLocatorChanges(const float lastTime, const float newTime)
{
	if (lastTime == newTime)
		return;

	const CSequencerSequence* pSequence = m_wndTrackPanel.GetSequence();
	const int nNumNodes = pSequence->GetNodeCount();
	for (int nodeID = 0; nodeID < nNumNodes; ++nodeID)
	{
		const CSequencerNode* pNode = pSequence->GetNode(nodeID);
		const int nNumTracks = pNode->GetTrackCount();
		for (int trackID = 0; trackID < nNumTracks; ++trackID)
		{
			const CSequencerTrack* pTrack = pNode->GetTrackByIndex(trackID);
			const int nNumKeys = pTrack->GetNumKeys();
			for (int keyID = 0; keyID < nNumKeys; ++keyID)
			{
				const CSequencerKey* pKey = pTrack->GetKey(keyID);
				const float startTime = pKey->m_time;
				const float endTime = startTime + pTrack->GetKeyDuration(keyID);

				bool prevActive = startTime <= lastTime && lastTime < endTime;
				bool nowActive = startTime <= newTime && newTime < endTime;

				if (prevActive ^ nowActive)
				{
					// There is at least one change - create the locator(s)!
					CreateLocators();
					return;
				}
			}
		}
	}
}

//////////////////////////////////////////////////////////////////////////
void CFragmentEditorPage::SetTagState(const FragmentID fragID, const SFragTagState& tagState)
{
	// Remove scope tags from request so that separate scopes are still able to play distinct fragment options
	TagState tsRequest = tagState.globalTags;
	const uint32 numScopes = m_contexts->m_controllerDef->m_scopeDef.size();
	for (uint32 i = 0; i < numScopes; i++)
	{
		tsRequest = m_contexts->m_controllerDef->m_tags.GetDifference(tsRequest, m_contexts->m_controllerDef->m_scopeDef[i].additionalTags);
	}

	// Get the union of the requested TagState and the global override m_globalTags
	const CTagDefinition& tagDef = m_contexts->m_controllerDef->m_tags;
	const SFragTagState newTagState(tagDef.GetUnion(m_globalTags, tsRequest), tagState.fragmentTags);
	m_contexts->viewData[eMEM_FragmentEditor].m_pAnimContext->state = newTagState.globalTags;

	CMannequinDialog& mannDialog = *CMannequinDialog::GetCurrentInstance();

	//--- Updated associated contexts
	const uint32 numContexts = m_contexts->m_controllerDef->m_scopeContexts.GetNum();
	for (uint32 i = 0; i < numContexts; i++)
	{
		const SScopeContextData* contextData = m_contexts->GetContextDataForID(newTagState, fragID, i, eMEM_FragmentEditor);
		if (contextData)
		{
			mannDialog.EnableContextData(eMEM_FragmentEditor, contextData->dataID);
		}
		else
		{
			mannDialog.ClearContextData(eMEM_FragmentEditor, i);
		}
	}

	//--- Ensure that the currently selected context is always active for editing
	mannDialog.EnableContextData(eMEM_FragmentEditor, mannDialog.FragmentBrowser()->GetScopeContextId());

	PopulateTagList();
}

//////////////////////////////////////////////////////////////////////////
void CFragmentEditorPage::SetTagStateOnCtrl(const SFragTagState& tagState)
{
	m_bRefreshingTagCtrl = true;
	m_tagControls.Set(tagState.globalTags);
	m_bRefreshingTagCtrl = false;
}

//////////////////////////////////////////////////////////////////////////
SFragTagState CFragmentEditorPage::GetTagStateFromCtrl() const
{
	SFragTagState ret;
	ret.globalTags = m_tagControls.Get();

	return ret;
}

//////////////////////////////////////////////////////////////////////////
void CFragmentEditorPage::OnInternalVariableChange(IVariable* pVar)
{
	if (!m_bRefreshingTagCtrl)
	{
		m_bReadingTagCtrl = true;
		const SFragTagState tagState = GetTagStateFromCtrl();
		m_globalTags = tagState.globalTags;
		UpdateSelectedFragment();
		m_bReadingTagCtrl = false;
	}
}

//////////////////////////////////////////////////////////////////////////
void CFragmentEditorPage::OnSequenceRestart(float timePassed)
{
	m_modelViewport->OnSequenceRestart(timePassed);
	m_bRestartingSequence = true;
}

//////////////////////////////////////////////////////////////////////////
void CFragmentEditorPage::PopulateTagList()
{
	if (!m_bReadingTagCtrl && m_wndTrackPanel.GetFragmentHistory())
	{
		const SFragTagState tagsStateSelected = m_wndTrackPanel.GetTagState();
		const ActionScopes availableScopeMask = ~m_wndTrackPanel.GetFragmentScopeMask();
		SFragTagState usedTags(TAG_STATE_EMPTY, TAG_STATE_EMPTY);

		const uint32 numScopes = m_contexts->m_controllerDef->m_scopeDef.size();
		SFragTagState queryGlobalTags = tagsStateSelected;
		for (uint32 i = 0; i < numScopes; i++)
		{
			queryGlobalTags.globalTags = m_contexts->m_controllerDef->m_tags.GetDifference(queryGlobalTags.globalTags, m_contexts->m_controllerDef->m_scopeDef[i].additionalTags);
		}

		const CFragmentHistory& history = m_wndTrackPanel.GetFragmentHistory()->m_history;
		const uint32 numItems = history.m_items.size();
		for (uint32 i = 0; i < numItems; i++)
		{
			const CFragmentHistory::SHistoryItem& item = history.m_items[i];
			FragmentID fragID = item.fragment;

			if ((fragID != FRAGMENT_ID_INVALID) && ((availableScopeMask & item.installedScopeMask) == item.installedScopeMask))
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

		TagState enabledControls = m_contexts->m_controllerDef->m_tags.GetDifference(usedTags.globalTags, tagsStateSelected.globalTags, true);

		m_tagVars->DeleteAllVariables();
		m_tagControls.Init(m_tagVars, m_contexts->viewData[eMEM_FragmentEditor].m_pAnimContext->state.GetDef(), enabledControls);

		m_pTagsPanel->DeleteVars();
		m_pTagsPanel->SetVarBlock(m_tagVars.get(), functor(*this, &CFragmentEditorPage::OnInternalVariableChange), false);

		// set this up with the initial values we've already got
		SFragTagState fragTagState;
		fragTagState.globalTags = m_globalTags;
		SetTagStateOnCtrl(fragTagState);
	}
}

//////////////////////////////////////////////////////////////////////////
void CFragmentEditorPage::InitialiseToPreviewFile(const XmlNodeRef& xmlSequenceRoot)
{
	m_wndTrackPanel.InitialiseToPreviewFile(xmlSequenceRoot);
	m_modelViewport->SetActionController(m_contexts->viewData[eMEM_FragmentEditor].m_pActionController);
	m_contexts->viewData[eMEM_FragmentEditor].m_pActionController->SetFlag(AC_NoTransitions, true);
	for (uint32 i = 0; i < m_contexts->m_contextData.size(); i++)
	{
		SScopeContextData& contextData = m_contexts->m_contextData[i];
		if (contextData.viewData[eMEM_FragmentEditor].enabled && contextData.viewData[eMEM_FragmentEditor].m_pActionController)
		{
			contextData.viewData[eMEM_FragmentEditor].m_pActionController->SetFlag(AC_NoTransitions, true);
		}
	}
	SAFE_DELETE(m_sequencePlayback);
	m_fragmentPlayback = NULL;
	m_sequencePlayback = new CFragmentSequencePlayback(m_wndTrackPanel.GetFragmentHistory()->m_history, *m_contexts->viewData[eMEM_FragmentEditor].m_pActionController, eMEM_FragmentEditor, 0);

	m_globalTags = m_contexts->viewData[eMEM_FragmentEditor].m_pAnimContext->state.GetMask();
	PopulateTagList();
}

//////////////////////////////////////////////////////////////////////////
void CFragmentEditorPage::Reset()
{
	m_wndTrackPanel.SetFragment(FRAGMENT_ID_INVALID);
	m_pKeyProperties->ForceUpdate();
}
