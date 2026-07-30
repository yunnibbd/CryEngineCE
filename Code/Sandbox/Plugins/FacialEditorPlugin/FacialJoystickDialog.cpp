// Copyright 2006-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "stdafx.h"
#include <CryAnimation/ICryAnimation.h>
#include "FacialJoystickDialog.h"
#include <CrySandbox/ScopedVariableSetter.h>
#include <QComboBox>
#include <QDragEnterEvent>
#include <QDragMoveEvent>
#include <QDropEvent>
#include <QEvent>
#include <QHBoxLayout>
#include <QMimeData>
#include <QToolButton>
#include <QVBoxLayout>
#include <QWheelEvent>

namespace
{
	const char* const kChannelMimeType = "application/x-cryengine-facial-channel-descriptor";
	const char* const kLegacyChannelMimeType = "application/x-qt-windows-mime;value=\"FacialEditorChannel\"";

	string GetChannelDescriptor(const QMimeData* pMimeData)
	{
		if (!pMimeData)
			return string();

		QByteArray data;
		if (pMimeData->hasFormat(kChannelMimeType))
			data = pMimeData->data(kChannelMimeType);
		else if (pMimeData->hasFormat(kLegacyChannelMimeType))
			data = pMimeData->data(kLegacyChannelMimeType);

		return data.isEmpty() ? string() : string(data.constData());
	}
}

CFacialJoystickDialog::CFacialJoystickDialog(QWidget* pParent)
	: QWidget(pParent)
	, m_pContext(nullptr)
	, m_ctrl(this)
	, m_pFreezeLayoutButton(new QToolButton(this))
	, m_pAutoCreateKeyButton(new QToolButton(this))
	, m_pSnapMarginCombo(new QComboBox(this))
	, m_snapMargins{ 5, 10, 20, 40 }
	, m_displayedSnapMargin(0)
	, m_bIgnoreSplineChangeEvents(false)
{
	GetIEditor()->RegisterNotifyListener(this);

	m_ctrl.SetContainer(this);
	m_ctrl.setAcceptDrops(true);
	m_ctrl.installEventFilter(this);

	m_pFreezeLayoutButton->setText(tr("Edit Layout"));
	m_pFreezeLayoutButton->setCheckable(true);
	m_pAutoCreateKeyButton->setText(tr("Auto-Create Key"));
	m_pAutoCreateKeyButton->setCheckable(true);
	for (int margin : m_snapMargins)
		m_pSnapMarginCombo->addItem(QString::number(margin), margin);
	auto* pZeroAllButton = new QToolButton(this);
	pZeroAllButton->setText(tr("Zero All"));
	auto* pKeyAllButton = new QToolButton(this);
	pKeyAllButton->setText(tr("Key All"));

	connect(m_pFreezeLayoutButton, &QToolButton::clicked, this, &CFacialJoystickDialog::OnFreezeLayout);
	connect(m_pAutoCreateKeyButton, &QToolButton::clicked, this, &CFacialJoystickDialog::OnAutoCreateKeyChanged);
	connect(m_pSnapMarginCombo, static_cast<void (QComboBox::*)(int)>(&QComboBox::currentIndexChanged), this,
		[this](int index) { m_displayedSnapMargin = index; ReadDisplayedSnapMargin(); });
	connect(pZeroAllButton, &QToolButton::clicked, this, &CFacialJoystickDialog::OnZeroAll);
	connect(pKeyAllButton, &QToolButton::clicked, this, &CFacialJoystickDialog::OnKeyAll);

	auto* pToolbar = new QHBoxLayout;
	pToolbar->setContentsMargins(0, 0, 0, 0);
	pToolbar->addWidget(m_pFreezeLayoutButton);
	pToolbar->addWidget(m_pAutoCreateKeyButton);
	pToolbar->addWidget(m_pSnapMarginCombo);
	pToolbar->addWidget(pZeroAllButton);
	pToolbar->addWidget(pKeyAllButton);
	pToolbar->addStretch(1);
	auto* pLayout = new QVBoxLayout(this);
	pLayout->setContentsMargins(0, 0, 0, 0);
	pLayout->addLayout(pToolbar);
	pLayout->addWidget(&m_ctrl, 1);

	UpdateFreezeLayoutStatus();
	UpdateAutoCreateKeyStatus();
	ReadDisplayedSnapMargin();
}

CFacialJoystickDialog::~CFacialJoystickDialog()
{
	GetIEditor()->UnregisterNotifyListener(this);
}

bool CFacialJoystickDialog::eventFilter(QObject* pWatched, QEvent* pEvent)
{
	if (pWatched != &m_ctrl)
		return QWidget::eventFilter(pWatched, pEvent);

	if (pEvent->type() == QEvent::DragEnter || pEvent->type() == QEvent::DragMove)
	{
		auto* pDropEvent = static_cast<QDropEvent*>(pEvent);
		IJoystick* pJoystick = nullptr;
		IJoystick::ChannelType axis = IJoystick::ChannelTypeHorizontal;
		if (!GetChannelDescriptor(pDropEvent->mimeData()).empty() && m_ctrl.HitTestPoint(pJoystick, axis, pDropEvent->pos()))
		{
			pDropEvent->setDropAction(Qt::LinkAction);
			pDropEvent->accept();
		}
		else
		{
			pDropEvent->ignore();
		}
		return true;
	}

	if (pEvent->type() == QEvent::Drop)
	{
		auto* pDropEvent = static_cast<QDropEvent*>(pEvent);
		if (HandleChannelDrop(pDropEvent->pos(), GetChannelDescriptor(pDropEvent->mimeData())))
		{
			pDropEvent->setDropAction(Qt::LinkAction);
			pDropEvent->accept();
		}
		else
		{
			pDropEvent->ignore();
		}
		return true;
	}

	return QWidget::eventFilter(pWatched, pEvent);
}

bool CFacialJoystickDialog::HandleChannelDrop(const QPoint& point, const string& channelDescriptor)
{
	if (!m_pContext || channelDescriptor.empty())
		return false;

	IJoystick* pJoystick = nullptr;
	IJoystick::ChannelType axis = IJoystick::ChannelTypeHorizontal;
	if (!m_ctrl.HitTestPoint(pJoystick, axis, point))
		return false;

	IFacialAnimChannel* pChannel = m_pContext->GetChannelFromDescriptor(channelDescriptor);
	if (pChannel && !pChannel->IsGroup())
	{
		ISystem* pSystem = GetISystem();
		ICharacterManager* pCharacterManager = pSystem ? pSystem->GetIAnimationSystem() : nullptr;
		IFacialAnimation* pFacialAnimationSystem = pCharacterManager ? pCharacterManager->GetIFacialAnimation() : nullptr;
		IJoystickChannel* pJoystickChannel = pFacialAnimationSystem ? pFacialAnimationSystem->CreateJoystickChannel(pChannel) : nullptr;
		m_ctrl.OnSetJoystickChannel(pJoystick, axis, pJoystickChannel);
	}

	return true;
}

void CFacialJoystickDialog::OnFacialEdEvent(EFacialEdEvent event, IFacialEffector* pEffector, int nChannelCount, IFacialAnimChannel** ppChannels)
{
	switch (event)
	{
	case EFD_EVENT_SEQUENCE_TIME:
		m_ctrl.UpdatePreview();
		break;

	case EFD_EVENT_CHANGE_RELOAD:
	case EFD_EVENT_JOYSTICK_SET_CHANGED:
		{
			if (m_pContext)
				m_pContext->BindJoysticks();
			RefreshControlJoystickSet();
		}
		break;

	case EFD_EVENT_SEQUENCE_UNDO:
	case EFD_EVENT_SEQUENCE_CHANGE:
		if (m_pContext)
		{
			m_pContext->BindJoysticks();
			m_ctrl.UpdatePreview();
		}
		break;

	case EFD_EVENT_SPLINE_CHANGE:
	case EFD_EVENT_SPLINE_CHANGE_CURRENT:
		if (!m_bIgnoreSplineChangeEvents)
			m_ctrl.Redraw();
		break;
	}
}

void CFacialJoystickDialog::SetContext(CFacialEdContext* pContext)
{
	assert(pContext);
	m_pContext = pContext;
	if (!m_pContext)
		return;

	m_pContext->RegisterListener(this);

	ISystem* pSystem = GetISystem();
	ICharacterManager* pCharacterManager = pSystem ? pSystem->GetIAnimationSystem() : 0;
	IFacialAnimation* pFacialAnimationSystem = pCharacterManager ? pCharacterManager->GetIFacialAnimation() : 0;
	IJoystickContext* pJoystickContext = pFacialAnimationSystem ? pFacialAnimationSystem->GetJoystickContext() : 0;

	if (pJoystickContext)
		m_ctrl.SetJoystickContext(pJoystickContext);

	RefreshControlJoystickSet();
}

void CFacialJoystickDialog::OnFreezeLayout()
{
	m_ctrl.SetFreezeLayout(!m_ctrl.GetFreezeLayout());
	UpdateFreezeLayoutStatus();
}

void CFacialJoystickDialog::OnAutoCreateKeyChanged()
{
	m_ctrl.SetAutoCreateKey(!m_ctrl.GetAutoCreateKey());
	UpdateAutoCreateKeyStatus();
}

void CFacialJoystickDialog::OnKeyAll()
{
	m_ctrl.KeyAll();
}

void CFacialJoystickDialog::OnZeroAll()
{
	m_ctrl.ZeroAll();
	if (m_pContext)
		m_pContext->StopPreviewingEffector();
}

void CFacialJoystickDialog::UpdateFreezeLayoutStatus()
{
	if (m_pFreezeLayoutButton)
		m_pFreezeLayoutButton->setChecked(!m_ctrl.GetFreezeLayout());
}

void CFacialJoystickDialog::UpdateAutoCreateKeyStatus()
{
	if (m_pAutoCreateKeyButton)
		m_pAutoCreateKeyButton->setChecked(m_ctrl.GetAutoCreateKey());
}

void CFacialJoystickDialog::OnFreezeLayoutChanged()
{
	UpdateFreezeLayoutStatus();
}

IJoystickChannel* CFacialJoystickDialog::GetPotentialJoystickChannel()
{
	ISystem* pSystem = GetISystem();
	ICharacterManager* pCharacterManager = pSystem ? pSystem->GetIAnimationSystem() : 0;
	IFacialAnimation* pFacialAnimationSystem = pCharacterManager ? pCharacterManager->GetIFacialAnimation() : 0;

	IFacialAnimChannel* pChannel = m_pContext ? m_pContext->pSelectedChannel : 0;

	IJoystickChannel* pJoystickChannel = (pFacialAnimationSystem && pChannel ? pFacialAnimationSystem->CreateJoystickChannel(pChannel) : 0);

	return pJoystickChannel;
}

float CFacialJoystickDialog::GetCurrentEvaluationTime()
{
	return m_pContext ? m_pContext->GetSequenceTime() : 0;
}

float CFacialJoystickDialog::GetMaxEvaluationTime()
{
	IFacialAnimSequence* pSequence = (m_pContext ? m_pContext->GetSequence() : 0);
	float maxTime = (pSequence ? pSequence->GetTimeRange().end : 0.0f);
	return maxTime;
}

void CFacialJoystickDialog::OnSplineChanged()
{
	m_pContext->bSequenceModfied = true;
	m_pContext->SendEvent(EFD_EVENT_SPLINE_CHANGE_CURRENT);
}

void CFacialJoystickDialog::OnJoysticksChanged()
{
	if (m_pContext)
	{
		m_pContext->BindJoysticks();
		m_pContext->bJoysticksModfied = true;
	}
}

void CFacialJoystickDialog::OnAction(JoystickAction action)
{
	EFacialEdEvent event = EFD_EVENT_STOP_EDITTING_JOYSTICKS;
	switch (action)
	{
	case JOYSTICK_ACTION_START:
		event = EFD_EVENT_START_EDITTING_JOYSTICKS;
		break;
	case JOYSTICK_ACTION_END:
		event = EFD_EVENT_STOP_EDITTING_JOYSTICKS;
		break;
	}
	if (m_pContext)
		m_pContext->SendEvent(event);
}

void CFacialJoystickDialog::ReadDisplayedSnapMargin()
{
	if (m_displayedSnapMargin < 0 || m_displayedSnapMargin >= int(m_snapMargins.size()))
		return;
	m_ctrl.SetSnapMargin(m_snapMargins[m_displayedSnapMargin]);
}

void CFacialJoystickDialog::Update()
{
	m_ctrl.Update();
}

void CFacialJoystickDialog::OnBeginDraggingJoystickKnob(IJoystick* pJoystick)
{
	IFacialAnimChannel* channels[2];
	int numChannels = 0;
	for (IJoystick::ChannelType axis = IJoystick::ChannelType(0); axis < 2; axis = IJoystick::ChannelType(axis + 1))
	{
		IJoystickChannel* pChannel = (pJoystick ? pJoystick->GetChannel(axis) : 0);
		IFacialAnimChannel* pFacialChannel = (pChannel ? (IFacialAnimChannel*)pChannel->GetTarget() : 0);
		if (pFacialChannel)
			channels[numChannels++] = pFacialChannel;
	}

	if (m_pContext)
	{
		m_pContext->StopPreviewingEffector();
		m_pContext->SendEvent(EFD_EVENT_START_CHANGING_SPLINES, 0, numChannels, channels);
	}
}

void CFacialJoystickDialog::OnJoystickSelected(IJoystick* pJoystick, bool exclusive)
{
	IFacialAnimChannel* channels[2];
	int numChannels = 0;
	for (IJoystick::ChannelType axis = IJoystick::ChannelType(0); axis < 2; axis = IJoystick::ChannelType(axis + 1))
	{
		IJoystickChannel* pChannel = (pJoystick ? pJoystick->GetChannel(axis) : 0);
		IFacialAnimChannel* pFacialChannel = (pChannel ? (IFacialAnimChannel*)pChannel->GetTarget() : 0);
		if (pFacialChannel)
			channels[numChannels++] = pFacialChannel;
	}

	if (m_pContext)
	{
		m_pContext->StopPreviewingEffector();
		m_pContext->SendEvent(EFD_SPLINES_NEED_ACTIVATING, 0, numChannels, channels);
	}
}

bool CFacialJoystickDialog::GetPlaying() const
{
	return (m_pContext ? m_pContext->IsPlayingSequence() : 0);
}

void CFacialJoystickDialog::SetPlaying(bool playing)
{
	if (m_pContext && m_pContext->IsPlayingSequence() != playing)
		m_pContext->PlaySequence(playing);
}

void CFacialJoystickDialog::OnEditorNotifyEvent(EEditorNotifyEvent event)
{
	switch (event)
	{
	case eNotify_OnIdleUpdate:
		Update();
		break;
	}
}

void CFacialJoystickDialog::RefreshControlJoystickSet()
{
	IJoystickSet* pJoystickSet = (m_pContext ? m_pContext->GetJoystickSet() : 0);
	m_ctrl.SetJoystickSet(pJoystickSet);
}

void CFacialJoystickDialog::wheelEvent(QWheelEvent* pEvent)
{
	const CFacialEdContext::MoveToKeyDirection direction = pEvent->angleDelta().y() < 0
		? CFacialEdContext::MoveToKeyDirectionBackward
		: CFacialEdContext::MoveToKeyDirectionForward;
	if (m_pContext)
		m_pContext->MoveToFrame(direction);
	pEvent->accept();
}
