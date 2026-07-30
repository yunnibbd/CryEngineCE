// Copyright 2005-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include <CryAnimation/ICryAnimation.h>
#include <CryAnimation/IAttachment.h>
#include "EffectorInfoWnd.h"
#include <CrySystem/ITimer.h>
#include "Resource.h"
#include "Dialogs/QNumericBoxDialog.h"
#include "../../EditorQt/QT/Widgets/QVarBlockPropertyTree.h"
#include "../EditorCommon/CurveEditor.h"

#include <CryIcon.h>
#include <QAction>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QScrollArea>
#include <QSettings>
#include <QSlider>
#include <QStackedWidget>
#include <QToolBar>
#include <QToolButton>
#include <QVBoxLayout>

#define SLIDER_SCALE                  100

//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////
class CFacialAttachmentEffectorUI
{
public:
	_smart_ptr<CVarBlock>       m_pVarBlock;
	IFacialEffector*            m_pEffector;
	CFacialEdContext*           m_pContext;
	QVarBlockPropertyTree*      m_pProperties;

	CSmartVariableEnum<string>  mv_attachment;
	CSmartVariable<Vec3>        mv_posOffset;
	CSmartVariable<Vec3>        mv_rotOffset;

	CFacialAttachmentEffectorUI()
		: m_pEffector{nullptr}
		, m_pContext{nullptr}
		, m_pProperties{nullptr}
	{
	}

	virtual ~CFacialAttachmentEffectorUI()
	{
		if (m_pProperties)
			m_pProperties->SetUpdateCallback({});
	}
	void Attach(CFacialEdContext* pContext, QVarBlockPropertyTree* pProperties, IFacialEffector* pEffector)
	{
		m_pContext = pContext;
		m_pEffector = pEffector;
		m_pProperties = pProperties;

		m_pVarBlock = new CVarBlock;

		m_pVarBlock->AddVariable(mv_attachment, "Attachment/Bone");
		m_pVarBlock->AddVariable(mv_posOffset, "Position Offset");
		m_pVarBlock->AddVariable(mv_rotOffset, "Rotation Angle");
		mv_rotOffset->SetLimits(-360, 360);

		mv_attachment = m_pEffector->GetParamString(EFE_PARAM_BONE_NAME);
		mv_posOffset = m_pEffector->GetParamVec3(EFE_PARAM_BONE_POS_AXIS);
		mv_rotOffset = RAD2DEG(m_pEffector->GetParamVec3(EFE_PARAM_BONE_ROT_AXIS));

		UpdateVars();

		pProperties->Clear();
		pProperties->SetRootName(QString::fromLocal8Bit(pEffector->GetName()));
		pProperties->SetUpdateCallback([this](IVariable* pVariable) { OnVarChange(pVariable); });
		pProperties->SetVarBlock(m_pVarBlock);
		pProperties->expandAll();
	}
	void OnVarChange(IVariable* pVar)
	{
		if (m_pEffector && m_pContext->pSelectedEffector == m_pEffector)
		{
			const string& sParamName = mv_attachment;
			Vec3 vRot = mv_rotOffset;
			vRot = DEG2RAD(vRot);
			m_pEffector->SetParamString(EFE_PARAM_BONE_NAME, sParamName.c_str());
			m_pEffector->SetParamVec3(EFE_PARAM_BONE_POS_AXIS, mv_posOffset);
			m_pEffector->SetParamVec3(EFE_PARAM_BONE_ROT_AXIS, vRot);
			m_pContext->SetModified(m_pEffector);
		}
	}
	virtual void UpdateVars()
	{
		// Fill attachments combo with character attachments.
		if (m_pContext && m_pContext->pCharacter)
		{
			int nAttachments = m_pContext->pCharacter->GetIAttachmentManager()->GetAttachmentCount();
			for (int i = 0; i < nAttachments; i++)
			{
				IAttachment* pAttachment = m_pContext->pCharacter->GetIAttachmentManager()->GetInterfaceByIndex(i);
				if (pAttachment)
				{
					mv_attachment.AddEnumItem(pAttachment->GetName(), pAttachment->GetName());
				}
			}
		}
	}
};

//////////////////////////////////////////////////////////////////////////
class CFacialBoneEffectorUI : public CFacialAttachmentEffectorUI
{
public:
	virtual void UpdateVars()
	{
		// Fill attachments combo with character attachments.

		if (m_pContext && m_pContext->pCharacter)
		{
			IDefaultSkeleton& rIDefaultSkeleton = m_pContext->pCharacter->GetIDefaultSkeleton();
			int nBones = rIDefaultSkeleton.GetJointCount();
			for (int i = 0; i < nBones; i++)
			{
				const char* sBoneName = rIDefaultSkeleton.GetJointNameByID(i);
				mv_attachment.AddEnumItem(sBoneName, sBoneName);
			}
		}
	}
};

//////////////////////////////////////////////////////////////////////////
CEffectorInfoWnd::CEffectorInfoWnd(QWidget* pParent)
	: QWidget(pParent)
	, m_pToolBar(new QToolBar(this))
	, m_pCurrentPosition(new QLabel(QStringLiteral("0.00"), this))
	, m_pPlayAction(nullptr)
	, m_pPlayFromZeroAction(nullptr)
	, m_pWeightSlider(new QSlider(Qt::Horizontal, this))
	, m_pBalanceSlider(new QSlider(Qt::Horizontal, this))
	, m_pControllersScrollArea(new QScrollArea(this))
	, m_pControllersWidget(new QWidget(m_pControllersScrollArea))
	, m_pControllersLayout(new QVBoxLayout(m_pControllersWidget))
	, m_pContentStack(new QStackedWidget(this))
	, m_bAnimation(false)
	, m_bPlayFrom0(false)
	, m_bIgnoreScroll(false)
	, m_fCurrWeight(1.0f)
	, m_fCurrBalance(0.0f)
	, m_nSplineHeight(80)
	, m_pContext(nullptr)
	, m_pProperties(new QVarBlockPropertyTree(this))
	, m_pAttachEffectorUI(nullptr)
{
	setAttribute(Qt::WA_NativeWindow);

	QSettings settings;
	m_nSplineHeight = settings.value(QStringLiteral("Dialogs/FaceEd/SplineHeight"), m_nSplineHeight).toInt();

	m_pToolBar->setMovable(false);
	m_pPlayAction = m_pToolBar->addAction(CryIcon("icons:common/animation_play.ico"), tr("Play"));
	m_pPlayAction->setCheckable(true);
	connect(m_pPlayAction, &QAction::toggled, this, [this](bool checked)
	{
		m_bAnimation = checked;
		m_fCurrWeight = 0.0f;
	});
	m_pPlayFromZeroAction = m_pToolBar->addAction(CryIcon("icons:Trackview/Rewind_Backward_End.ico"), tr("From 0"));
	m_pPlayFromZeroAction->setCheckable(true);
	connect(m_pPlayFromZeroAction, &QAction::toggled, this, [this](bool checked) { m_bPlayFrom0 = checked; });
	m_pToolBar->addSeparator();
	connect(m_pToolBar->addAction(QStringLiteral("-1")), &QAction::triggered, this, [this]() { SetWeight(-1.0f, m_fCurrBalance); });
	connect(m_pToolBar->addAction(QStringLiteral("0")), &QAction::triggered, this, [this]() { SetWeight(0.0f, m_fCurrBalance); });
	connect(m_pToolBar->addAction(QStringLiteral("+1")), &QAction::triggered, this, [this]() { SetWeight(1.0f, m_fCurrBalance); });
	m_pToolBar->addSeparator();
	m_pCurrentPosition->setMinimumWidth(48);
	m_pCurrentPosition->setAlignment(Qt::AlignCenter);
	m_pToolBar->addWidget(m_pCurrentPosition);

	m_pWeightSlider->setRange(-SLIDER_SCALE, SLIDER_SCALE);
	m_pWeightSlider->setSingleStep(1);
	m_pWeightSlider->setPageStep(10);
	m_pWeightSlider->setValue(SLIDER_SCALE);
	connect(m_pWeightSlider, &QSlider::valueChanged, this, [this](int value)
	{
		if (m_bIgnoreScroll)
			return;
		SetWeight(static_cast<float>(value) / SLIDER_SCALE, m_fCurrBalance);
		if (m_pContext)
			m_pContext->SendEvent(EFD_EVENT_REDRAW_PREVIEW);
	});

	m_pBalanceSlider->setRange(-SLIDER_SCALE, SLIDER_SCALE);
	m_pBalanceSlider->setSingleStep(1);
	m_pBalanceSlider->setPageStep(10);
	m_pBalanceSlider->hide();
	connect(m_pBalanceSlider, &QSlider::valueChanged, this, [this](int value)
	{
		if (m_bIgnoreScroll)
			return;
		SetWeight(m_fCurrWeight, static_cast<float>(value) / SLIDER_SCALE);
		if (m_pContext)
			m_pContext->SendEvent(EFD_EVENT_REDRAW_PREVIEW);
	});

	auto* pRangeLayout = new QHBoxLayout;
	pRangeLayout->setContentsMargins(10, 0, 10, 0);
	pRangeLayout->addWidget(new QLabel(QStringLiteral("-1"), this));
	pRangeLayout->addStretch();
	pRangeLayout->addWidget(new QLabel(QStringLiteral("0"), this));
	pRangeLayout->addStretch();
	pRangeLayout->addWidget(new QLabel(QStringLiteral("+1"), this));

	m_pControllersLayout->setContentsMargins(0, 0, 0, 0);
	m_pControllersLayout->setSpacing(0);
	m_pControllersScrollArea->setWidgetResizable(true);
	m_pControllersScrollArea->setFrameShape(QFrame::NoFrame);
	m_pControllersScrollArea->setWidget(m_pControllersWidget);
	m_pContentStack->addWidget(m_pControllersScrollArea);
	m_pContentStack->addWidget(m_pProperties);
	m_pContentStack->setCurrentWidget(m_pControllersScrollArea);

	auto* pLayout = new QVBoxLayout(this);
	pLayout->setContentsMargins(0, 0, 0, 0);
	pLayout->setSpacing(0);
	pLayout->addWidget(m_pToolBar);
	pLayout->addWidget(m_pWeightSlider);
	pLayout->addLayout(pRangeLayout);
	pLayout->addWidget(m_pBalanceSlider);
	pLayout->addWidget(m_pContentStack, 1);

	GetIEditor()->RegisterNotifyListener(this);
	ReloadCtrls();
}

//////////////////////////////////////////////////////////////////////////
CEffectorInfoWnd::~CEffectorInfoWnd()
{
	QSettings settings;
	settings.setValue(QStringLiteral("Dialogs/FaceEd/SplineHeight"), m_nSplineHeight);

	GetIEditor()->UnregisterNotifyListener(this);
	ClearCtrls();
	delete m_pAttachEffectorUI;
}

//////////////////////////////////////////////////////////////////////////
void CEffectorInfoWnd::SetContext(CFacialEdContext* pContext)
{
	if (m_pContext == pContext)
		return;
	m_pContext = pContext;
	if (pContext)
		pContext->RegisterListener(this);

	ReloadCtrls();
}

//////////////////////////////////////////////////////////////////////////
void CEffectorInfoWnd::ClearCtrls()
{
	m_controllers.clear();

	while (QLayoutItem* pItem = m_pControllersLayout->takeAt(0))
	{
		delete pItem->widget();
		delete pItem;
	}
}

//////////////////////////////////////////////////////////////////////////
inline bool SortSubEfectorsByName(IFacialEffCtrl* p1, IFacialEffCtrl* p2)
{
	return stricmp(p1->GetEffector()->GetName(), p2->GetEffector()->GetName()) < 0;
}

//////////////////////////////////////////////////////////////////////////
void CEffectorInfoWnd::ReloadCtrls()
{
	ClearCtrls();

	if (!m_pContext || !m_pContext->pSelectedEffector)
		return;

	SetWeight(1.0f);

	IFacialEffector* pEffector = m_pContext->pSelectedEffector;

	std::vector<IFacialEffCtrl*> sortedSubEffectors;
	int nNum = pEffector->GetSubEffectorCount();
	sortedSubEffectors.resize(nNum);
	for (int i = 0; i < nNum; i++)
	{
		sortedSubEffectors[i] = pEffector->GetSubEffCtrl(i);
	}
	std::sort(sortedSubEffectors.begin(), sortedSubEffectors.end(), SortSubEfectorsByName);

	for (int i = 0; i < (int)sortedSubEffectors.size(); i++)
	{
		IFacialEffCtrl* pCtrl = sortedSubEffectors[i];

		auto* pContainer = new QWidget(m_pControllersWidget);
		auto* pContainerLayout = new QVBoxLayout(pContainer);
		pContainerLayout->setContentsMargins(0, 0, 0, 0);
		pContainerLayout->setSpacing(0);
		auto* pHeader = new QToolButton(pContainer);
		pHeader->setText(QString::fromLocal8Bit(pCtrl->GetEffector()->GetName()));
		pHeader->setCheckable(true);
		pHeader->setChecked(false);
		pHeader->setArrowType(Qt::RightArrow);
		pHeader->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
		pHeader->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
		auto* pCurveEditor = new CCurveEditor(pContainer);
		pCurveEditor->setFixedHeight(m_nSplineHeight);
		pCurveEditor->hide();
		pContainerLayout->addWidget(pHeader);
		pContainerLayout->addWidget(pCurveEditor);
		m_pControllersLayout->addWidget(pContainer);
		connect(pHeader, &QToolButton::toggled, pContainer, [pHeader, pCurveEditor](bool expanded)
		{
			pHeader->setArrowType(expanded ? Qt::DownArrow : Qt::RightArrow);
			pCurveEditor->setVisible(expanded);
		});

		auto* pContent = new SCurveEditorContent;
		pContent->setParent(pCurveEditor);
		pContent->m_curves.emplace_back();
		pContent->m_curves.back().FromSpline(*pCtrl->GetSpline());
		pCurveEditor->SetContent(pContent);
		pCurveEditor->SetTimeRange(SAnimTime(-1.0f), SAnimTime(1.0f));
		pCurveEditor->SetValueRange(-1.0f, 1.0f);
		pCurveEditor->ZoomToTimeRange(-1.0f, 1.0f);
		pCurveEditor->ZoomToValueRange(-1.0f, 1.0f);
		pCurveEditor->setContextMenuPolicy(Qt::CustomContextMenu);
		connect(pCurveEditor, &QWidget::customContextMenuRequested, this, [this, pCurveEditor](const QPoint&)
		{
			OnSplineRClick(pCurveEditor);
		});
		connect(pCurveEditor, &CCurveEditor::SignalContentAboutToBeChanged, this, &CEffectorInfoWnd::OnBeforeSplineChange);
		connect(pCurveEditor, &CCurveEditor::SignalContentChanged, this, [this, pCurveEditor]()
		{
			OnSplineChange(pCurveEditor);
		});

		m_controllers.push_back({ pCtrl, pCurveEditor, pContainer });
	}
	m_pControllersLayout->addStretch();
}

//////////////////////////////////////////////////////////////////////////
void CEffectorInfoWnd::OnSplineRClick(CCurveEditor* pCurveEditor)
{
	auto it = std::find_if(m_controllers.begin(), m_controllers.end(), [pCurveEditor](const ControllerInfo& controller)
	{
		return controller.pCurveEditor == pCurveEditor;
	});
	if (it == m_controllers.end())
		return;

	IFacialEffCtrl* pCtrl = it->pCtrl;
	QMenu menu(this);
	QAction* pLinear = menu.addAction(tr("Linear"));
	pLinear->setCheckable(true);
	pLinear->setChecked(pCtrl->GetType() == IFacialEffCtrl::CTRL_LINEAR);
	QAction* pSpline = menu.addAction(tr("Spline"));
	pSpline->setCheckable(true);
	pSpline->setChecked(pCtrl->GetType() == IFacialEffCtrl::CTRL_SPLINE);
	menu.addSeparator();
	QAction* pWeight = menu.addAction(tr("Change Weight"));
	pWeight->setEnabled(pCtrl->GetType() == IFacialEffCtrl::CTRL_LINEAR);
	menu.addSeparator();
	QAction* pHeight = menu.addAction(tr("Adjust Control Height..."));

	QAction* pSelected = menu.exec(QCursor::pos());
	if (pSelected == pLinear)
		pCtrl->SetType(IFacialEffCtrl::CTRL_LINEAR);
	else if (pSelected == pSpline)
		pCtrl->SetType(IFacialEffCtrl::CTRL_SPLINE);
	else if (pSelected == pWeight)
	{
		QNumericBoxDialog dlg(tr("Change Weight"), pCtrl->GetConstantWeight(), this);
		if (dlg.exec() == QDialog::Accepted)
			pCtrl->SetConstantWeight(clamp_tpl(dlg.GetValue(), -1.0f, 1.0f));
	}
	else if (pSelected == pHeight)
	{
		QNumericBoxDialog dlg(tr("Change Control Height"), m_nSplineHeight, this);
		dlg.RestrictToInt();
		if (dlg.exec() == QDialog::Accepted)
		{
			m_nSplineHeight = clamp_tpl(static_cast<int>(dlg.GetValue()), 10, 1000);
			QSettings settings;
			settings.setValue(QStringLiteral("Dialogs/FaceEd/SplineHeight"), m_nSplineHeight);
			ReloadCtrls();
			return;
		}
	}
	pCurveEditor->update();
}

//////////////////////////////////////////////////////////////////////////
void CEffectorInfoWnd::OnBeforeSplineChange()
{
	if (m_pContext)
		m_pContext->StoreLibraryUndo();
}

//////////////////////////////////////////////////////////////////////////
void CEffectorInfoWnd::OnSplineChange(CCurveEditor* pCurveEditor)
{
	if (!m_pContext || !m_pContext->pSelectedEffector)
		return;

	for (const ControllerInfo& controller : m_controllers)
	{
		if (controller.pCurveEditor == pCurveEditor)
		{
			const SCurveEditorContent* pContent = pCurveEditor->Content();
			if (pContent && !pContent->m_curves.empty())
				controller.pCtrl->GetSpline()->FromSpline(pContent->m_curves.front());
			m_pContext->SetModified(m_pContext->pSelectedEffector);
			break;
		}
	}
}

//////////////////////////////////////////////////////////////////////////
void CEffectorInfoWnd::SetWeight(float fWeight, float fBalance)
{
	m_fCurrWeight = fWeight;
	m_fCurrBalance = fBalance;

	m_bIgnoreScroll = true;

	if (m_pWeightSlider)
		m_pWeightSlider->setValue(qRound(m_fCurrWeight * SLIDER_SCALE));
	if (m_pBalanceSlider)
		m_pBalanceSlider->setValue(qRound(m_fCurrBalance * SLIDER_SCALE));

	m_bIgnoreScroll = false;

	if (m_pContext && m_pContext->pInstance && m_pContext->pSelectedEffector)
		m_pContext->pInstance->PreviewEffector(m_pContext->pSelectedEffector, fWeight, fBalance);

	for (int i = 0; i < (int)m_controllers.size(); i++)
	{
		m_controllers[i].pCurveEditor->SetTime(SAnimTime(fWeight));
	}

	m_pCurrentPosition->setText(QString::number(m_fCurrWeight, 'f', 2));

	if (m_pContext)
		m_pContext->SetPreviewWeight(fWeight);
}

//////////////////////////////////////////////////////////////////////////
void CEffectorInfoWnd::OnSelectEffector(IFacialEffector* pEffector)
{
	if (pEffector)
	{
		switch (pEffector->GetType())
		{
		case EFE_TYPE_EXPRESSION:
			ReloadCtrls();
			m_pContentStack->setCurrentWidget(m_pControllersScrollArea);
			m_pProperties->Clear();
			break;
		case EFE_TYPE_ATTACHMENT:
			ClearCtrls();
			m_pContentStack->setCurrentWidget(m_pProperties);
			delete m_pAttachEffectorUI;
			m_pAttachEffectorUI = new CFacialAttachmentEffectorUI;
			m_pAttachEffectorUI->Attach(m_pContext, m_pProperties, pEffector);
			break;
		case EFE_TYPE_BONE:
			ClearCtrls();
			m_pContentStack->setCurrentWidget(m_pProperties);
			delete m_pAttachEffectorUI;
			m_pAttachEffectorUI = new CFacialBoneEffectorUI;
			m_pAttachEffectorUI->Attach(m_pContext, m_pProperties, pEffector);
			break;
		default:
			ClearCtrls();
			break;
		}
	}
}

//////////////////////////////////////////////////////////////////////////
void CEffectorInfoWnd::OnFacialEdEvent(EFacialEdEvent event, IFacialEffector* pEffector, int nChannelCount, IFacialAnimChannel** ppChannels)
{
	switch (event)
	{
	case EFD_EVENT_LIBRARY_CHANGE:
	case EFD_EVENT_LIBRARY_UNDO:
		{
			ClearCtrls();
		}
		break;
	case EFD_EVENT_SELECT_EFFECTOR:
		{
			OnSelectEffector(pEffector);
		}
		break;
	case EFD_EVENT_CHANGE:
		break;
	}
}

//////////////////////////////////////////////////////////////////////////
void CEffectorInfoWnd::OnEditorNotifyEvent(EEditorNotifyEvent event)
{
	if (m_bAnimation)
	{
		if (event == eNotify_OnIdleUpdate)
		{
			float dt = gEnv->pTimer->GetFrameTime();
			float fWeight = m_fCurrWeight + dt;
			if (fWeight > 1)
				fWeight = -1;
			if (fWeight < -1)
				fWeight = 1;
			if (m_bPlayFrom0 && fWeight < 0)
				fWeight = 0;
			SetWeight(fWeight, m_fCurrBalance);
		}
	}
}
