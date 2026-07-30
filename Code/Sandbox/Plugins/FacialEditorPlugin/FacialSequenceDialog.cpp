// Copyright 2005-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include <CryAnimation/ICryAnimation.h>
#include "FacialSequenceDialog.h"
#include "Dialogs/QStringDialog.h"
#include "MultiLineStringDlg.h"
#include "PhonemeAnalyzer.h"
#include <CrySandbox/ScopedVariableSetter.h>
#include "Controls/QuestionDialog.h"
#include <CryCore/Containers/VectorSet.h>
#include "PathUtils.h"
#include "IUndoManager.h"
#include "Resource.h"
#include <Controls/EditorDialog.h>
#include <CryIcon.h>
#include <QAction>
#include <QApplication>
#include <QCheckBox>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QDrag>
#include <QDragEnterEvent>
#include <QDragMoveEvent>
#include <QDropEvent>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMimeData>
#include <QSplitter>
#include <QStyle>
#include <QToolBar>
#include <QTreeWidgetItemIterator>
#include <QVBoxLayout>
#include <QWheelEvent>

#define ITEM_COLOR_DISABLED     RGB(160, 160, 160)
#define ITEM_COLOR_MORPH_TARGET RGB(0, 0, 160)

//////////////////////////////////////////////////////////////////////////
string CreateIDForChannel(IFacialAnimChannel* pChannel)
{
	string id;
	id.reserve(1000);
	for (IFacialAnimChannel* pAncestor = pChannel; pAncestor; pAncestor = pAncestor->GetParent())
	{
		id += pAncestor->GetName();
		id += "*(";
	}
	return id;
}

namespace
{
	const char* const kSequenceChannelMimeType = "application/x-cryengine-facial-channel-descriptor";
	const char* const kSequenceLegacyChannelMimeType = "application/x-qt-windows-mime;value=\"FacialEditorChannel\"";
	const char* const kSequenceExpressionMimeType = "application/x-cryengine-facial-expression-name";
	const char* const kSequenceLegacyExpressionMimeType = "application/x-qt-windows-mime;value=\"FacialEditorExpression\"";

	string GetMimeString(const QMimeData* pMimeData, const char* mimeType, const char* legacyMimeType)
	{
		if (!pMimeData)
			return string();
		QByteArray data;
		if (pMimeData->hasFormat(mimeType))
			data = pMimeData->data(mimeType);
		else if (pMimeData->hasFormat(legacyMimeType))
			data = pMimeData->data(legacyMimeType);
		return data.isEmpty() ? string() : string(data.constData());
	}

	template<typename Handler>
	void ForEachChannelRecursive(CFacialChannelTreeCtrl& tree, QTreeWidgetItem* pItem, const Handler& handler)
	{
		if (IFacialAnimChannel* pChannel = tree.GetItemChannel(pItem))
			handler(pChannel);
		for (int childIndex = 0; pItem && childIndex < pItem->childCount(); ++childIndex)
			ForEachChannelRecursive(tree, pItem->child(childIndex), handler);
	}

	template<typename Handler>
	void ForEachSelectedChannelRecursive(CFacialChannelTreeCtrl& tree, const Handler& handler)
	{
		for (QTreeWidgetItem* pItem : tree.selectedItems())
			ForEachChannelRecursive(tree, pItem, handler);
	}
}

//////////////////////////////////////////////////////////////////////////
CFacialChannelTreeCtrl::CFacialChannelTreeCtrl(QWidget* pParent)
	: QTreeWidget(pParent)
	, m_pContext(nullptr)
{
	setHeaderHidden(true);
	setSelectionMode(QAbstractItemView::ExtendedSelection);
	setDragEnabled(true);
	setAcceptDrops(true);
	setDragDropMode(QAbstractItemView::DragDrop);
	setDropIndicatorShown(true);
	setContextMenuPolicy(Qt::CustomContextMenu);
}

//////////////////////////////////////////////////////////////////////////
void CFacialChannelTreeCtrl::SetContext(CFacialEdContext* pContext)
{
	m_pContext = pContext;
	Reload();
};

//////////////////////////////////////////////////////////////////////////
void CFacialChannelTreeCtrl::Reload()
{
	VectorSet<string> selectedChannelIDs;
	selectedChannelIDs.SwapElementsWithVector(m_selectedChannelIDs);

	setUpdatesEnabled(false);
	clear();
	m_itemsMap.clear();

	if (!m_pContext || !m_pContext->pLibrary)
	{
		setUpdatesEnabled(true);
		return;
	}

	IFacialAnimSequence* pSequence = m_pContext->GetSequence();
	if (pSequence)
	{
		auto* pRoot = new QTreeWidgetItem(this, QStringList(QStringLiteral("Root")));
		pRoot->setIcon(0, style()->standardIcon(QStyle::SP_DirIcon));

		int i;
		std::vector<IFacialAnimChannel*> channels;
		channels.resize(pSequence->GetChannelCount());
		for (i = 0; i < pSequence->GetChannelCount(); i++)
			channels[i] = pSequence->GetChannel(i);

		while (!channels.empty())
		{
			IFacialAnimChannel* pChannel = channels.back();

			QTreeWidgetItem* pParent = pRoot;
			if (pChannel->GetParent())
			{
				pParent = stl::find_in_map(m_itemsMap, pChannel->GetParent(), pRoot);
				if (pParent == pRoot) // Parent was not yet added, skip turn.
				{
					channels.pop_back();
					channels.insert(channels.begin(), pChannel);
					continue;
				}
			}

			auto* pItem = new QTreeWidgetItem(pParent, QStringList(QString::fromUtf8(pChannel->GetName())));
			pItem->setIcon(0, style()->standardIcon(pChannel->IsGroup() ? QStyle::SP_DirIcon : QStyle::SP_FileIcon));
			pItem->setData(0, Qt::UserRole, static_cast<qulonglong>(reinterpret_cast<quintptr>(pChannel)));

			m_itemsMap[pChannel] = pItem;

			if (pChannel->GetFlags() & IFacialAnimChannel::FLAG_UI_EXTENDED)
				pItem->setExpanded(true);

			if (selectedChannelIDs.find(CreateIDForChannel(pChannel)) != selectedChannelIDs.end())
				pItem->setSelected(true);
			channels.pop_back();

			pParent->sortChildren(0, Qt::AscendingOrder);
		}

		pRoot->setExpanded(true);
		if (selectedChannelIDs.find("") != selectedChannelIDs.end())
			pRoot->setSelected(true);
	}

	setUpdatesEnabled(true);
}

//////////////////////////////////////////////////////////////////////////
void CFacialChannelTreeCtrl::SelectChannel(IFacialAnimChannel* pChannel, bool bExclusive)
{
	if (bExclusive)
		clearSelection();
	QTreeWidgetItem* pItem = stl::find_in_map(m_itemsMap, pChannel, nullptr);
	if (pItem && (bExclusive || currentItem() != pItem))
	{
		pItem->setSelected(true);
		setCurrentItem(pItem);
	}
}

//////////////////////////////////////////////////////////////////////////
IFacialAnimChannel* CFacialChannelTreeCtrl::GetSelectedChannel()
{
	return GetItemChannel(currentItem());
}

IFacialAnimChannel* CFacialChannelTreeCtrl::GetItemChannel(const QTreeWidgetItem* pItem) const
{
	return pItem ? reinterpret_cast<IFacialAnimChannel*>(static_cast<quintptr>(pItem->data(0, Qt::UserRole).toULongLong())) : nullptr;
}

void CFacialChannelTreeCtrl::startDrag(Qt::DropActions)
{
	IFacialAnimChannel* pChannel = GetSelectedChannel();
	if (!m_pContext || !pChannel)
		return;

	QByteArray descriptor(m_pContext->GetDescriptorForChannel(pChannel).c_str());
	auto* pMimeData = new QMimeData();
	pMimeData->setData(kSequenceChannelMimeType, descriptor);
	descriptor.append('\0');
	pMimeData->setData(kSequenceLegacyChannelMimeType, descriptor);
	auto* pDrag = new QDrag(this);
	pDrag->setMimeData(pMimeData);
	pDrag->exec(Qt::MoveAction | Qt::LinkAction, Qt::MoveAction);
}

void CFacialChannelTreeCtrl::dragEnterEvent(QDragEnterEvent* pEvent)
{
	const string channel = GetMimeString(pEvent->mimeData(), kSequenceChannelMimeType, kSequenceLegacyChannelMimeType);
	const string expression = GetMimeString(pEvent->mimeData(), kSequenceExpressionMimeType, kSequenceLegacyExpressionMimeType);
	if (!channel.empty() || !expression.empty())
	{
		pEvent->setDropAction(channel.empty() ? Qt::CopyAction : Qt::MoveAction);
		pEvent->accept();
	}
	else
		pEvent->ignore();
}

void CFacialChannelTreeCtrl::dragMoveEvent(QDragMoveEvent* pEvent)
{
	const string channel = GetMimeString(pEvent->mimeData(), kSequenceChannelMimeType, kSequenceLegacyChannelMimeType);
	const string expression = GetMimeString(pEvent->mimeData(), kSequenceExpressionMimeType, kSequenceLegacyExpressionMimeType);
	if (!channel.empty() || !expression.empty())
	{
		pEvent->setDropAction(channel.empty() ? Qt::CopyAction : Qt::MoveAction);
		pEvent->accept();
	}
	else
		pEvent->ignore();
}

void CFacialChannelTreeCtrl::dropEvent(QDropEvent* pEvent)
{
	if (!m_pContext)
	{
		pEvent->ignore();
		return;
	}

	QTreeWidgetItem* pItem = itemAt(pEvent->pos());
	if (!pItem)
		pItem = topLevelItem(0);
	IFacialAnimChannel* pParentChannel = GetItemChannel(pItem);
	while (pParentChannel && !pParentChannel->IsGroup())
		pParentChannel = pParentChannel->GetParent();

	const string channel = GetMimeString(pEvent->mimeData(), kSequenceChannelMimeType, kSequenceLegacyChannelMimeType);
	const string expression = GetMimeString(pEvent->mimeData(), kSequenceExpressionMimeType, kSequenceLegacyExpressionMimeType);
	if (channel.empty() && expression.empty())
	{
		pEvent->ignore();
		return;
	}

	m_pContext->HandleDropToSequence(pParentChannel, channel, expression);
	pEvent->setDropAction(channel.empty() ? Qt::CopyAction : Qt::MoveAction);
	pEvent->accept();
}
//////////////////////////////////////////////////////////////////////////

//////////////////////////////////////////////////////////////////////////
// CFacialSequencePropertiesDialog
//////////////////////////////////////////////////////////////////////////
class CFacialSequencePropertiesDialog : public CEditorDialog
{
public:
	CFacialSequencePropertiesDialog(QWidget* pParent = nullptr)
		: CEditorDialog(QStringLiteral("FacialSequenceTiming"), pParent)
		, m_pStartTimeCtrl(new QDoubleSpinBox(this))
		, m_pEndTimeCtrl(new QDoubleSpinBox(this))
		, m_pFromSoundBtn(new QCheckBox(tr("From Sound"), this))
	{
		timeRange.Set(0, 0);
		setWindowTitle(tr("Facial Sequence Timing"));

		for (QDoubleSpinBox* pTimeCtrl : { m_pStartTimeCtrl, m_pEndTimeCtrl })
		{
			pTimeCtrl->setRange(-1e10, 1e10);
			pTimeCtrl->setDecimals(0);
			pTimeCtrl->setSingleStep(1.0);
		}

		auto* pTimeLayout = new QFormLayout;
		pTimeLayout->addRow(tr("Start Time:"), m_pStartTimeCtrl);
		pTimeLayout->addRow(tr("End Time:"), m_pEndTimeCtrl);

		auto* pTimeGroup = new QGroupBox(tr("Start/End Time in Frames"), this);
		auto* pGroupLayout = new QVBoxLayout(pTimeGroup);
		pGroupLayout->addWidget(m_pFromSoundBtn);
		pGroupLayout->addLayout(pTimeLayout);

		auto* pButtons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
		auto* pLayout = new QVBoxLayout(this);
		pLayout->addWidget(pTimeGroup);
		pLayout->addWidget(pButtons);

		connect(m_pFromSoundBtn, &QCheckBox::toggled, m_pStartTimeCtrl, &QWidget::setDisabled);
		connect(m_pFromSoundBtn, &QCheckBox::toggled, m_pEndTimeCtrl, &QWidget::setDisabled);
		connect(pButtons, &QDialogButtonBox::accepted, this, [this]()
		{
			bRangeFromSound = m_pFromSoundBtn->isChecked();
			timeRange.start = m_pStartTimeCtrl->value() / FACIAL_EDITOR_FPS;
			timeRange.end = m_pEndTimeCtrl->value() / FACIAL_EDITOR_FPS;
			accept();
		});
		connect(pButtons, &QDialogButtonBox::rejected, this, &QDialog::reject);
	}

	int DoModal()
	{
		m_pStartTimeCtrl->setValue(timeRange.start * FACIAL_EDITOR_FPS);
		m_pEndTimeCtrl->setValue(timeRange.end * FACIAL_EDITOR_FPS);
		m_pFromSoundBtn->setChecked(bRangeFromSound);
		m_pStartTimeCtrl->setDisabled(bRangeFromSound);
		m_pEndTimeCtrl->setDisabled(bRangeFromSound);
		return exec() == QDialog::Accepted ? IDOK : IDCANCEL;
	}

	bool  bRangeFromSound = false;
	Range timeRange;

private:
	QDoubleSpinBox* m_pStartTimeCtrl;
	QDoubleSpinBox* m_pEndTimeCtrl;
	QCheckBox*      m_pFromSoundBtn;
};
//////////////////////////////////////////////////////////////////////////

//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////
// CFacialSequenceDialog
//////////////////////////////////////////////////////////////////////////
CFacialSequenceDialog::CFacialSequenceDialog(QWidget* pParent)
	: QWidget(pParent)
	, m_pCurrent(nullptr)
	, m_pTimeEdit(nullptr)
	, m_pFrameEdit(nullptr)
	, m_pSpeedEdit(nullptr)
	, m_pPlayAction(nullptr)
	, m_pAnimSkeletonButton(nullptr)
	, m_pAnimCameraButton(nullptr)
	, m_pOverlapSoundsButton(nullptr)
	, m_pControlAmplitudeButton(nullptr)
	, m_pSmoothValueEdit(nullptr)
	, m_pCleanupKeysValueEdit(nullptr)
	, m_pRemoveNoiseValueEdit(nullptr)
	, m_pContext(nullptr)
	, m_bIgnoreSplineChangeEvents(false)
	, m_fSmoothingSigma(0.1f)
	, m_fNoiseThreshold(0.1f)
	, m_fKeyCleanupThreshold(0.1f)
{
	GetIEditor()->RegisterNotifyListener(this);
	BuildUi();
}

//////////////////////////////////////////////////////////////////////////
CFacialSequenceDialog::~CFacialSequenceDialog()
{
	GetIEditor()->UnregisterNotifyListener(this);
	while (m_waveCtrl.GetWaveformCount())
		m_waveCtrl.DeleteWaveform(0);
	m_waveCtrl.DeleteUnusedSounds();
}

//////////////////////////////////////////////////////////////////////////
void CFacialSequenceDialog::Update()
{
	IFacialAnimSequence* pSequence = (m_pContext ? m_pContext->GetSequence() : 0);
	float fTimelineLength = (m_pContext ? m_pContext->GetTimelineLength() : 0);
	float fCurrentTime = (m_pContext ? m_pContext->GetSequenceTime() : 0.0f);
	m_waveCtrl.UpdatePlayback();
	float fSoundTime = (m_waveCtrl ? m_waveCtrl.GetTimeMarker() : fCurrentTime);

	//{
	//	char buffer[1024];
	//	cry_sprintf(buffer, "Getting time = %f\n", m_pContext->GetSequenceTime());
	//	OutputDebugString(buffer);
	//}
	if (m_waveCtrl && pSequence && fSoundTime > fTimelineLength)
	{
		m_waveCtrl.StopPlayback();
		m_waveCtrl.StartPlayback();
		fSoundTime = 0.0f;
	}

	if (m_pContext && fCurrentTime != fSoundTime)
	{
		//CryLogAlways("Update(): fSoundTime = %f", fSoundTime);
		m_pContext->SetSequenceTime(fSoundTime);
	}

}

//////////////////////////////////////////////////////////////////////////
void CFacialSequenceDialog::LoadSequenceSound(const string& filename)
{
	IFacialAnimSequence* pSequence = (m_pContext ? m_pContext->GetSequence() : 0);
	if (m_pContext && pSequence)
	{
		{
			CUndo undo("Load Sound File");
			m_pContext->StoreSequenceUndo();

			int soundEntryIndex = pSequence->GetSoundEntryCount();
			pSequence->InsertSoundEntry(soundEntryIndex);
			pSequence->GetSoundEntry(soundEntryIndex)->SetSoundFile(filename);
			pSequence->GetSoundEntry(soundEntryIndex)->SetStartTime(m_waveCtrl.FindEndOfWaveforms());

			m_pContext->bSequenceModfied = true;
		}

		m_pContext->SendEvent(EFD_EVENT_SOUND_CHANGE, 0);
		bool bRangeFromSound = pSequence->GetFlags() & IFacialAnimSequence::FLAG_RANGE_FROM_SOUND;
		if (bRangeFromSound)
		{
			m_pContext->GetSequence()->SetTimeRange(Range(0, m_waveCtrl.CalculateTimeRange()));
			m_pContext->SendEvent(EFD_EVENT_SEQUENCE_CHANGE);
		}
	}
}

//////////////////////////////////////////////////////////////////////////
void CFacialSequenceDialog::KeyAllSplines()
{
	m_splineCtrl.KeyAll();
	m_pContext->SendEvent(EFD_EVENT_SPLINE_CHANGE);
}

//////////////////////////////////////////////////////////////////////////
void CFacialSequenceDialog::SelectAllKeys()
{
	m_splineCtrl.SelectAll();
}

//////////////////////////////////////////////////////////////////////////
void CFacialSequenceDialog::BuildUi()
{
	auto* pMainLayout = new QVBoxLayout(this);
	pMainLayout->setContentsMargins(0, 0, 0, 0);
	pMainLayout->setSpacing(0);

	auto* pSequenceBar = new QToolBar(tr("Sequence"), this);
	pSequenceBar->setMovable(false);
	pSequenceBar->setIconSize(QSize(16, 16));
	m_pPlayAction = pSequenceBar->addAction(CryIcon("icons:common/animation_play.ico"), tr("Play"));
	m_pPlayAction->setCheckable(true);
	connect(m_pPlayAction, &QAction::triggered, this, [this](bool) { OnPlay(); });
	connect(pSequenceBar->addAction(CryIcon("icons:Trackview/Stop_Sequence.ico"), tr("Stop")), &QAction::triggered, this, [this](bool) { OnStop(); });
	connect(pSequenceBar->addAction(CryIcon("icons:Tools/tools_properties.ico"), tr("Properties")), &QAction::triggered, this, [this](bool) { OnSequenceProperties(); });

	m_pTimeEdit = new QLineEdit(QStringLiteral("00:00.000"), pSequenceBar);
	m_pTimeEdit->setReadOnly(true);
	m_pTimeEdit->setFixedWidth(80);
	pSequenceBar->addWidget(m_pTimeEdit);
	m_pFrameEdit = new QLineEdit(QStringLiteral("0"), pSequenceBar);
	m_pFrameEdit->setFixedWidth(60);
	pSequenceBar->addWidget(m_pFrameEdit);
	connect(m_pFrameEdit, &QLineEdit::editingFinished, this, &CFacialSequenceDialog::OnFrameChange);
	m_pSpeedEdit = new QLineEdit(QStringLiteral("100%"), pSequenceBar);
	m_pSpeedEdit->setFixedWidth(50);
	pSequenceBar->addWidget(m_pSpeedEdit);
	connect(m_pSpeedEdit, &QLineEdit::editingFinished, this, &CFacialSequenceDialog::OnSpeedChange);

	auto addToggleAction = [this, pSequenceBar](const char* szIcon, const QString& text, void (CFacialSequenceDialog::*handler)())
	{
		QAction* pAction = pSequenceBar->addAction(CryIcon(szIcon), text);
		pAction->setCheckable(true);
		connect(pAction, &QAction::triggered, this, [this, handler](bool) { (this->*handler)(); });
		return pAction;
	};
	m_pAnimSkeletonButton = addToggleAction("icons:common/animation_skeleton.ico", tr("Animate Skeleton"), &CFacialSequenceDialog::OnSkeletonAnim);
	m_pAnimCameraButton = addToggleAction("icons:General/Camera.ico", tr("Sequence Camera"), &CFacialSequenceDialog::OnCameraAnim);
	m_pOverlapSoundsButton = addToggleAction("icons:common/animation_audio_event.ico", tr("Overlap Sounds"), &CFacialSequenceDialog::OnOverlapSounds);
	pMainLayout->addWidget(pSequenceBar);

	auto* pSplineBar = new QToolBar(tr("Curve"), this);
	pSplineBar->setMovable(false);
	pSplineBar->setIconSize(QSize(16, 16));
	struct CurveCommand { unsigned id; const char* text; const char* icon; };
	const CurveCommand curveCommands[] = {
		{ ID_TANGENT_IN_ZERO, "In Zero", "icons:CurveEditor/zero_in.ico" }, { ID_TANGENT_IN_STEP, "In Step", "icons:CurveEditor/step_in.ico" },
		{ ID_TANGENT_IN_LINEAR, "In Linear", "icons:CurveEditor/linear_in.ico" }, { ID_TANGENT_OUT_ZERO, "Out Zero", "icons:CurveEditor/zero_out.ico" },
		{ ID_TANGENT_OUT_STEP, "Out Step", "icons:CurveEditor/step_out.ico" }, { ID_TANGENT_OUT_LINEAR, "Out Linear", "icons:CurveEditor/linear_out.ico" },
		{ ID_TANGENT_AUTO, "Auto", "icons:CurveEditor/auto.ico" }, { ID_TANGENT_UNIFY, "Unify", "icons:CurveEditor/unify.ico" },
		{ ID_SPLINE_FIT_X, "Fit X", "icons:CurveEditor/fit_horizontal.ico" }, { ID_SPLINE_FIT_Y, "Fit Y", "icons:CurveEditor/fit_vertical.ico" },
		{ ID_SPLINE_SNAP_GRID_X, "Snap Time", "icons:CurveEditor/Snap_To_Time.ico" }, { ID_SPLINE_SNAP_GRID_Y, "Snap Value", "icons:CurveEditor/Snap_To_Value.ico" }
	};
	for (const CurveCommand& command : curveCommands)
	{
		QAction* pAction = pSplineBar->addAction(CryIcon(command.icon), tr(command.text));
		if (command.id == ID_SPLINE_SNAP_GRID_X || command.id == ID_SPLINE_SNAP_GRID_Y)
			pAction->setCheckable(true);
		connect(pAction, &QAction::triggered, this, [this, command](bool) { OnSplineCmd(command.id); });
	}
	pMainLayout->addWidget(pSplineBar);

	auto* pSplineExtraBar = new QToolBar(tr("Curve Tools"), this);
	pSplineExtraBar->setMovable(false);
	pSplineExtraBar->setIconSize(QSize(16, 16));
	connect(pSplineExtraBar->addAction(CryIcon("icons:CurveEditor/zero_out.ico"), tr("Zero All")), &QAction::triggered, this, [this](bool) { OnZeroAll(); });
	connect(pSplineExtraBar->addAction(CryIcon("icons:Trackview/trackview_keys-add.ico"), tr("Key All")), &QAction::triggered, this, [this](bool) { OnKeyAll(); });
	m_pControlAmplitudeButton = pSplineExtraBar->addAction(CryIcon("icons:CurveEditor/fit_vertical.ico"), tr("Amplitude"));
	m_pControlAmplitudeButton->setCheckable(true);
	connect(m_pControlAmplitudeButton, &QAction::triggered, this, [this](bool) { OnControlAmplitude(); });

	auto addValueTool = [this, pSplineExtraBar](const char* szIcon, const QString& label, QLineEdit*& pEdit,
	                                          void (CFacialSequenceDialog::*actionHandler)(),
	                                          void (CFacialSequenceDialog::*valueChangedHandler)())
	{
		QAction* pAction = pSplineExtraBar->addAction(CryIcon(szIcon), label);
		connect(pAction, &QAction::triggered, this, [this, actionHandler](bool) { (this->*actionHandler)(); });
		pEdit = new QLineEdit(pSplineExtraBar);
		pEdit->setFixedWidth(60);
		pSplineExtraBar->addWidget(pEdit);
		connect(pEdit, &QLineEdit::editingFinished, this, [this, valueChangedHandler]() { (this->*valueChangedHandler)(); });
	};
	addValueTool("icons:Navigation/Smooth.ico", tr("Smooth"), m_pSmoothValueEdit, &CFacialSequenceDialog::SmoothKeys, &CFacialSequenceDialog::OnSmoothSplineSigmaChange);
	addValueTool("icons:General/Reset_Selection.ico", tr("Cleanup"), m_pCleanupKeysValueEdit, &CFacialSequenceDialog::CleanupKeys, &CFacialSequenceDialog::OnKeyCleanupErrorMaxChange);
	addValueTool("icons:ObjectTypes/node_track_noise.ico", tr("Remove Noise"), m_pRemoveNoiseValueEdit, &CFacialSequenceDialog::RemoveNoiseFromKeys, &CFacialSequenceDialog::OnRemoveNoiseSigmaChange);
	pMainLayout->addWidget(pSplineExtraBar);

	UpdateKeyCleanupErrorMax();
	UpdateSmoothSplineSigma();
	UpdateRemoveNoiseSigma();
	DisplayPlaybackSpeedInToolbar();

	auto* pMainSplitter = new QSplitter(Qt::Horizontal, this);
	auto* pRightSplitter = new QSplitter(Qt::Vertical, pMainSplitter);
	pMainSplitter->addWidget(&m_channelsCtrl);
	pMainSplitter->addWidget(pRightSplitter);
	pMainSplitter->setStretchFactor(0, 0);
	pMainSplitter->setStretchFactor(1, 1);
	pMainSplitter->setSizes({ 250, 750 });
	pRightSplitter->addWidget(&m_splineCtrl);

	auto* pWavePanel = new QWidget(pRightSplitter);
	auto* pWaveLayout = new QVBoxLayout(pWavePanel);
	pWaveLayout->setContentsMargins(0, 0, 0, 0);
	pWaveLayout->setSpacing(0);
	pWaveLayout->addWidget(&m_waveCtrl, 1);
	pRightSplitter->addWidget(pWavePanel);
	pRightSplitter->setStretchFactor(0, 1);
	pRightSplitter->setStretchFactor(1, 1);
	pRightSplitter->setSizes({ 130, 80 });
	pMainLayout->addWidget(pMainSplitter, 1);

	connect(&m_channelsCtrl, &QTreeWidget::itemSelectionChanged, this, [this]() { OnTreeSelChanged(); });
	connect(&m_channelsCtrl, &QTreeWidget::itemExpanded, this, [this](QTreeWidgetItem* pItem) { OnTreeItemExpanded(pItem, true); });
	connect(&m_channelsCtrl, &QTreeWidget::itemCollapsed, this, [this](QTreeWidgetItem* pItem) { OnTreeItemExpanded(pItem, false); });
	connect(&m_channelsCtrl, &QTreeWidget::customContextMenuRequested, this, [this](const QPoint& point) { OnTreeRClick(point); });

	m_splineCtrl.SetValueRange(Range(-1.0f, 1.0f));
	m_splineCtrl.SetStoreUndoCallback([this]() { OnSplineBeginChange(); });
	m_splineCtrl.SetChangedCallback([this]() { OnSplineChange(); });
	m_splineCtrl.SetScrubCallback([this](float time) { OnSplineTimeChange(time); });
	m_splineCtrl.SetZoomCallback([this]() { SyncZoom(); });

	m_waveCtrl.SetNotifyCallback([this](int event, const void* pDetails)
	{
		switch (event)
		{
		case WAVCTRLN_SCROLL_ZOOM:          OnWaveScrollZoom(); break;
		case WAVCTRLN_TIME_CHANGE:          OnWaveCtrlTimeChange(); break;
		case WAVECTRLN_RCLICK:              OnWaveRClick(*static_cast<const WaveGraphCtrlRClickNotification*>(pDetails)); break;
		case WAVECTRLN_BEGIN_MOVE_WAVEFORM: OnBeginMoveWaveform(); break;
		case WAVECTRLN_MOVE_WAVEFORMS:      OnMoveWaveforms(*static_cast<const WaveGraphCtrlWaveformChangeNotification*>(pDetails)); break;
		case WAVECTRLN_RESET_CHANGES:       OnResetWaveformChanges(); break;
		case WAVECTRLN_END_MOVE_WAVEFORM:   OnEndWaveformChanges(); break;
		default: break;
		}
	});
	m_phonemesCtrl.SetNotifyCallback([this](int event)
	{
		switch (event)
		{
		case PHONEMECTRLN_BEFORE_CHANGE: OnPhonemesBeforeChange(); break;
		case PHONEMECTRLN_CHANGE:        OnPhonemesChange(); break;
		case PHONEMECTRLN_PREVIEW:       OnPhonemesPreview(); break;
		case PHONEMECTRLN_CLEAR:         OnPhonemesClear(); break;
		case PHONEMECTRLN_BAKE:          OnPhonemesBake(); break;
		default: break;
		}
	});
	m_phonemesCtrl.setFixedHeight(35);
	auto* pLipSyncRow = new QWidget(pWavePanel);
	auto* pLipSyncLayout = new QHBoxLayout(pLipSyncRow);
	pLipSyncLayout->setContentsMargins(0, 0, 0, 0);
	pLipSyncLayout->setSpacing(0);
	auto* pLipSyncLabel = new QLabel(QObject::tr("Lip\nSync"), pLipSyncRow);
	pLipSyncLabel->setAlignment(Qt::AlignCenter);
	pLipSyncLabel->setFixedWidth(40);
	pLipSyncLayout->addWidget(pLipSyncLabel);
	pLipSyncLayout->addWidget(&m_phonemesCtrl, 1);
	pWaveLayout->addWidget(pLipSyncRow);

	SyncZoom();
}

//////////////////////////////////////////////////////////////////////////
void CFacialSequenceDialog::SetContext(CFacialEdContext* pContext)
{
	assert(pContext);
	m_pContext = pContext;
	if (m_pContext)
		m_pContext->RegisterListener(this);

	m_channelsCtrl.SetContext(pContext);
	if (m_waveCtrl)
		m_waveCtrl.SetContext(pContext);
}

//////////////////////////////////////////////////////////////////////////
void CFacialSequenceDialog::OnTreeSelChanged()
{
	if (m_pContext)
	{
		m_pCurrent = m_channelsCtrl.GetSelectedChannel();
		OnSelectionChange();
	}
	QTreeWidgetItemIterator itemIt(&m_channelsCtrl);
	while (*itemIt)
	{
		QFont font = (*itemIt)->font(0);
		font.setBold(*itemIt == m_channelsCtrl.currentItem());
		(*itemIt)->setFont(0, font);
		++itemIt;
	}
}

//////////////////////////////////////////////////////////////////////////
void CFacialSequenceDialog::OnTreeItemExpanded(QTreeWidgetItem* pItem, bool expanded)
{
	if (m_pContext && pItem)
	{
		IFacialAnimChannel* pChannel = m_channelsCtrl.GetItemChannel(pItem);
		if (pChannel)
		{
			if (expanded)
				pChannel->SetFlags(pChannel->GetFlags() | IFacialAnimChannel::FLAG_UI_EXTENDED);
			else
				pChannel->SetFlags(pChannel->GetFlags() & (~IFacialAnimChannel::FLAG_UI_EXTENDED));
		}
	}
}

enum
{
	MENU_CMD_ADD_SELECTED = 1,
	MENU_CMD_NEW_FOLDER,
	MENU_CMD_REMOVE_SELECTED,
	MENU_CMD_RENAME_FOLDER,
	MENU_CMD_ANALYZE_PHONEMES,
	MENU_CMD_CLEAR_ALL_WAVEFORMS,
	MENU_CMD_ADD_PHONEME_STRENGTH,
	MENU_CMD_ADD_VERTEX_DRAG,
	MENU_CMD_ADD_BALANCE,
	MENU_CMD_ADD_CATEGORY_BALANCE,
	MENU_CMD_ADD_LIPSYNC_CATEGORY_STRENGTH,
	MENU_CMD_ADD_PROCEDURAL_STRENGTH,
	MENU_CMD_CLEANUP_KEYS,
	MENU_CMD_SMOOTH_KEYS,
	MENU_CMD_REMOVE_NOISE,
	MENU_CMD_ADD_LAYER,
	MENU_CMD_DELETE_LAYER,
	MENU_CMD_COLLAPSE_LAYER,
	MENU_CMD_REMOVE_SOUND_ENTRY,
	MENU_CMD_INSERT_SHAPE,
	MENU_CMD_INSERT_SHAPE_SERIES
};

//////////////////////////////////////////////////////////////////////////
void CFacialSequenceDialog::OnTreeRClick(const QPoint& point)
{
	if (!m_pContext)
		return;

	QTreeWidgetItem* pItem = m_channelsCtrl.itemAt(point);
	if (pItem)
		m_pCurrent = m_channelsCtrl.GetItemChannel(pItem);

	QMenu menu(this);
	auto addCommand = [&menu](const QString& text, int command)
	{
		QAction* pAction = menu.addAction(text);
		pAction->setData(command);
	};

	addCommand(tr("New Folder"), MENU_CMD_NEW_FOLDER);
	if (m_pCurrent && m_pCurrent->IsGroup())
	{
		addCommand(tr("Rename Folder"), MENU_CMD_RENAME_FOLDER);
	}

	// create main menu items
	if (m_pContext->pSelectedEffector && m_pContext->pSelectedEffector->GetType() != EFE_TYPE_GROUP)
		addCommand(tr("Add Selected Expression"), MENU_CMD_ADD_SELECTED);

	addCommand(tr("Remove"), MENU_CMD_REMOVE_SELECTED);

	addCommand(tr("Add Balance"), MENU_CMD_ADD_BALANCE);

	if (m_pContext->pSelectedEffector && m_pContext->pSelectedEffector->GetType() == EFE_TYPE_GROUP)
		addCommand(tr("Add Balance for Selected Expression Category"), MENU_CMD_ADD_CATEGORY_BALANCE);

	if (m_pContext->pSelectedEffector && m_pContext->pSelectedEffector->GetType() == EFE_TYPE_GROUP)
		addCommand(tr("Add Lipsync Strength for Selected Expression Category"), MENU_CMD_ADD_LIPSYNC_CATEGORY_STRENGTH);

	addCommand(tr("Cleanup Keys"), MENU_CMD_CLEANUP_KEYS);
	addCommand(tr("Smooth Keys"), MENU_CMD_SMOOTH_KEYS);
	addCommand(tr("Remove Noise"), MENU_CMD_REMOVE_NOISE);

	IFacialAnimSequence* pSequence = m_pContext->GetSequence();
	if (pSequence)
	{
		bool bHavePhonemeStrength = false;
		bool bHaveVertexDrag = false;
		bool bHaveProceduralStrength = false;
		for (int i = 0; i < pSequence->GetChannelCount(); i++)
		{
			if (pSequence->GetChannel(i)->GetFlags() & IFacialAnimChannel::FLAG_PHONEME_STRENGTH)
				bHavePhonemeStrength = true;
			if (pSequence->GetChannel(i)->GetFlags() & IFacialAnimChannel::FLAG_VERTEX_DRAG)
				bHaveVertexDrag = true;
			if (pSequence->GetChannel(i)->GetFlags() & IFacialAnimChannel::FLAG_PROCEDURAL_STRENGTH)
				bHaveProceduralStrength = true;
		}
		if (!bHavePhonemeStrength)
		{
			menu.addSeparator();
			addCommand(tr("Add Phoneme Strength"), MENU_CMD_ADD_PHONEME_STRENGTH);
		}
		if (!bHaveVertexDrag)
		{
			menu.addSeparator();
			addCommand(tr("Add Morph Target Vertex Drag"), MENU_CMD_ADD_VERTEX_DRAG);
		}
		if (!bHaveProceduralStrength)
		{
			menu.addSeparator();
			addCommand(tr("Add Procedural Animation"), MENU_CMD_ADD_PROCEDURAL_STRENGTH);
		}
	}

	if (!m_pCurrent || m_pCurrent->IsGroup() || m_pCurrent->GetInterpolatorCount() == 1)
	{
		menu.addSeparator();
		addCommand(tr("Add Layer"), MENU_CMD_ADD_LAYER);
	}

	if (!m_pCurrent || m_pCurrent->IsGroup() || m_pCurrent->GetInterpolatorCount() > 1)
	{
		menu.addSeparator();
		addCommand(tr("Delete Layer"), MENU_CMD_DELETE_LAYER);
		addCommand(tr("Collapse Layer"), MENU_CMD_COLLAPSE_LAYER);
	}

	if (m_pCurrent && !m_pCurrent->IsGroup())
	{
		menu.addSeparator();
		addCommand(tr("Insert Shape"), MENU_CMD_INSERT_SHAPE);
	}

	if (!m_pCurrent || m_pCurrent->IsGroup())
	{
		menu.addSeparator();
		addCommand(tr("Insert Visime Shapes"), MENU_CMD_INSERT_SHAPE_SERIES);
	}

	QAction* pSelectedAction = menu.exec(m_channelsCtrl.viewport()->mapToGlobal(point));
	const int cmd = pSelectedAction ? pSelectedAction->data().toInt() : 0;
	switch (cmd)
	{
	case MENU_CMD_ADD_SELECTED:
		OnAddSelectedEffector();
		break;
	case MENU_CMD_NEW_FOLDER:
		OnNewFolder();
		break;
	case MENU_CMD_REMOVE_SELECTED:
		OnRemoveSelected();
		break;
	case MENU_CMD_RENAME_FOLDER:
		OnRenameFolder();
		break;
	case MENU_CMD_ADD_PHONEME_STRENGTH:
		AddPhonemeStrengthChannel();
		break;
	case MENU_CMD_ADD_VERTEX_DRAG:
		AddVertexDragChannel();
		break;
	case MENU_CMD_ADD_BALANCE:
		AddBalanceChannel();
		break;
	case MENU_CMD_ADD_CATEGORY_BALANCE:
		AddCategoryBalanceChannel();
		break;
	case MENU_CMD_ADD_LIPSYNC_CATEGORY_STRENGTH:
		AddLipsyncCategoryStrengthChannel();
		break;
	case MENU_CMD_ADD_PROCEDURAL_STRENGTH:
		AddProceduralStrengthChannel();
		break;
	case MENU_CMD_CLEANUP_KEYS:
		CleanupKeys();
		break;
	case MENU_CMD_SMOOTH_KEYS:
		SmoothKeys();
		break;
	case MENU_CMD_REMOVE_NOISE:
		RemoveNoiseFromKeys();
		break;
	case MENU_CMD_ADD_LAYER:
		AddLayerToChannel();
		break;
	case MENU_CMD_DELETE_LAYER:
		DeleteLayerOfChannel();
		break;
	case MENU_CMD_COLLAPSE_LAYER:
		CollapseLayersForChannel();
		break;
	case MENU_CMD_INSERT_SHAPE:
		InsertShapeIntoChannel();
		break;
	case MENU_CMD_INSERT_SHAPE_SERIES:
		InsertVisimeSeriesIntoChannel();
		break;
	}

}

//////////////////////////////////////////////////////////////////////////
void CFacialSequenceDialog::OnWaveRClick(const WaveGraphCtrlRClickNotification& notification)
{
	QMenu menu(this);
	auto addCommand = [&menu](const QString& text, int command)
	{
		QAction* pAction = menu.addAction(text);
		pAction->setData(command);
	};

	addCommand(tr("Clear all Waveforms"), MENU_CMD_CLEAR_ALL_WAVEFORMS);
	if (notification.waveformIndex >= 0)
	{
		addCommand(tr("Lip Sync With Text"), MENU_CMD_ANALYZE_PHONEMES);
		addCommand(tr("Remove Sound"), MENU_CMD_REMOVE_SOUND_ENTRY);
	}

	QAction* pSelectedAction = menu.exec(QCursor::pos());
	const int cmd = pSelectedAction ? pSelectedAction->data().toInt() : 0;
	switch (cmd)
	{
	case MENU_CMD_CLEAR_ALL_WAVEFORMS:
		ClearAllSoundEntries();
		break;
	case MENU_CMD_ANALYZE_PHONEMES:
		if (notification.waveformIndex >= 0)
			LipSync(notification.waveformIndex);
		break;
	case MENU_CMD_REMOVE_SOUND_ENTRY:
		if (notification.waveformIndex >= 0)
			RemoveSoundEntry(notification.waveformIndex);
		break;
	}

}

//////////////////////////////////////////////////////////////////////////
void CFacialSequenceDialog::OnBeginMoveWaveform()
{
	GetIEditor()->GetIUndoManager()->Begin();
	if (m_pContext)
		m_pContext->StoreSequenceUndo(FE_SEQ_CHANGE_SOUND_TIMES);
}

//////////////////////////////////////////////////////////////////////////
void CFacialSequenceDialog::OnMoveWaveforms(const WaveGraphCtrlWaveformChangeNotification& notification)
{
	if (m_pContext)
		m_pContext->StoreSequenceUndo(FE_SEQ_CHANGE_SOUND_TIMES);
	IFacialAnimSequence* pSequence = (m_pContext ? m_pContext->GetSequence() : 0);

	int soundEntryCount = (pSequence ? pSequence->GetSoundEntryCount() : 0);

	// Keep a list of places where we have placed a sound entry.
	std::vector<float> invalidRegionCentres;
	invalidRegionCentres.reserve(soundEntryCount);
	std::vector<float> invalidRegionExtents;
	invalidRegionExtents.reserve(soundEntryCount);

	// Keep a list of the waveforms that have not been definitely placed.
	std::vector<int> unresolvedWaveforms(soundEntryCount);
	for (int i = 0; i < soundEntryCount; ++i)
		unresolvedWaveforms[i] = i;

	// Continue moving waveforms until there are no overlaps.
	int waveformToMovePositionInUnresolvedWaveforms = notification.waveformIndex;
	float deltaTime = notification.deltaTime;
	while (waveformToMovePositionInUnresolvedWaveforms >= 0)
	{
		int waveformToMoveIndex = unresolvedWaveforms[waveformToMovePositionInUnresolvedWaveforms];

		// Move the waveform.
		IFacialAnimSoundEntry* pSoundEntry = (pSequence ? pSequence->GetSoundEntry(waveformToMoveIndex) : 0);
		if (pSoundEntry)
			pSoundEntry->SetStartTime(pSoundEntry->GetStartTime() + deltaTime);

		// Remove the waveform from the list of unresolved waveforms.
		unresolvedWaveforms[waveformToMovePositionInUnresolvedWaveforms] = unresolvedWaveforms.back();
		unresolvedWaveforms.pop_back();

		// Mark the area as invalid.
		float soundEntryStart = (pSoundEntry ? pSoundEntry->GetStartTime() : 0.0f);
		float soundEntryEnd = soundEntryStart + m_waveCtrl.GetWaveformLength(waveformToMoveIndex);
		invalidRegionCentres.push_back((soundEntryStart + soundEntryEnd) * 0.5f);
		invalidRegionExtents.push_back(fabs(soundEntryStart - soundEntryEnd) * 0.5f);

		// Loop through the unresolved waveforms looking for any that are in an invalid region.
		waveformToMovePositionInUnresolvedWaveforms = -1;
		for (int unresolvedIndex = 0, unresolvedCount = unresolvedWaveforms.size(); waveformToMovePositionInUnresolvedWaveforms < 0 && unresolvedIndex < unresolvedCount; ++unresolvedIndex)
		{
			int unresolvedWaveformIndex = unresolvedWaveforms[unresolvedIndex];
			IFacialAnimSoundEntry* pUnresolvedSoundEntry = (pSequence ? pSequence->GetSoundEntry(unresolvedWaveformIndex) : 0);
			float unresolvedStart = (pUnresolvedSoundEntry ? pUnresolvedSoundEntry->GetStartTime() : 0);
			float unresolvedEnd = unresolvedStart + m_waveCtrl.GetWaveformLength(unresolvedWaveformIndex);
			float unresolvedCentre = (unresolvedStart + unresolvedEnd) * 0.5f, unresolvedExtent = fabs(unresolvedStart - unresolvedEnd) * 0.5f;

			int direction = 0; // The first time we are stopped we are free to choose a direction in which to move.
			const float borderEpsilon = 0.001f;
			for (bool foundPlace = false; !foundPlace; )
			{
				foundPlace = true;
				for (int invalidRegionIndex = 0, invalidRegionCount = invalidRegionCentres.size(); invalidRegionIndex < invalidRegionCount; ++invalidRegionIndex)
				{
					if (fabs(unresolvedCentre - invalidRegionCentres[invalidRegionIndex]) < (unresolvedExtent + invalidRegionExtents[invalidRegionIndex]))
					{
						direction = (direction != 0 ? direction : (unresolvedCentre > invalidRegionCentres[invalidRegionIndex] ? 1 : -1)); // Pick a direction if we haven't already.
						unresolvedCentre = invalidRegionCentres[invalidRegionIndex] + (unresolvedExtent + invalidRegionExtents[invalidRegionIndex] + borderEpsilon) * direction;
						foundPlace = false;
						waveformToMovePositionInUnresolvedWaveforms = unresolvedIndex;
					}
				}
			}
			if (waveformToMovePositionInUnresolvedWaveforms >= 0)
				deltaTime = unresolvedCentre - unresolvedExtent - (pUnresolvedSoundEntry ? pUnresolvedSoundEntry->GetStartTime() : 0);
		}
	}

	ReloadWaveCtrlSounds();
}

//////////////////////////////////////////////////////////////////////////
void CFacialSequenceDialog::OnResetWaveformChanges()
{
	GetIEditor()->GetIUndoManager()->Restore();
}

//////////////////////////////////////////////////////////////////////////
void CFacialSequenceDialog::OnEndWaveformChanges()
{
	IFacialAnimSequence* pSequence = (m_pContext ? m_pContext->GetSequence() : 0);
	bool bRangeFromSound = (pSequence ? pSequence->GetFlags() & IFacialAnimSequence::FLAG_RANGE_FROM_SOUND : false);
	if (bRangeFromSound)
	{
		if (m_pContext)
			m_pContext->StoreSequenceUndo();
		m_pContext->GetSequence()->SetTimeRange(Range(0, m_waveCtrl.CalculateTimeRange()));
		m_pContext->SendEvent(EFD_EVENT_SEQUENCE_CHANGE);
	}

	GetIEditor()->GetIUndoManager()->Accept("Sound Time Changes");
	ReloadPhonemeCtrl();
}

//////////////////////////////////////////////////////////////////////////
void CFacialSequenceDialog::AddPhonemeStrengthChannel()
{
	IFacialAnimChannel* pLipSyncGroup = GetLipSyncGroup();
	if (!pLipSyncGroup)
		return;

	CUndo undo("Add Phoneme Strength Channel");
	if (m_pContext)
		m_pContext->StoreSequenceUndo();

	IFacialAnimChannel* pChannel = m_pContext->GetSequence()->CreateChannel();
	pChannel->SetName("Phoneme Strength");
	pChannel->SetFlags(IFacialAnimChannel::FLAG_PHONEME_STRENGTH);
	pChannel->SetParent(pLipSyncGroup);

	m_pContext->SendEvent(EFD_EVENT_SEQUENCE_CHANGE, 0);
	SelectChannel(pChannel, true);
	m_pContext->bSequenceModfied = true;
}

//////////////////////////////////////////////////////////////////////////
void CFacialSequenceDialog::AddVertexDragChannel()
{
	if (!m_pContext || !m_pContext->GetSequence())
		return;

	IFacialAnimSequence* pSequence = m_pContext->GetSequence();

	// Find Lip sync channel.
	IFacialAnimChannel* pLipSyncGroup = NULL;
	for (int i = 0; i < pSequence->GetChannelCount(); i++)
	{
		if ((pSequence->GetChannel(i)->GetFlags() & IFacialAnimChannel::FLAG_GROUP) &&
		    (stricmp(pSequence->GetChannel(i)->GetName(), "LipSync") == 0))
		{
			pLipSyncGroup = pSequence->GetChannel(i);
			break;
		}
	}

	CUndo undo("Add Vertex Drag Channel");
	if (m_pContext)
		m_pContext->StoreSequenceUndo();

	if (!pLipSyncGroup)
	{
		pLipSyncGroup = m_pContext->GetSequence()->CreateChannelGroup();
		pLipSyncGroup->SetName("LipSync");
	}

	IFacialAnimChannel* pChannel = m_pContext->GetSequence()->CreateChannel();
	pChannel->SetName("Vertex Drag");
	pChannel->SetFlags(IFacialAnimChannel::FLAG_VERTEX_DRAG);
	pChannel->SetParent(pLipSyncGroup);

	m_pContext->SendEvent(EFD_EVENT_SEQUENCE_CHANGE, 0);
	SelectChannel(pChannel, true);
	m_pContext->bSequenceModfied = true;
}

//////////////////////////////////////////////////////////////////////////
void CFacialSequenceDialog::AddBalanceChannel()
{
	if (!m_pContext || !m_pContext->GetSequence())
		return;

	CUndo undo("Add Balance Channel");
	if (m_pContext)
		m_pContext->StoreSequenceUndo();

	IFacialAnimChannel* pChannel = m_pContext->GetSequence()->CreateChannel();
	pChannel->SetName("Balance");
	pChannel->SetFlags(IFacialAnimChannel::FLAG_BALANCE);
	if (m_pCurrent && m_pCurrent->IsGroup())
		pChannel->SetParent(m_pCurrent);

	m_pContext->SendEvent(EFD_EVENT_SEQUENCE_CHANGE, 0);
	SelectChannel(pChannel, true);
	m_pContext->bSequenceModfied = true;
}

//////////////////////////////////////////////////////////////////////////
void CFacialSequenceDialog::AddCategoryBalanceChannel()
{
	if (!m_pContext || !m_pContext->GetSequence())
		return;

	assert(m_pContext->pSelectedEffector);
	if (!m_pContext->pSelectedEffector)
		return;

	CUndo undo("Add Category Balance Channel");
	if (m_pContext)
		m_pContext->StoreSequenceUndo();

	IFacialAnimChannel* pChannel = m_pContext->GetSequence()->CreateChannel();
	pChannel->SetEffector(m_pContext->pSelectedEffector);
	string name;
	name.Format("Balance (%s)", m_pContext->pSelectedEffector->GetName());
	pChannel->SetName(name.c_str());
	pChannel->SetFlags(IFacialAnimChannel::FLAG_BALANCE | IFacialAnimChannel::FLAG_CATEGORY_BALANCE);
	if (m_pCurrent && m_pCurrent->IsGroup())
		pChannel->SetParent(m_pCurrent);

	m_pContext->SendEvent(EFD_EVENT_SEQUENCE_CHANGE, 0);
	SelectChannel(pChannel, true);
	m_pContext->bSequenceModfied = true;
}

//////////////////////////////////////////////////////////////////////////
void CFacialSequenceDialog::AddLipsyncCategoryStrengthChannel()
{
	if (!m_pContext || !m_pContext->GetSequence())
		return;

	assert(m_pContext->pSelectedEffector);
	if (!m_pContext->pSelectedEffector)
		return;

	CUndo undo("Add Lipsync Category Strength Channel");
	if (m_pContext)
		m_pContext->StoreSequenceUndo();

	IFacialAnimChannel* pChannel = m_pContext->GetSequence()->CreateChannel();
	pChannel->SetEffector(m_pContext->pSelectedEffector);
	string name;
	name.Format("Lipsync Category Strength (%s)", m_pContext->pSelectedEffector->GetName());
	pChannel->SetName(name.c_str());
	pChannel->SetFlags(IFacialAnimChannel::FLAG_LIPSYNC_CATEGORY_STRENGTH);
	if (m_pCurrent && m_pCurrent->IsGroup())
		pChannel->SetParent(m_pCurrent);

	m_pContext->SendEvent(EFD_EVENT_SEQUENCE_CHANGE, 0);
	SelectChannel(pChannel, true);
	m_pContext->bSequenceModfied = true;
}

//////////////////////////////////////////////////////////////////////////
void CFacialSequenceDialog::AddProceduralStrengthChannel()
{
	IFacialAnimChannel* pLipSyncGroup = GetLipSyncGroup();
	if (!pLipSyncGroup)
		return;

	CUndo undo("Add Procedural Strength Channel");
	if (m_pContext)
		m_pContext->StoreSequenceUndo();

	IFacialAnimChannel* pChannel = m_pContext->GetSequence()->CreateChannel();
	pChannel->SetName("Procedural Animation Strength");
	pChannel->SetFlags(IFacialAnimChannel::FLAG_PROCEDURAL_STRENGTH);
	pChannel->SetParent(pLipSyncGroup);

	m_pContext->SendEvent(EFD_EVENT_SEQUENCE_CHANGE, 0);
	SelectChannel(pChannel, true);
	m_pContext->bSequenceModfied = true;
}

//////////////////////////////////////////////////////////////////////////
void CFacialSequenceDialog::CleanupKeys()
{
	//CNumberDlg dlg(this, m_fKeyCleanupThreshold, "Select Key Error Threshold");
	//dlg.SetRange(0.0f, 5.0f);
	//if (dlg.DoModal() == IDOK)
	{
		//m_fKeyCleanupThreshold = dlg.GetValue();
		//UpdateKeyCleanupErrorMax();

		CUndo undo("Cleanup Keys");
		m_splineCtrl.StoreUndo();

		ForEachSelectedChannelRecursive(m_channelsCtrl, [this](IFacialAnimChannel* pChannel) { pChannel->CleanupKeys(m_fKeyCleanupThreshold); });

		m_pContext->SendEvent(EFD_EVENT_SPLINE_CHANGE, 0);
		m_pContext->bSequenceModfied = true;
	}
}

//////////////////////////////////////////////////////////////////////////
void CFacialSequenceDialog::SmoothKeys()
{
	//CNumberDlg dlg(this, m_fSmoothingSigma, "Select Smoothing Value:");
	//dlg.SetRange(0.0f, 5.0f);
	//if (dlg.DoModal() == IDOK)
	{
		//m_fSmoothingSigma = dlg.GetValue();
		//UpdateSmoothSplineSigma();

		CUndo undo("Smooth Keys");
		m_splineCtrl.StoreUndo();

		ForEachSelectedChannelRecursive(m_channelsCtrl, [this](IFacialAnimChannel* pChannel) { pChannel->SmoothKeys(m_fSmoothingSigma); });

		m_pContext->SendEvent(EFD_EVENT_SPLINE_CHANGE, 0);
		m_pContext->bSequenceModfied = true;
	}
}

//////////////////////////////////////////////////////////////////////////
void CFacialSequenceDialog::RemoveNoiseFromKeys()
{
	//CNumberDlg dlg(this, m_fNoiseThreshold, "Noise Threshold Value:");
	//dlg.SetRange(0.0f, 5.0f);
	//if (dlg.DoModal() == IDOK)
	{
		//m_fNoiseThreshold = dlg.GetValue();
		//UpdateRemoveNoiseSigma();

		CUndo undo("Smooth Keys");
		m_splineCtrl.StoreUndo();

		ForEachSelectedChannelRecursive(m_channelsCtrl, [this](IFacialAnimChannel* pChannel) { pChannel->RemoveNoise(0.1f, m_fNoiseThreshold); });

		m_pContext->SendEvent(EFD_EVENT_SPLINE_CHANGE, 0);
		m_pContext->bSequenceModfied = true;
	}
}

//////////////////////////////////////////////////////////////////////////
void CFacialSequenceDialog::AddLayerToChannel()
{
	CUndo undo("Add Layer to Channel");
	if (m_pContext)
		m_pContext->StoreSequenceUndo();

	ForEachSelectedChannelRecursive(m_channelsCtrl, [](IFacialAnimChannel* pChannel) { pChannel->AddInterpolator(); });

	OnSelectionChange();

	m_pContext->SendEvent(EFD_EVENT_SPLINE_CHANGE, 0);
	m_pContext->bSequenceModfied = true;
}

//////////////////////////////////////////////////////////////////////////
void CFacialSequenceDialog::DeleteLayerOfChannel()
{
	CUndo undo("Delete Layer");
	if (m_pContext)
		m_pContext->StoreSequenceUndo();

	ForEachSelectedChannelRecursive(m_channelsCtrl, [](IFacialAnimChannel* pChannel)
	{
		if (pChannel->GetInterpolatorCount() > 1)
			pChannel->DeleteInterpolator(1);
	});

	OnSelectionChange();

	m_pContext->SendEvent(EFD_EVENT_SPLINE_CHANGE, 0);
	m_pContext->bSequenceModfied = true;
}

//////////////////////////////////////////////////////////////////////////
void CFacialSequenceDialog::CollapseLayersForChannel()
{
	CUndo undo("Collapse Layer");
	if (m_pContext)
		m_pContext->StoreSequenceUndo();

	ForEachSelectedChannelRecursive(m_channelsCtrl, [](IFacialAnimChannel* pChannel)
	{
		if (pChannel && pChannel->GetInterpolatorCount() > 1)
		{
				ISplineInterpolator* pSpline = pChannel->GetInterpolator(0);
				ISplineInterpolator* pLayerSpline = pChannel->GetInterpolator(1);

				// First loop through all the keys in the layer spline and add keys to the detail spline at that point.
				for (int keyIndex = 0, keyCount = pLayerSpline->GetKeyCount(); keyIndex < keyCount; ++keyIndex)
				{
					float v;
					float time = pLayerSpline->GetKeyTime(keyIndex);
					pSpline->InterpolateFloat(time, v);
					pSpline->InsertKeyFloat(time, v);
				}

				// Now loop through all the keys in the detail spline.
				for (int keyIndex = 0, keyCount = pSpline->GetKeyCount(); keyIndex < keyCount; ++keyIndex)
				{
					float v1, v2;
					pSpline->GetKeyValueFloat(keyIndex, v1);
					pLayerSpline->InterpolateFloat(pSpline->GetKeyTime(keyIndex), v2);
					pSpline->SetKeyValueFloat(keyIndex, v1 + v2);
				}

				pChannel->DeleteInterpolator(1);
		}
	});

	OnSelectionChange();

	m_pContext->SendEvent(EFD_EVENT_SPLINE_CHANGE, 0);
	m_pContext->bSequenceModfied = true;
}

//////////////////////////////////////////////////////////////////////////
void CFacialSequenceDialog::InsertShapeIntoChannel()
{
	static const int shapeRange = 5;
	static const int firstShapeKeyFrameOffset = -((shapeRange - 1) >> 1);
	static const int lastShapeKeyFrameOffset = (shapeRange >> 1);

	float currentTime = (m_pContext ? m_pContext->GetSequenceTime() : 0.0f);
	int currentFrame = int(FacialEditorSnapTimeToFrame(currentTime) * FACIAL_EDITOR_FPS + 0.5f);
	int rangeStart = currentFrame + firstShapeKeyFrameOffset;
	int rangeEnd = currentFrame + lastShapeKeyFrameOffset;

	// Check for existing keys in the range we are about to overwrite.
	ISplineInterpolator* pSpline = (m_pCurrent ? m_pCurrent->GetLastInterpolator() : 0);
	int firstExistingKey = -1, numExistingKeys = 0;
	if (pSpline)
		pSpline->FindKeysInRange(float(rangeStart) / FACIAL_EDITOR_FPS, float(rangeEnd) / FACIAL_EDITOR_FPS, firstExistingKey, numExistingKeys);

	if (numExistingKeys > 0)
	{

		if (QDialogButtonBox::StandardButton::Yes != CQuestionDialog::SQuestion(QObject::tr(""), QObject::tr("The shape will overwrite existing keys.\r\nDo you want to continue?")))
		{
			return;
		}
	}

	{
		CUndo undo("Insert Shape");
		if (m_pContext)
			m_pContext->StoreSequenceUndo();

		// Create the three keys.
		int keyFrames[] = { rangeStart, currentFrame, rangeEnd };
		float keyValues[] = { 0.0f, 1.0f, 0.0f };
		IFacialAnimSequence* pSequence = (m_pContext ? m_pContext->GetSequence() : 0);
		float sequenceStart = (pSequence ? pSequence->GetTimeRange().start : 0.0f);
		float sequenceEnd = (pSequence ? pSequence->GetTimeRange().end : 0.0f);
		for (int key = 0; key < 3; ++key)
		{
			float frameTime = float(keyFrames[key]) / FACIAL_EDITOR_FPS;
			if (pSpline && frameTime >= sequenceStart && frameTime <= sequenceEnd)
				pSpline->InsertKeyFloat(frameTime, keyValues[key]);
		}

		m_pContext->SendEvent(EFD_EVENT_SPLINE_CHANGE, 0);
		m_pContext->bSequenceModfied = true;
	}
}

//////////////////////////////////////////////////////////////////////////
struct ShapeToAddEntry
{
	ShapeToAddEntry(IFacialAnimChannel* pChannel, int mainFrame) : pChannel(pChannel), mainFrame(mainFrame) {}
	IFacialAnimChannel* pChannel;
	int                 mainFrame;
};

struct KeyToAddEntry
{
	KeyToAddEntry(IFacialAnimChannel* pChannel, int frame, float value)
		: pChannel(pChannel), frame(frame), value(value) {}

	IFacialAnimChannel* pChannel;
	int                 frame;
	float               value;
};

void CFacialSequenceDialog::InsertVisimeSeriesIntoChannel()
{
	static const int shapeRange = 5;
	static const int firstShapeKeyFrameOffset = -((shapeRange - 1) >> 1);
	static const int lastShapeKeyFrameOffset = (shapeRange >> 1);

	// Ask the user what visimes he wants to place.
	QStringDialog dlg("Enter visime string:");
	string visimeString;
	if (dlg.exec() == QDialog::Accepted)
		visimeString = dlg.GetString();
	else
		return;

	// Scan the string to create a list of visimes to place.
	std::vector<string> tokens;
	int position = 0;
	for (;; )
	{
		int token_start = visimeString.find_first_not_of(" \t", position);
		if (token_start == string::npos)
			break;
		int next_whitespace = visimeString.find_first_of(" \t", token_start);
		int token_end = (next_whitespace == string::npos ? int(visimeString.size()) : next_whitespace);
		tokens.push_back(visimeString.substr(token_start, token_end - token_start));
		position = token_end;
	}

	// Create a list of visime channels to manipulate.
	std::vector<IFacialAnimChannel*> visimeChannels(tokens.size());
	IFacialAnimSequence* pSequence = (m_pContext ? m_pContext->GetSequence() : 0);
	std::set<string> missingVisimes;
	for (int tokenIndex = 0, tokenCount = int(tokens.size()); tokenIndex < tokenCount; ++tokenIndex)
	{
		string effectorName = "Visime_" + tokens[tokenIndex];

		// Search for this visime in the channels.
		IFacialAnimChannel* pVisimeChannel = 0;
		for (int channelIndex = 0, channelCount = (pSequence ? pSequence->GetChannelCount() : 0); channelIndex < channelCount; ++channelIndex)
		{
			IFacialAnimChannel* pChannel = (pSequence ? pSequence->GetChannel(channelIndex) : 0);
			const char* szEffectorName = (pChannel ? pChannel->GetEffectorName() : 0);
			if (stricmp((szEffectorName ? szEffectorName : ""), effectorName) == 0)
				pVisimeChannel = pChannel;
		}

		if (!pVisimeChannel)
			missingVisimes.insert(effectorName);

		visimeChannels[tokenIndex] = pVisimeChannel;
	}

	// Create a list of shapes to add.
	float currentTime = (m_pContext ? m_pContext->GetSequenceTime() : 0.0f);
	int currentFrame = int(FacialEditorSnapTimeToFrame(currentTime) * FACIAL_EDITOR_FPS + 0.5f);
	std::vector<ShapeToAddEntry> shapesToAdd;
	for (int shapeIndex = 0, shapeCount = int(visimeChannels.size()); shapeIndex < shapeCount; ++shapeIndex)
	{
		if (visimeChannels[shapeIndex])
			shapesToAdd.push_back(ShapeToAddEntry(visimeChannels[shapeIndex], currentFrame));
		currentFrame += (shapeRange >> 1);
	}

	// Check for existing keys in the range we are about to overwrite.
	bool keysWillBeOverwritten = false;
	for (int shapeIndex = 0, shapeCount = int(shapesToAdd.size()); shapeIndex < shapeCount; ++shapeIndex)
	{
		IFacialAnimChannel* pChannel = shapesToAdd[shapeIndex].pChannel;
		ISplineInterpolator* pSpline = (pChannel ? pChannel->GetLastInterpolator() : 0);
		int firstExistingKey = -1, numExistingKeys = 0;
		int rangeStart = shapesToAdd[shapeIndex].mainFrame + firstShapeKeyFrameOffset;
		int rangeEnd = shapesToAdd[shapeIndex].mainFrame + lastShapeKeyFrameOffset;
		if (pSpline)
			pSpline->FindKeysInRange(float(rangeStart) / FACIAL_EDITOR_FPS, float(rangeEnd) / FACIAL_EDITOR_FPS, firstExistingKey, numExistingKeys);

		if (numExistingKeys > 0)
			keysWillBeOverwritten = true;
	}

	if (keysWillBeOverwritten)
	{
		if (QDialogButtonBox::StandardButton::Yes != CQuestionDialog::SQuestion(QObject::tr(""), QObject::tr("The shapes will overwrite existing keys.\r\nDo you want to continue?")))
		{
			return;
		}
	}

	// Create a list of keys to add.
	std::vector<KeyToAddEntry> keysToAdd;
	for (int shapeIndex = 0, shapeCount = int(shapesToAdd.size()); shapeIndex < shapeCount; ++shapeIndex)
	{
		keysToAdd.push_back(KeyToAddEntry(shapesToAdd[shapeIndex].pChannel, shapesToAdd[shapeIndex].mainFrame + firstShapeKeyFrameOffset, 0.0f));
		keysToAdd.push_back(KeyToAddEntry(shapesToAdd[shapeIndex].pChannel, shapesToAdd[shapeIndex].mainFrame, 1.0f));
		keysToAdd.push_back(KeyToAddEntry(shapesToAdd[shapeIndex].pChannel, shapesToAdd[shapeIndex].mainFrame + lastShapeKeyFrameOffset, 0.0f));
	}

	{
		CUndo undo("Insert Visime Shapes");
		if (m_pContext)
			m_pContext->StoreSequenceUndo();

		float sequenceStart = (pSequence ? pSequence->GetTimeRange().start : 0.0f);
		float sequenceEnd = (pSequence ? pSequence->GetTimeRange().end : 0.0f);
		for (int keyIndex = 0, keyCount = int(keysToAdd.size()); keyIndex < keyCount; ++keyIndex)
		{
			float frameTime = float(keysToAdd[keyIndex].frame) / FACIAL_EDITOR_FPS;
			IFacialAnimChannel* pChannel = keysToAdd[keyIndex].pChannel;
			if (pChannel && frameTime >= sequenceStart && frameTime <= sequenceEnd)
			{
				ISplineInterpolator* pSpline = (pChannel ? pChannel->GetLastInterpolator() : 0);
				if (pSpline)
					pSpline->InsertKeyFloat(frameTime, keysToAdd[keyIndex].value);
			}
		}

		m_pContext->SendEvent(EFD_EVENT_SPLINE_CHANGE, 0);
		m_pContext->bSequenceModfied = true;

		if (!missingVisimes.empty())
		{
			string missingVisimeMessage = "The following visimes could not be found in the sequence:";
			for (std::set<string>::iterator missingVisimePosition = missingVisimes.begin(), missingVisimeEnd = missingVisimes.end(); missingVisimePosition != missingVisimeEnd; ++missingVisimePosition)
			{
				missingVisimeMessage += "\n";
				missingVisimeMessage += *missingVisimePosition;
			}

			CQuestionDialog::SWarning(QObject::tr(""), QObject::tr(missingVisimeMessage));
		}
	}
}

//////////////////////////////////////////////////////////////////////////
IFacialAnimChannel* CFacialSequenceDialog::GetLipSyncGroup()
{
	if (!m_pContext || !m_pContext->GetSequence())
		return 0;

	IFacialAnimSequence* pSequence = m_pContext->GetSequence();

	// Find Lip sync channel.
	IFacialAnimChannel* pLipSyncGroup = NULL;
	for (int i = 0; i < pSequence->GetChannelCount(); i++)
	{
		if ((pSequence->GetChannel(i)->GetFlags() & IFacialAnimChannel::FLAG_GROUP) &&
		    (stricmp(pSequence->GetChannel(i)->GetName(), "LipSync") == 0))
		{
			pLipSyncGroup = pSequence->GetChannel(i);
			break;
		}
	}
	if (!pLipSyncGroup)
	{
		pLipSyncGroup = m_pContext->GetSequence()->CreateChannelGroup();
		pLipSyncGroup->SetName("LipSync");
	}

	return pLipSyncGroup;
}

//////////////////////////////////////////////////////////////////////////
IFacialAnimChannel* CFacialSequenceDialog::GetBakedLipSyncGroup()
{
	if (!m_pContext || !m_pContext->GetSequence())
		return 0;

	IFacialAnimSequence* pSequence = m_pContext->GetSequence();

	// Find baked phoneme channel.
	IFacialAnimChannel* pBakedGroup = NULL;
	for (int i = 0; i < pSequence->GetChannelCount(); i++)
	{
		if ((pSequence->GetChannel(i)->GetFlags() & IFacialAnimChannel::FLAG_GROUP) &&
		    (stricmp(pSequence->GetChannel(i)->GetName(), "BakedLipSync") == 0))
		{
			pBakedGroup = pSequence->GetChannel(i);
			break;
		}
	}
	if (!pBakedGroup)
	{
		pBakedGroup = m_pContext->GetSequence()->CreateChannelGroup();
		pBakedGroup->SetName("BakedLipSync");
		pBakedGroup->SetFlags(pBakedGroup->GetFlags() | IFacialAnimChannel::FLAG_BAKED_LIPSYNC_GROUP);
	}

	return pBakedGroup;
}

//////////////////////////////////////////////////////////////////////////
void CFacialSequenceDialog::DisplayPlaybackSpeedInToolbar()
{
	string text;
	text.Format("%d%%", int((100 * m_waveCtrl.GetPlaybackSpeed()) + 0.5f));
	if (m_pSpeedEdit)
		m_pSpeedEdit->setText(QString::fromUtf8(text.c_str()));
}

//////////////////////////////////////////////////////////////////////////
float CFacialSequenceDialog::ReadPlaybackSpeedFromToolbar()
{
	float value = m_waveCtrl.GetPlaybackSpeed();
	if (m_pSpeedEdit)
	{
		const QByteArray text = m_pSpeedEdit->text().toUtf8();
		const char* buf = text.constData();
		char* end;
		int percentage = strtol(buf, &end, 10);
		if (buf != end)
			value = float(percentage) / 100.0f;
	}
	return value;
}

//////////////////////////////////////////////////////////////////////////
float CFacialSequenceDialog::ReadFrameFromToolbar()
{
	float value = (m_pContext ? m_pContext->GetSequenceTime() * FACIAL_EDITOR_FPS : 0.0f);
	if (m_pFrameEdit)
	{
		const QByteArray text = m_pFrameEdit->text().toUtf8();
		const char* buf = text.constData();
		char* end;
		int frameNo = strtol(buf, &end, 10);
		if (buf != end)
			value = frameNo / FACIAL_EDITOR_FPS;
	}
	return value;
}

//////////////////////////////////////////////////////////////////////////
void CFacialSequenceDialog::UpdateSkeletonAnimationStatus()
{
	if (m_pAnimSkeletonButton && m_pContext)
		m_pAnimSkeletonButton->setChecked(m_pContext->GetAnimateSkeleton());
}

//////////////////////////////////////////////////////////////////////////
void CFacialSequenceDialog::UpdateCameraAnimationStatus()
{
	if (m_pAnimCameraButton && m_pContext)
		m_pAnimCameraButton->setChecked(m_pContext->GetAnimateCamera());
}

//////////////////////////////////////////////////////////////////////////
void CFacialSequenceDialog::UpdateOverlapSoundStatus()
{
	if (m_pOverlapSoundsButton && m_pContext)
		m_pOverlapSoundsButton->setChecked(m_pContext->GetOverlapSounds());
}

//////////////////////////////////////////////////////////////////////////
void CFacialSequenceDialog::UpdateControlAmplitudeStatus()
{
	if (m_pControlAmplitudeButton)
		m_pControlAmplitudeButton->setChecked(m_splineCtrl.GetControlAmplitude());
}

//////////////////////////////////////////////////////////////////////////
void CFacialSequenceDialog::ReloadWaveCtrlSounds()
{
	IFacialAnimSequence* pSequence = m_pContext->GetSequence();
	while (m_waveCtrl.GetWaveformCount())
		m_waveCtrl.DeleteWaveform(0);
	if (!pSequence)
		return;
	for (int soundEntryIndex = 0, soundEntryCount = pSequence->GetSoundEntryCount(); soundEntryIndex < soundEntryCount; ++soundEntryIndex)
	{
		int waveformIndex = m_waveCtrl.AddWaveform();
		m_waveCtrl.SetWaveformTime(waveformIndex, pSequence->GetSoundEntry(soundEntryIndex)->GetStartTime());
		m_waveCtrl.LoadWaveformSound(waveformIndex, pSequence->GetSoundEntry(soundEntryIndex)->GetSoundFile());
		m_waveCtrl.SetWaveformTextString(waveformIndex, pSequence->GetSoundEntry(soundEntryIndex)->GetSentence()->GetText());
	}
	m_waveCtrl.DeleteUnusedSounds();
	m_waveCtrl.RedrawWindow();
}

//////////////////////////////////////////////////////////////////////////
class ChannelIndexPair
{
public:
	ChannelIndexPair() {}
	ChannelIndexPair(IFacialAnimChannel* pChannel, int index) : pChannel(pChannel), index(index) {}
	bool operator<(const ChannelIndexPair& other) const  { return pChannel < other.pChannel; }
	bool operator==(const ChannelIndexPair& other) const { return pChannel == other.pChannel; }
	bool operator!=(const ChannelIndexPair& other) const { return pChannel != other.pChannel; }

	IFacialAnimChannel* pChannel;
	int                 index;
};
_smart_ptr<IFacialAnimSequence> CFacialSequenceDialog::CreateSequenceWithSelectedExpressions()
{
	IFacialAnimSequence* pSequence = 0;
	if (m_pContext)
		pSequence = m_pContext->GetSequence();

	_smart_ptr<IFacialAnimSequence> pNewSequence = 0;
	if (pSequence)
	{
		std::vector<bool> selectedChannels;
		selectedChannels.resize(pSequence->GetChannelCount());
		std::fill(selectedChannels.begin(), selectedChannels.end(), false);

		typedef std::vector<ChannelIndexPair> SortedChannelIndexMap;
		SortedChannelIndexMap sortedChannelIndexMap;
		sortedChannelIndexMap.resize(pSequence->GetChannelCount());
		for (int i = 0; i < pSequence->GetChannelCount(); ++i)
			sortedChannelIndexMap[i] = ChannelIndexPair(pSequence->GetChannel(i), i);
		std::sort(sortedChannelIndexMap.begin(), sortedChannelIndexMap.end());

		QTreeWidgetItemIterator selectedItemIt(&m_channelsCtrl, QTreeWidgetItemIterator::Selected);
		while (*selectedItemIt)
		{
			IFacialAnimChannel* pChannel = m_channelsCtrl.GetItemChannel(*selectedItemIt);
			if (pChannel)
			{
				const int index = (*stl::binary_find(sortedChannelIndexMap.begin(), sortedChannelIndexMap.end(), ChannelIndexPair(pChannel, 0))).index;
				selectedChannels[index] = true;
			}
			++selectedItemIt;
		}

		std::vector<bool> channelsToOutput(selectedChannels);

		for (size_t i = 0; i < channelsToOutput.size(); ++i)
		{
			for (IFacialAnimChannel* pChannel = pSequence->GetChannel(i); pChannel; pChannel = pChannel->GetParent())
			{
				int parentIndex = (*stl::binary_find(sortedChannelIndexMap.begin(), sortedChannelIndexMap.end(), ChannelIndexPair(pChannel, 0))).index;
				if (selectedChannels[parentIndex])
					channelsToOutput[i] = true;

				if (selectedChannels[i])
					channelsToOutput[parentIndex] = true;
			}
		}

		pNewSequence = GetISystem()->GetIAnimationSystem()->GetIFacialAnimation()->CreateSequence();
		std::vector<IFacialAnimChannel*> clones;
		clones.resize(channelsToOutput.size());
		std::fill(clones.begin(), clones.end(), static_cast<IFacialAnimChannel*>(0));
		for (size_t i = 0; i < channelsToOutput.size(); ++i)
		{
			if (channelsToOutput[i])
			{
				IFacialAnimChannel* pChannel = pSequence->GetChannel(i);
				IFacialAnimChannel* pNewChannel = 0;
				if (pChannel->IsGroup())
					pNewChannel = pNewSequence->CreateChannelGroup();
				else
					pNewChannel = pNewSequence->CreateChannel();

				pNewChannel->SetName(pChannel->GetName());
				pNewChannel->SetFlags(pChannel->GetFlags());
				pNewChannel->SetEffector(pChannel->GetEffector());

				ISplineInterpolator* pOriginalSpline = pChannel->GetLastInterpolator();
				ISplineInterpolator* pCloneSpline = pNewChannel->GetLastInterpolator();
				if (pOriginalSpline && pCloneSpline)
				{
					while (pCloneSpline->GetKeyCount())
						pCloneSpline->RemoveKey(0);
					for (int key = 0; key < pOriginalSpline->GetKeyCount(); ++key)
					{
						ISplineInterpolator::ValueType value;
						pOriginalSpline->GetKeyValue(key, value);
						int cloneKeyIndex = pCloneSpline->InsertKey(FacialEditorSnapTimeToFrame(pOriginalSpline->GetKeyTime(key)), value);
						pCloneSpline->SetKeyFlags(cloneKeyIndex, pOriginalSpline->GetKeyFlags(key));
						ISplineInterpolator::ValueType tin, tout;
						pOriginalSpline->GetKeyTangents(key, tin, tout);
						pCloneSpline->SetKeyTangents(cloneKeyIndex, tin, tout);
					}
				}

				clones[i] = pNewChannel;
			}
		}

		for (size_t i = 0; i < channelsToOutput.size(); ++i)
		{
			if (channelsToOutput[i])
			{
				IFacialAnimChannel* pChannel = pSequence->GetChannel(i);
				IFacialAnimChannel* pNewChannel = clones[i];

				if (pChannel->GetParent())
				{
					int parentIndex = (*stl::binary_find(sortedChannelIndexMap.begin(), sortedChannelIndexMap.end(), ChannelIndexPair(pChannel->GetParent(), 0))).index;
					pNewChannel->SetParent(clones[parentIndex]);
				}
			}
		}
	}

	return pNewSequence;
}

//////////////////////////////////////////////////////////////////////////
void CFacialSequenceDialog::OnEditorNotifyEvent(EEditorNotifyEvent event)
{
	switch (event)
	{
	case eNotify_OnIdleUpdate:
		Update();
		break;
	}
}

//////////////////////////////////////////////////////////////////////////
void CFacialSequenceDialog::OnAddSelectedEffector()
{
	if (!m_pContext || !m_pContext->pSelectedEffector)
		return;

	assert(m_pContext->pSelectedEffector);
	if (!m_pContext->pSelectedEffector)
		return;

	CUndo undo("Add Selected Effector");
	if (m_pContext)
		m_pContext->StoreSequenceUndo();

	IFacialAnimChannel* pChannel = m_pContext->GetSequence()->CreateChannel();
	pChannel->SetEffector(m_pContext->pSelectedEffector);
	if (m_pCurrent && m_pCurrent->IsGroup())
		pChannel->SetParent(m_pCurrent);
	m_pContext->bSequenceModfied = true;
	m_pContext->SendEvent(EFD_EVENT_SEQUENCE_CHANGE, 0);
	SelectChannel(pChannel, true);
}

//////////////////////////////////////////////////////////////////////////
void CFacialSequenceDialog::OnNewFolder()
{
	if (!m_pContext)
		return;

	QStringDialog dlg("New Folder Name");
	if (dlg.exec() == QDialog::Accepted)
	{
		CUndo undo("Add New Folder");
		if (m_pContext)
			m_pContext->StoreSequenceUndo();

		IFacialAnimChannel* pChannel = m_pContext->GetSequence()->CreateChannelGroup();
		pChannel->SetName(dlg.GetString());
		if (m_pCurrent && m_pCurrent->IsGroup())
			pChannel->SetParent(m_pCurrent);
		m_pContext->bSequenceModfied = true;
		m_pContext->SendEvent(EFD_EVENT_SEQUENCE_CHANGE, 0);
		SelectChannel(pChannel, true);
	}
}

//////////////////////////////////////////////////////////////////////////
void CFacialSequenceDialog::OnRenameFolder()
{
	if (!m_pCurrent)
		return;

	QStringDialog dlg("Change Folder Name");
	dlg.SetString(m_pCurrent->GetName());
	if (dlg.exec() == QDialog::Accepted)
	{
		CUndo undo("Rename Folder");
		if (m_pContext)
			m_pContext->StoreSequenceUndo();

		m_pContext->bSequenceModfied = true;
		m_pCurrent->SetName(dlg.GetString());
		m_pContext->SendEvent(EFD_EVENT_SEQUENCE_CHANGE, 0);
	}
}

//////////////////////////////////////////////////////////////////////////
void CFacialSequenceDialog::OnRemoveSelected()
{
	if (!m_pContext)
		return;

	CUndo undo("Remove Channel");
	if (m_pContext)
		m_pContext->StoreSequenceUndo();

	std::vector<std::pair<int, IFacialAnimChannel*>> channelsToRemove;
	for (QTreeWidgetItem* pItem : m_channelsCtrl.selectedItems())
	{
		IFacialAnimChannel* pChannel = m_channelsCtrl.GetItemChannel(pItem);
		if (pChannel)
		{
			int depth = 0;
			for (QTreeWidgetItem* pParent = pItem->parent(); pParent; pParent = pParent->parent())
				++depth;
			channelsToRemove.emplace_back(depth, pChannel);
		}
	}
	std::sort(channelsToRemove.begin(), channelsToRemove.end(), [](const auto& lhs, const auto& rhs) { return lhs.first > rhs.first; });
	for (const auto& entry : channelsToRemove)
		m_pContext->GetSequence()->RemoveChannel(entry.second);
	if (!channelsToRemove.empty())
		m_pContext->bSequenceModfied = true;
	m_channelsCtrl.Reload();
	SelectChannel(0, false);
	m_pContext->SendEvent(EFD_EVENT_SEQUENCE_CHANGE, 0);
}

//////////////////////////////////////////////////////////////////////////
void CFacialSequenceDialog::SelectChannel(IFacialAnimChannel* pChannel, bool bExclusive)
{
	m_channelsCtrl.SelectChannel(pChannel, bExclusive);
}

//////////////////////////////////////////////////////////////////////////
void CFacialSequenceDialog::SelectChannels(int numChannels, IFacialAnimChannel** ppChannels, bool bExclusive)
{
	bool bClearedSelection = false;
	if (bExclusive)
	{
		SelectChannel(0, true);
		bClearedSelection = true;
	}
	for (int channelIndex = 0; channelIndex < numChannels; ++channelIndex)
	{
		IFacialAnimChannel* pChannel = (ppChannels ? ppChannels[channelIndex] : 0);
		if (pChannel)
		{
			m_channelsCtrl.SelectChannel(pChannel, bExclusive && !bClearedSelection);
			bClearedSelection = bExclusive;
		}
	}
}

//////////////////////////////////////////////////////////////////////////
void CFacialSequenceDialog::OnSelectionChange()
{
	m_splineCtrl.RemoveAllSplines();

	// Set all items to be black, in case they were colour-coded before.
	QTreeWidgetItemIterator itemIt(&m_channelsCtrl);
	while (*itemIt)
	{
		(*itemIt)->setForeground(0, Qt::black);
		++itemIt;
	}

	m_channelsCtrl.m_selectedChannelIDs.clear();
	for (QTreeWidgetItem* pItem : m_channelsCtrl.selectedItems())
	{
		IFacialAnimChannel* pChannel = m_channelsCtrl.GetItemChannel(pItem);
		m_channelsCtrl.m_selectedChannelIDs.push_back(pChannel ? CreateIDForChannel(pChannel) : string());
	}

	static const QColor colours[] = {
		QColor(255, 0,   0),
		QColor(0,   255, 0),
		QColor(0,   0,   255),
		QColor(255, 0,   255),
		QColor(0,   255, 255)
	};
	enum {NUM_COLOURS = sizeof(colours) / sizeof(colours[0])};

	// Update selection.
	IFacialAnimChannel* pSelectedChannel = 0;
	int colourIndex = 0;
	m_pContext->ClearHighlightedChannels();
	std::function<void(QTreeWidgetItem*)> addSelectedItem = [&](QTreeWidgetItem* pItem)
	{
		IFacialAnimChannel* pChannel = m_channelsCtrl.GetItemChannel(pItem);
		if (pChannel && pChannel->GetLastInterpolator())
		{
			if (!pSelectedChannel)
				pSelectedChannel = pChannel;
			m_pContext->AddHighlightedChannel(pChannel);

			// Add the spline with the colour code.
			m_splineCtrl.AddSpline(pChannel->GetLastInterpolator(), (pChannel->GetInterpolatorCount() > 1 ? pChannel->GetInterpolator(0) : 0), colours[colourIndex]);
			pItem->setForeground(0, colours[colourIndex]);
			colourIndex = (colourIndex + 1) % NUM_COLOURS;
		}
		for (int childIndex = 0; childIndex < pItem->childCount(); ++childIndex)
			addSelectedItem(pItem->child(childIndex));
	};
	for (QTreeWidgetItem* pItem : m_channelsCtrl.selectedItems())
		addSelectedItem(pItem);

	m_pContext->SelectChannel(pSelectedChannel);
}

//////////////////////////////////////////////////////////////////////////
void CFacialSequenceDialog::OnWaveCtrlTimeChange()
{
	float fTime = m_waveCtrl.GetTimeMarker();
	if (m_pContext)
		m_pContext->SetSequenceTime(fTime);

	// Send a special facial event to redraw preview window to make preview smooth.
	if (m_pContext)
		m_pContext->SendEvent(EFD_EVENT_REDRAW_PREVIEW);

	m_splineCtrl.SetTimeMarker(fTime);
	m_splineCtrl.RedrawWindow();
	if (m_waveCtrl)
		m_waveCtrl.RedrawWindow();
	m_phonemesCtrl.repaint();
}

//////////////////////////////////////////////////////////////////////////
void CFacialSequenceDialog::SyncZoom()
{
	const Range visibleRange = m_splineCtrl.GetVisibleTimeRange();
	const float visibleDuration = max(visibleRange.end - visibleRange.start, 0.001f);
	const Vec2 waveZoom = m_waveCtrl.GetZoom();
	const Vec2 waveOrigin = m_waveCtrl.GetScrollOffset();
	const float pixelsPerSecond = max(1, m_waveCtrl.width()) / visibleDuration;
	m_waveCtrl.SetZoom(Vec2(pixelsPerSecond, waveZoom.y));
	m_waveCtrl.SetScrollOffset(Vec2(visibleRange.start, waveOrigin.y));
	m_phonemesCtrl.SetZoom(pixelsPerSecond / 1000.0f);
	m_phonemesCtrl.SetScrollOffset(visibleRange.start * 1000.0f);
}

//////////////////////////////////////////////////////////////////////////
void CFacialSequenceDialog::OnSplineTimeChange(float fTime)
{
	if (m_pContext)
		m_pContext->SetSequenceTime(fTime);

	// Send a special facial event to redraw preview window to make preview smooth.
	if (m_pContext)
		m_pContext->SendEvent(EFD_EVENT_REDRAW_PREVIEW);

	m_splineCtrl.RedrawWindow();
	if (m_waveCtrl)
		m_waveCtrl.RedrawWindow();
	m_phonemesCtrl.repaint();

}

//////////////////////////////////////////////////////////////////////////
void CFacialSequenceDialog::OnWaveScrollZoom()
{
	//m_splineCtrl.SetZoom( m_waveCtrl.GetZoom() );
	//m_splineCtrl.SetScrollOffset( m_waveCtrl.GetScrollOffset() );
}

//////////////////////////////////////////////////////////////////////////
void CFacialSequenceDialog::OnSplineChange()
{
	if (m_pContext)
	{
		m_pContext->bSequenceModfied = true;

		CScopedVariableSetter<bool> variableSetter(m_bIgnoreSplineChangeEvents, true);

		m_pContext->SendEvent(EFD_EVENT_SPLINE_CHANGE);
	}
}

//////////////////////////////////////////////////////////////////////////
void CFacialSequenceDialog::OnSplineBeginChange()
{
	if (m_pContext)
	{
		m_pContext->StopPreviewingEffector();
		m_pContext->StoreSequenceUndo();
	}
}

//////////////////////////////////////////////////////////////////////////
void CFacialSequenceDialog::OnSplineCmd(unsigned cmd)
{
	m_splineCtrl.OnUserCommand(cmd);
}

//////////////////////////////////////////////////////////////////////////
void CFacialSequenceDialog::OnPlay()
{
	if (m_pContext)
		m_pContext->PlaySequence(!m_pContext->IsPlayingSequence());
	if (m_pPlayAction && m_pContext)
		m_pPlayAction->setChecked(m_pContext->IsPlayingSequence());
}

//////////////////////////////////////////////////////////////////////////
void CFacialSequenceDialog::OnStop()
{
	if (m_pContext && m_pContext->GetSequence())
	{
		if (m_waveCtrl)
			m_waveCtrl.StopPlayback();

		m_pContext->PlaySequence(false);
		m_pContext->SetSequenceTime(m_pContext->GetSequence()->GetTimeRange().start);
	}
}

//////////////////////////////////////////////////////////////////////////
void CFacialSequenceDialog::OnFacialEdEvent(EFacialEdEvent event, IFacialEffector* pEffector, int nChannelCount, IFacialAnimChannel** ppChannels)
{
	if (!m_pContext)
		return;

	IFacialAnimSequence* pSequence = m_pContext->GetSequence();
	if (!pSequence)
		return;

	switch (event)
	{
	case EFD_EVENT_SEQUENCE_LOAD:
		{
			m_splineCtrl.FitSplineToViewWidth();
			m_splineCtrl.FitSplineToViewHeight();
		}
		break;
	case EFD_EVENT_SEQUENCE_UNDO:
	case EFD_EVENT_SEQUENCE_CHANGE:
		{
			m_channelsCtrl.Reload();
			OnSelectionChange();

			Range r = pSequence->GetTimeRange();
			m_splineCtrl.SetTimeRange(r);
			if (m_waveCtrl)
			{
				m_waveCtrl.SetTimeRange(r);
				ReloadWaveCtrlSounds();
			}
			OnSelectionChange();
			OnSoundChanged();
			OnTimeChanged();
			break;
		}
	case EFD_EVENT_SEQUENCE_TIME_RANGE_CHANGE:
		{
			Range r = pSequence->GetTimeRange();
			m_splineCtrl.SetTimeRange(r);
			if (m_waveCtrl)
			{
				m_waveCtrl.SetTimeRange(r);
			}
		}
		break;

	case EFD_EVENT_SEQUENCE_TIMES_CHANGE:
		{
			if (m_waveCtrl)
				ReloadWaveCtrlSounds();
			ReloadPhonemeCtrl();
		}
		break;
	case EFD_EVENT_SEQUENCE_TIME:
		OnTimeChanged();
		break;
	case EFD_EVENT_SOUND_CHANGE:
		OnSoundChanged();
		break;
	case EFD_EVENT_SPLINE_CHANGE_CURRENT:
		m_splineCtrl.RedrawWindowAroundMarker();
		break;
	case EFD_EVENT_SPLINE_CHANGE:
		if (!m_bIgnoreSplineChangeEvents)
			m_splineCtrl.SplinesChanged();
		break;
	case EFD_EVENT_START_CHANGING_SPLINES:
		SelectChannels(nChannelCount, ppChannels, false);
		break;
	case EFD_SPLINES_NEED_ACTIVATING:
		SelectChannels(nChannelCount, ppChannels, true);
		break;
	case EFD_EVENT_SEQUENCE_PLAY_OR_STOP:
		{
			if (m_waveCtrl && m_pContext->IsPlayingSequence())
				m_waveCtrl.StartPlayback();
			else if (m_waveCtrl)
				m_waveCtrl.PausePlayback();
			break;
		}
	}
}

//////////////////////////////////////////////////////////////////////////
void CFacialSequenceDialog::OnTimeChanged()
{
	IFacialAnimSequence* pSequence = m_pContext->GetSequence();
	if (!pSequence)
		return;

	float fCurrentTime = (m_pContext ? m_pContext->GetSequenceTime() : 0.0f);

	m_splineCtrl.SetTimeMarker(fCurrentTime);
	if (m_waveCtrl && m_waveCtrl.GetTimeMarker() != fCurrentTime)
		m_waveCtrl.SetTimeMarker(fCurrentTime);

	m_phonemesCtrl.SetTimeMarker(fCurrentTime);
	if (m_pTimeEdit)
	{
		string timestr;
		int nmsec = fCurrentTime * 1000.0f;
		int nsec = nmsec / 1000;
		int mins = nsec / 60;
		int sec = nsec % 60;
		int ms = nmsec % 1000;
		timestr.Format("%02d:%02d.%03d", mins, sec, ms);
		m_pTimeEdit->setText(QString::fromUtf8(timestr.c_str()));
	}
	if (m_pFrameEdit)
	{
		string frameString;
		frameString.Format("%03d", int(fCurrentTime * FACIAL_EDITOR_FPS));
		m_pFrameEdit->setText(QString::fromUtf8(frameString.c_str()));
	}
}

//////////////////////////////////////////////////////////////////////////
void CFacialSequenceDialog::OnSoundChanged()
{
	ReloadPhonemeCtrl();

	IFacialAnimSequence* pSequence = m_pContext->GetSequence();
	if (!pSequence)
		return;

	if (m_waveCtrl)
	{
		ReloadWaveCtrlSounds();

		if (pSequence->GetFlags() & IFacialAnimSequence::FLAG_RANGE_FROM_SOUND)
		{
			Range r;
			r.Set(0, m_waveCtrl.CalculateTimeRange());
			pSequence->SetTimeRange(r);
		}
	}
}

//////////////////////////////////////////////////////////////////////////
void CFacialSequenceDialog::OnSequenceProperties()
{
	if (!m_pContext || !m_pContext->GetSequence())
		return;
	CFacialSequencePropertiesDialog dlg(this);
	Range timeRange = m_pContext->GetSequence()->GetTimeRange();
	dlg.timeRange = timeRange;
	dlg.bRangeFromSound = m_pContext->GetSequence()->GetFlags() & IFacialAnimSequence::FLAG_RANGE_FROM_SOUND;
	if (dlg.DoModal() == IDOK)
	{
		CUndo undo("Set Sequence Properties");
		if (m_pContext)
			m_pContext->StoreSequenceUndo();

		if (dlg.bRangeFromSound)
		{
			m_pContext->GetSequence()->SetFlags(m_pContext->GetSequence()->GetFlags() | IFacialAnimSequence::FLAG_RANGE_FROM_SOUND);
			dlg.timeRange.Set(0, m_waveCtrl.CalculateTimeRange());
		}
		else
		{
			m_pContext->GetSequence()->SetFlags(m_pContext->GetSequence()->GetFlags() & ~IFacialAnimSequence::FLAG_RANGE_FROM_SOUND);
		}
		m_pContext->GetSequence()->SetTimeRange(dlg.timeRange);
		m_pContext->SendEvent(EFD_EVENT_SEQUENCE_CHANGE);
		m_splineCtrl.RedrawWindow();
	}
}

//////////////////////////////////////////////////////////////////////////
void CFacialSequenceDialog::OnSpeedChange()
{
	m_waveCtrl.SetPlaybackSpeed(min(1.0f, max(0.0f, ReadPlaybackSpeedFromToolbar())));
	DisplayPlaybackSpeedInToolbar();
}

//////////////////////////////////////////////////////////////////////////
void CFacialSequenceDialog::OnFrameChange()
{
	if (m_pContext)
		m_pContext->SetSequenceTime(ReadFrameFromToolbar());
}

//////////////////////////////////////////////////////////////////////////
void CFacialSequenceDialog::OnZeroAll()
{
	m_splineCtrl.ZeroAll();
	if (m_pContext)
		m_pContext->StopPreviewingEffector();
	m_pContext->SendEvent(EFD_EVENT_SPLINE_CHANGE);
}

//////////////////////////////////////////////////////////////////////////
void CFacialSequenceDialog::OnKeyAll()
{
	m_splineCtrl.KeyAll();
	m_pContext->SendEvent(EFD_EVENT_SPLINE_CHANGE);
}

//////////////////////////////////////////////////////////////////////////
void CFacialSequenceDialog::OnSkeletonAnim()
{
	if (m_pContext)
		m_pContext->SetAnimateSkeleton(!m_pContext->GetAnimateSkeleton());
	UpdateSkeletonAnimationStatus();
}

//////////////////////////////////////////////////////////////////////////
void CFacialSequenceDialog::OnCameraAnim()
{
	if (m_pContext)
		m_pContext->SetAnimateCamera(!m_pContext->GetAnimateCamera());
	UpdateCameraAnimationStatus();
}

//////////////////////////////////////////////////////////////////////////
void CFacialSequenceDialog::OnOverlapSounds()
{
	if (m_pContext)
		m_pContext->SetOverlapSounds(!m_pContext->GetOverlapSounds());
	UpdateOverlapSoundStatus();
}

//////////////////////////////////////////////////////////////////////////
void CFacialSequenceDialog::OnControlAmplitude()
{
	m_splineCtrl.SetControlAmplitude(!m_splineCtrl.GetControlAmplitude());
	UpdateControlAmplitudeStatus();
}

//////////////////////////////////////////////////////////////////////////
void CFacialSequenceDialog::OnSmoothSplineSigmaChange()
{
	m_fSmoothingSigma = min(100.0f, max(0.000001f, ReadSmoothSigmaFromToolbar()));
	UpdateSmoothSplineSigma();
}

//////////////////////////////////////////////////////////////////////////
void CFacialSequenceDialog::OnKeyCleanupErrorMaxChange()
{
	m_fKeyCleanupThreshold = min(1.0f, max(0.0f, ReadKeyCleanupErrorMaxFromToolbar()));
	UpdateKeyCleanupErrorMax();
}

//////////////////////////////////////////////////////////////////////////
void CFacialSequenceDialog::OnRemoveNoiseSigmaChange()
{
	m_fNoiseThreshold = min(100.0f, max(0.0000001f, ReadRemoveNoiseSigmaFromToolbar()));
	UpdateRemoveNoiseSigma();
}

//////////////////////////////////////////////////////////////////////////
float CFacialSequenceDialog::ReadSmoothSigmaFromToolbar()
{
	float value = m_fSmoothingSigma;
	if (m_pSmoothValueEdit)
	{
		const QByteArray text = m_pSmoothValueEdit->text().toUtf8();
		const char* buf = text.constData();
		char* end;
		double sigma = strtod(buf, &end);
		if (buf != end)
			value = sigma;
	}
	return value;
}

//////////////////////////////////////////////////////////////////////////
float CFacialSequenceDialog::ReadKeyCleanupErrorMaxFromToolbar()
{
	float value = m_fKeyCleanupThreshold;
	if (m_pCleanupKeysValueEdit)
	{
		const QByteArray text = m_pCleanupKeysValueEdit->text().toUtf8();
		const char* buf = text.constData();
		char* end;
		double sigma = strtod(buf, &end);
		if (buf != end)
			value = sigma;
	}
	return value;
}

//////////////////////////////////////////////////////////////////////////
float CFacialSequenceDialog::ReadRemoveNoiseSigmaFromToolbar()
{
	float value = m_fNoiseThreshold;
	if (m_pRemoveNoiseValueEdit)
	{
		const QByteArray text = m_pRemoveNoiseValueEdit->text().toUtf8();
		const char* buf = text.constData();
		char* end;
		double sigma = strtod(buf, &end);
		if (buf != end)
			value = sigma;
	}
	return value;
}

//////////////////////////////////////////////////////////////////////////
void CFacialSequenceDialog::OnPhonemesBeforeChange()
{
}

//////////////////////////////////////////////////////////////////////////
void CFacialSequenceDialog::OnPhonemesChange()
{
	if (!m_pContext)
		return;

	IFacialAnimSequence* pSequence = m_pContext->GetSequence();
	if (!pSequence)
		return;

	m_pContext->bSequenceModfied = true;

	for (int soundEntryIndex = 0, soundEntryCount = pSequence->GetSoundEntryCount(); soundEntryIndex < soundEntryCount; ++soundEntryIndex)
	{
		IFacialAnimSoundEntry* pSoundEntry = pSequence->GetSoundEntry(soundEntryIndex);
		IFacialSentence* pSentence = (pSoundEntry ? pSoundEntry->GetSentence() : 0);
		if (!pSentence)
			continue;

		pSentence->ClearAllPhonemes();

		for (int i = 0; i < m_phonemesCtrl.GetPhonemeCount(soundEntryIndex); i++)
		{
			CPhonemesCtrl::Phoneme& ctrlPh = m_phonemesCtrl.GetPhoneme(soundEntryIndex, i);
			IFacialSentence::Phoneme ph;
			cry_strcpy(ph.phoneme, ctrlPh.sPhoneme);
			ph.time = ctrlPh.time0;
			ph.endtime = ctrlPh.time1;
			ph.intensity = ctrlPh.intensity;
			pSentence->AddPhoneme(ph);
		}
	}
}

//////////////////////////////////////////////////////////////////////////
void CFacialSequenceDialog::OnPhonemesPreview()
{
	if (!m_pContext || !m_pContext->pLibrary)
		return;

	const char* phoneme = m_phonemesCtrl.GetMouseOverPhoneme();
	if (phoneme && *phoneme)
	{
		IFacialEffector* pPhonemeEffector = m_pContext->pLibrary->Find(phoneme);
		m_pContext->PreviewEffector(pPhonemeEffector);
	}
	else
	{
		m_pContext->StopPreviewingEffector();
	}

	if (m_pContext)
		m_pContext->SendEvent(EFD_EVENT_REDRAW_PREVIEW);
}

//////////////////////////////////////////////////////////////////////////
void CFacialSequenceDialog::OnPhonemesBake()
{
	CUndo undo("Remove Channel");
	if (m_pContext)
		m_pContext->StoreSequenceUndo();

	// Add a channel for each phoneme.
	ISystem* pSystem = GetISystem();
	ICharacterManager* pCharManager = (pSystem ? pSystem->GetIAnimationSystem() : 0);
	IFacialAnimation* pFacialAnimation = (pCharManager ? pCharManager->GetIFacialAnimation() : 0);
	IPhonemeLibrary* pPhonemeLib = (pFacialAnimation ? pFacialAnimation->GetPhonemeLibrary() : 0);
	IFacialAnimSequence* pSequence = (m_pContext ? m_pContext->GetSequence() : 0);

	IFacialAnimChannel* pBakedGroup = GetBakedLipSyncGroup();
	std::set<string> existingPhonemes;
	for (int i = 0; i < pSequence->GetChannelCount(); i++)
	{
		IFacialAnimChannel* pChannel = pSequence->GetChannel(i);
		if (pChannel && pChannel->GetParent() == pBakedGroup)
			existingPhonemes.insert(pChannel->GetEffectorName());
	}

	std::vector<string> phonemeNames;
	for (int phonemeIndex = 0, phonemeCount = (pPhonemeLib ? pPhonemeLib->GetPhonemeCount() : 0); phonemeIndex < phonemeCount; ++phonemeIndex)
	{
		SPhonemeInfo phonemeInfo;
		if (pPhonemeLib->GetPhonemeInfo(phonemeIndex, phonemeInfo))
			phonemeNames.push_back(phonemeInfo.ASCII);
	}

	IFacialEffectorsLibrary* pEffectorLib = (m_pContext ? m_pContext->pLibrary : 0);
	std::vector<IFacialAnimChannel*> phonemes;
	typedef std::map<string, int, stl::less_stricmp<const char*>> PhonemeChannelMap;
	PhonemeChannelMap phonemeChannelMap;
	for (int phonemeIndex = 0, phonemeCount = int(phonemeNames.size()); phonemeIndex < phonemeCount; ++phonemeIndex)
	{
		IFacialEffector* pEffector = (pEffectorLib ? pEffectorLib->Find(phonemeNames[phonemeIndex].c_str()) : 0);
		IFacialAnimChannel* pChannel = (pEffector && pSequence ? pSequence->CreateChannel() : 0);
		if (pChannel)
		{
			ISplineInterpolator* pSpline = pChannel->GetLastInterpolator();
			while (pSpline && pSpline->GetKeyCount())
				pSpline->RemoveKey(0);
			pChannel->SetEffector(pEffector);
			pChannel->SetParent(pBakedGroup);
			phonemeChannelMap.insert(std::make_pair(phonemeNames[phonemeIndex], int(phonemes.size())));
		}
		phonemes.push_back(pChannel);
	}

	// Loop through each frame, baking out a key for each phoneme.
	IFacialAnimChannel* pPhonemeStrengthChannel = 0;
	for (int i = 0; i < pSequence->GetChannelCount(); i++)
	{
		IFacialAnimChannel* pChannel = pSequence->GetChannel(i);
		if (pChannel && (pChannel->GetFlags() & IFacialAnimChannel::FLAG_PHONEME_STRENGTH))
			pPhonemeStrengthChannel = pChannel;
	}

	int frameCount = (m_pContext ? int(m_pContext->GetTimelineLength() * FACIAL_EDITOR_FPS) : 0);
	for (int frameIndex = 0; frameIndex < frameCount; ++frameIndex)
	{
		float time = float(frameIndex) / FACIAL_EDITOR_FPS;

		float phonemeStrength = 0.0f;
		for (int splineIndex = 0, splineCount = (pPhonemeStrengthChannel ? pPhonemeStrengthChannel->GetInterpolatorCount() : 0); splineIndex < splineCount; ++splineIndex)
		{
			ISplineInterpolator* pSpline = (pPhonemeStrengthChannel ? pPhonemeStrengthChannel->GetInterpolator(splineIndex) : 0);
			float val = 0.0f;
			if (pSpline)
				pSpline->InterpolateFloat(time, val);
			phonemeStrength += val;
		}
		phonemeStrength = min(1.0f, max(-1.0f, phonemeStrength));
		if (!pPhonemeStrengthChannel)
			phonemeStrength = 1.0f;

		std::vector<int> lastKeyedFrames(phonemeNames.size());
		std::fill(lastKeyedFrames.begin(), lastKeyedFrames.end(), -1);
		for (int soundEntryIndex = 0, soundEntryCount = (pSequence ? pSequence->GetSoundEntryCount() : 0); soundEntryIndex < soundEntryCount; ++soundEntryIndex)
		{
			IFacialAnimSoundEntry* pSoundEntry = (pSequence ? pSequence->GetSoundEntry(soundEntryIndex) : 0);
			IFacialSentence* pSentence = (pSoundEntry ? pSoundEntry->GetSentence() : 0);
			float sentenceStart = (pSoundEntry ? pSoundEntry->GetStartTime() : -1.0f);
			float sentenceEnd = sentenceStart + m_waveCtrl.GetWaveformLength(soundEntryIndex);
			if (time >= sentenceStart && time < sentenceEnd)
			{
				IFacialSentence::ChannelSample samples[1000];
				enum {MAX_SAMPLES = sizeof(samples) / sizeof(samples[0])};
				int sampleCount = pSentence->Evaluate(time - sentenceStart, phonemeStrength, MAX_SAMPLES, samples);
				sampleCount = min(sampleCount, int(MAX_SAMPLES));

				for (int sampleIndex = 0; sampleIndex < sampleCount; ++sampleIndex)
				{
					PhonemeChannelMap::iterator mapPosition = phonemeChannelMap.find(samples[sampleIndex].phoneme);
					int channelIndex = (mapPosition != phonemeChannelMap.end() ? (*mapPosition).second : -1);
					IFacialAnimChannel* pChannel = (channelIndex >= 0 ? phonemes[channelIndex] : 0);
					ISplineInterpolator* pSpline = (pChannel ? pChannel->GetLastInterpolator() : 0);
					if (pSpline)
					{
						pSpline->InsertKeyFloat(time, samples[sampleIndex].strength);
						lastKeyedFrames[channelIndex] = frameIndex;
					}
				}
			}
		}

		for (int phonemeIndex = 0, phonemeCount = int(phonemeNames.size()); phonemeIndex < phonemeCount; ++phonemeIndex)
		{
			if (lastKeyedFrames[phonemeIndex] < frameIndex)
			{
				IFacialAnimChannel* pChannel = phonemes[phonemeIndex];
				ISplineInterpolator* pSpline = (pChannel ? pChannel->GetLastInterpolator() : 0);
				if (pSpline)
					pSpline->InsertKeyFloat(time, 0.0f);
				lastKeyedFrames[phonemeIndex] = frameIndex;
			}
		}
	}

	// Send notifications.
	m_pContext->bSequenceModfied = true;
	m_pContext->SendEvent(EFD_EVENT_SEQUENCE_CHANGE, 0);
}

//////////////////////////////////////////////////////////////////////////
void CFacialSequenceDialog::OnPhonemesClear()
{
	CUndo undo("Remove Channel");
	if (m_pContext)
		m_pContext->StoreSequenceUndo();

	IFacialAnimSequence* pSequence = (m_pContext ? m_pContext->GetSequence() : 0);
	for (int soundEntryIndex = 0, soundEntryCount = (pSequence ? pSequence->GetSoundEntryCount() : 0); soundEntryIndex < soundEntryCount; ++soundEntryIndex)
	{
		IFacialSentence* pSentence = (pSequence ? pSequence->GetSoundEntry(soundEntryIndex)->GetSentence() : 0);
		if (pSentence)
		{
			pSentence->SetText("");
			pSentence->ClearAllWords();
			pSentence->ClearAllPhonemes();
		}
		m_waveCtrl.SetWaveformTextString(soundEntryIndex, "");
	}

	ReloadPhonemeCtrl();

	m_pContext->SendEvent(EFD_EVENT_SEQUENCE_CHANGE, 0);
}

//////////////////////////////////////////////////////////////////////////
void CFacialSequenceDialog::ReloadPhonemeCtrl()
{
	while (m_phonemesCtrl.GetSentenceCount())
		m_phonemesCtrl.DeleteSentence(0);

	IFacialAnimSequence* pSequence = m_pContext->GetSequence();
	if (!pSequence)
		return;

	for (int soundEntryIndex = 0, soundEntryCount = pSequence->GetSoundEntryCount(); soundEntryIndex < soundEntryCount; ++soundEntryIndex)
	{
		IFacialAnimSoundEntry* pSoundEntry = (pSequence ? pSequence->GetSoundEntry(soundEntryIndex) : 0);
		IFacialSentence* pSentence = (pSoundEntry ? pSoundEntry->GetSentence() : 0);
		if (!pSentence)
			continue;

		int sentenceIndex = m_phonemesCtrl.AddSentence();
		float startTime = (pSoundEntry ? pSoundEntry->GetStartTime() : 0.0f);
		float endTime = startTime + m_waveCtrl.GetWaveformLength(soundEntryIndex);
		m_phonemesCtrl.SetSentenceStartTime(sentenceIndex, startTime);
		m_phonemesCtrl.SetSentenceEndTime(sentenceIndex, endTime);

		int i;

		int nWords = pSentence->GetWordCount();
		for (i = 0; i < nWords; i++)
		{
			IFacialSentence::Word w;
			if (pSentence->GetWord(i, w))
			{
				CPhonemesCtrl::Word ctrlWord;
				ctrlWord.text = QString::fromUtf8(w.sWord);
				ctrlWord.time0 = w.startTime;
				ctrlWord.time1 = w.endTime;
				m_phonemesCtrl.AddWord(sentenceIndex, ctrlWord);
			}
		}

		int nPhonemes = pSentence->GetPhonemeCount();
		for (i = 0; i < nPhonemes; i++)
		{
			IFacialSentence::Phoneme ph;
			if (pSentence->GetPhoneme(i, ph))
			{
				CPhonemesCtrl::Phoneme ctrlPh;
				cry_strcpy(ctrlPh.sPhoneme, ph.phoneme);
				ctrlPh.time0 = ph.time;
				ctrlPh.time1 = ph.endtime;
				ctrlPh.intensity = ph.intensity;
				m_phonemesCtrl.AddPhoneme(sentenceIndex, ctrlPh);
			}
		}
	}

	m_phonemesCtrl.UpdatePhonemeLengths();
}

//////////////////////////////////////////////////////////////////////////
void CFacialSequenceDialog::LipSync(int waveformIndex)
{
	IFacialAnimSequence* pSequence = m_pContext->GetSequence();
	if (!pSequence)
		return;

	if (waveformIndex < 0 || waveformIndex > pSequence->GetSoundEntryCount())
		return;

	IFacialSentence* pSentence = (pSequence && pSequence->GetSoundEntryCount() ? pSequence->GetSoundEntry(waveformIndex)->GetSentence() : 0);
	if (!pSentence)
		return;

	string wavFile = (pSequence && pSequence->GetSoundEntryCount() ? pSequence->GetSoundEntry(waveformIndex)->GetSoundFile() : "");
	if (wavFile.empty())
		return;
	wavFile = PathUtil::GamePathToCryPakPath(wavFile);

	CMultiLineStringDlg dlg("Enter Text for Lipsync", this);
	dlg.SetString(pSentence->GetText());
	if (dlg.DoModal() != IDOK)
		return;
	const string text = dlg.GetString();

	CUndo undo("LipSync");
	if (m_pContext)
		m_pContext->StoreSequenceUndo();

	if (m_waveCtrl)
		m_waveCtrl.SetWaveformTextString(waveformIndex, text);

	QApplication::setOverrideCursor(Qt::WaitCursor);
	const bool extractionSucceeded = DoPhonemeExtraction(wavFile, text, pSequence, waveformIndex);
	QApplication::restoreOverrideCursor();

	if (extractionSucceeded)
		m_pContext->bSequenceModfied = true;
	ReloadPhonemeCtrl();
}

//////////////////////////////////////////////////////////////////////////
void CFacialSequenceDialog::RemoveSoundEntry(int waveformIndex)
{
	IFacialAnimSequence* pSequence = (m_pContext ? m_pContext->GetSequence() : 0);
	if (m_pContext && pSequence)
	{
		{
			CUndo undo("Remove Sound");
			m_pContext->StoreSequenceUndo();

			pSequence->DeleteSoundEntry(waveformIndex);

			m_pContext->bSequenceModfied = true;
		}

		m_pContext->SendEvent(EFD_EVENT_SOUND_CHANGE, 0);
	}
}

//////////////////////////////////////////////////////////////////////////
void CFacialSequenceDialog::ClearAllSoundEntries()
{
	IFacialAnimSequence* pSequence = (m_pContext ? m_pContext->GetSequence() : 0);
	if (m_pContext && pSequence)
	{
		{
			CUndo undo("Clear All Sounds");
			m_pContext->StoreSequenceUndo();

			while (pSequence->GetSoundEntryCount() > 0)
				pSequence->DeleteSoundEntry(0);
		}

		m_pContext->bSequenceModfied = true;

		m_pContext->SendEvent(EFD_EVENT_SOUND_CHANGE, 0);
	}
}

//////////////////////////////////////////////////////////////////////////
bool CFacialSequenceDialog::DoPhonemeExtraction(const string& wavFile, const string& text, IFacialAnimSequence* pSequence, int soundEntryIndex)
{
	IFacialSentence* pSentence = (pSequence && pSequence->GetSoundEntryCount() ? pSequence->GetSoundEntry(soundEntryIndex)->GetSentence() : 0);
	if (!pSentence)
		return false;

	ILipSyncPhonemeRecognizer::SSentance* pOuSentenece;
	CPhonemesAnalyzer analyzer;

	// First try extracting phonemes using the text that has been passed in.
	bool extractedPhonemes = false;
	string phonemeText;
	if (analyzer.Analyze(wavFile.c_str(), text.c_str(), &pOuSentenece))
	{
		extractedPhonemes = true;
		phonemeText = text;
	}
	else
	{
		CryLogAlways("Phoneme Extraction failed for file \"%s\"", wavFile.c_str());
		CryLogAlways("  Used text was \"%s\"", text.c_str());
		CryLogAlways("  Error message was \"%s\"", analyzer.GetLastError());
	}

	// If that failed, attempt to generate phonemes without the text.
	if (!extractedPhonemes)
	{
		if (analyzer.Analyze(wavFile.c_str(), "", &pOuSentenece))
		{
			extractedPhonemes = true;
			phonemeText = "";
			CryLogAlways("  Successfully extracted phonemes using empty text");
		}
		else
		{
			CryLogAlways("  Also failed when using empty text: \"%s\"", analyzer.GetLastError());
		}
	}

	// If we still haven't been able to generate phonemes, fail.
	if (!extractedPhonemes)
		return false;

	pSentence->SetText(phonemeText.c_str());

	pSentence->ClearAllPhonemes();
	for (int w = 0; w < (int)pOuSentenece->nWordCount; w++)
	{
		ILipSyncPhonemeRecognizer::SWord& outWord = (pOuSentenece->pWords[w]);

		IFacialSentence::Word wrd;
		wrd.startTime = outWord.startTime;
		wrd.endTime = outWord.endTime;
		wrd.sWord = outWord.sWord;

		pSentence->AddWord(wrd);
	}
	for (int p = 0; p < pOuSentenece->nPhonemeCount; p++)
	{
		ILipSyncPhonemeRecognizer::SPhoneme& outPhoneme = pOuSentenece->pPhonemes[p];

		IFacialSentence::Phoneme ph;
		ph.time = outPhoneme.startTime;
		ph.endtime = outPhoneme.endTime;
		cry_strcpy(ph.phoneme, outPhoneme.sPhoneme);
		ph.intensity = outPhoneme.intensity;
		pSentence->AddPhoneme(ph);
	}

	m_pContext->SendEvent(EFD_EVENT_SEQUENCE_CHANGE);
	return true;
}

//////////////////////////////////////////////////////////////////////////
void CFacialSequenceDialog::wheelEvent(QWheelEvent* pEvent)
{
	const CFacialEdContext::MoveToKeyDirection direction = (pEvent->angleDelta().y() < 0 ? CFacialEdContext::MoveToKeyDirectionBackward : CFacialEdContext::MoveToKeyDirectionForward);
	if (m_pContext)
		m_pContext->MoveToFrame(direction);
	pEvent->accept();
}

//////////////////////////////////////////////////////////////////////////
void CFacialSequenceDialog::UpdateSmoothSplineSigma()
{
	string text;
	text.Format("%0.4f", m_fSmoothingSigma);
	if (m_pSmoothValueEdit)
		m_pSmoothValueEdit->setText(QString::fromUtf8(text.c_str()));
}

//////////////////////////////////////////////////////////////////////////
void CFacialSequenceDialog::UpdateKeyCleanupErrorMax()
{
	string text;
	text.Format("%0.4f", m_fKeyCleanupThreshold);
	if (m_pCleanupKeysValueEdit)
		m_pCleanupKeysValueEdit->setText(QString::fromUtf8(text.c_str()));
}

//////////////////////////////////////////////////////////////////////////
void CFacialSequenceDialog::UpdateRemoveNoiseSigma()
{
	string text;
	text.Format("%0.4f", m_fNoiseThreshold);
	if (m_pRemoveNoiseValueEdit)
		m_pRemoveNoiseValueEdit->setText(QString::fromUtf8(text.c_str()));
}
