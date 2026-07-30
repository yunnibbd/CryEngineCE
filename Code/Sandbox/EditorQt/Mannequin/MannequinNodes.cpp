// Copyright 2011-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "SequencerNode.h"
#include "SequencerTrack.h"
#include "MannequinNodes.h"
#include "MannequinDialog.h"
#include "MannequinUtil.h"
#include "IEditorImpl.h"

#include "SequencerSequence.h"
#include "SequencerDopeSheet.h"
#include "SequencerUndo.h"

#include "Util/Clipboard.h"

#include "ISequencerSystem.h"

#include "Objects/EntityObject.h"
#include "ViewManager.h"
#include "RenderViewport.h"
#include "SequencerTrack.h"
#include "SequencerNode.h"

#include "MannequinDialog.h"
#include "MannPreferences.h"
#include "FragmentTrack.h"
#include "Controls/QuestionDialog.h"
#include <QAction>
#include <QContextMenuEvent>
#include <QCursor>
#include <QDrag>
#include <QDragEnterEvent>
#include <QDragMoveEvent>
#include <QDropEvent>
#include <QMenu>
#include <QMimeData>
#include <QMouseEvent>
#include <QScrollBar>

namespace
{
enum EMenuItem
{
	eMenuItem_CopySelectedKeys = 1,
	eMenuItem_CopyKeys,
	eMenuItem_PasteKeys,
	eMenuItem_CopyLayer,
	eMenuItem_PasteLayer,
	eMenuItem_RemoveLayer,
	eMenuItem_MuteNode,
	eMenuItem_MuteAll,
	eMenuItem_UnmuteAll,
	eMenuItem_SoloNode,
	eMenuItem_AddLayer_First = 100,   // Begins range Add Layer
	eMenuItem_AddLayer_Last  = 120,   // Ends range Add Layer
	eMenuItem_ShowHide_First = 200,   // Begins range Show/Hide Track
	eMenuItem_ShowHide_Last  = 220    // Ends range Show/Hide Track
};
}

CMannNodesCtrl::CRecord::~CRecord()
{
	for (CRecord* pChild : m_children)
		delete pChild;
}

void CMannNodesCtrl::CRecord::AddChild(CRecord* pChild)
{
	if (!pChild)
		return;
	pChild->m_pParent = this;
	m_children.push_back(pChild);
}

//////////////////////////////////////////////////////////////////////////
CMannNodesCtrl::CMannNodesCtrl(QWidget* pParent)
	: QTreeWidget(pParent)
{
	setColumnCount(2);
	setHeaderHidden(true);
	setSelectionMode(QAbstractItemView::ExtendedSelection);
	setDragEnabled(true);
	setAcceptDrops(true);
	setDragDropMode(QAbstractItemView::DragDrop);
	setDropIndicatorShown(true);
	setAutoScroll(true);
	setUniformRowHeights(false);
	header()->setStretchLastSection(false);
	header()->setSectionResizeMode(eCOLUMN_NODE, QHeaderView::Stretch);
	header()->setSectionResizeMode(eCOLUMN_MUTE, QHeaderView::Fixed);
	header()->resizeSection(eCOLUMN_MUTE, 28);
	connect(this, &QTreeWidget::itemSelectionChanged, this, &CMannNodesCtrl::OnSelectionChanged);
	connect(this, &QTreeWidget::itemExpanded, this, [this](QTreeWidgetItem*) { SyncKeyCtrl(); });
	connect(this, &QTreeWidget::itemCollapsed, this, [this](QTreeWidgetItem*) { SyncKeyCtrl(); });
	connect(verticalScrollBar(), &QScrollBar::valueChanged, this, [this](int) { SyncKeyCtrl(); });
};

//////////////////////////////////////////////////////////////////////////
CMannNodesCtrl::~CMannNodesCtrl()
{
	DeleteAllRecords();
};

//////////////////////////////////////////////////////////////////////////
void CMannNodesCtrl::SetSequence(CSequencerSequence* seq)
{
	const float scrollPos = (m_sequence == seq) ? SaveVerticalScrollPos() : 0.0f;

	//int64 time1 = gEnv->pTimer->GetAsyncTime().GetValue();
	DeleteAllRecords();
	//int64 time3 = gEnv->pTimer->GetAsyncTime().GetValue();
	m_sequence = seq;
	//int64 time4 = gEnv->pTimer->GetAsyncTime().GetValue();

	Reload();
	//int64 time5 = gEnv->pTimer->GetAsyncTime().GetValue();
	m_keysCtrl->update();
	//int64 time6 = gEnv->pTimer->GetAsyncTime().GetValue();

	//CryLog("CMannNodesCtrl::SetSequence %" PRIi64 " %" PRIi64 " %" PRIi64 " %" PRIi64 " %" PRIi64 " %" PRIi64 , time1, time2, time3, time4, time5, time6);

	RestoreVerticalScrollPos(scrollPos);
	SyncKeyCtrl();
}

//////////////////////////////////////////////////////////////////////////
void CMannNodesCtrl::Reload()
{
	const float fScrollPos = SaveVerticalScrollPos();
	DeleteAllRecords();
	OnFillItems();
	for (CRecord* pRecord : m_rootRecords)
		BuildTreeItem(pRecord);

	RestoreVerticalScrollPos(fScrollPos);
	SyncKeyCtrl();
}

void CMannNodesCtrl::DeleteAllRecords()
{
	clear();
	for (CRecord* pRecord : m_rootRecords)
		delete pRecord;
	m_rootRecords.clear();
	m_itemInfos.clear();
}

void CMannNodesCtrl::AddRootRecord(CRecord* pRecord)
{
	if (pRecord)
		m_rootRecords.push_back(pRecord);
}

void CMannNodesCtrl::BuildTreeItem(CRecord* pRecord, QTreeWidgetItem* pParentItem)
{
	if (!pRecord)
		return;
	pRecord->m_pItem = pParentItem ? new QTreeWidgetItem(pParentItem) : new QTreeWidgetItem(this);
	pRecord->m_pItem->setText(eCOLUMN_NODE, QString::fromUtf8(pRecord->m_name.c_str()));
	pRecord->m_pItem->setData(eCOLUMN_NODE, Qt::UserRole, QVariant::fromValue<qulonglong>(reinterpret_cast<quintptr>(pRecord)));
	pRecord->m_pItem->setSizeHint(eCOLUMN_NODE, QSize(0, pRecord->m_itemHeight));
	QFont font = pRecord->m_pItem->font(eCOLUMN_NODE);
	font.setBold(pRecord->m_bIsGroup || (pRecord->node && !pRecord->track));
	pRecord->m_pItem->setFont(eCOLUMN_NODE, font);
	UpdateMuteCell(pRecord);
	for (CRecord* pChild : pRecord->m_children)
		BuildTreeItem(pChild, pRecord->m_pItem);
	pRecord->m_pItem->setExpanded(pRecord->m_expanded);
}

CMannNodesCtrl::CRecord* CMannNodesCtrl::RecordForItem(QTreeWidgetItem* pItem) const
{
	return pItem ? reinterpret_cast<CRecord*>(pItem->data(eCOLUMN_NODE, Qt::UserRole).toULongLong()) : nullptr;
}

//////////////////////////////////////////////////////////////////////////
void CMannNodesCtrl::SetKeyListCtrl(CSequencerDopeSheetBase* keysCtrl)
{
	m_keysCtrl = keysCtrl;
	//SyncKeyCtrl();
}

//////////////////////////////////////////////////////////////////////////
void CMannNodesCtrl::FillTracks(CRecord* pNodeRecord, CSequencerNode* node)
{
	CSequencerNode::SParamInfo paramInfo;
	for (int i = 0; i < node->GetTrackCount(); i++)
	{
		CSequencerTrack* track = node->GetTrackByIndex(i);
		if (track->GetFlags() & CSequencerTrack::SEQUENCER_TRACK_HIDDEN)
			continue;

		const ESequencerParamType type = track->GetParameterType();

		if (!node->GetParamInfoFromId(type, paramInfo))
			continue;

		CRecord* pTrackRecord = new CRecord(false, paramInfo.name);
		pTrackRecord->SetItemHeight(gMannequinPreferences.trackSize + 2);

		pTrackRecord->node = node;
		pTrackRecord->track = track;
		pTrackRecord->paramId = type;

		m_itemInfos.push_back(pTrackRecord);
		pNodeRecord->AddChild(pTrackRecord);
	}
}

//////////////////////////////////////////////////////////////////////////
void CMannNodesCtrl::UpdateMuteCell(CRecord* pRecord)
{
	if (!pRecord || !pRecord->m_pItem)
		return;
	const bool canMute = pRecord->track || pRecord->node;
	const bool muted = pRecord->track ? pRecord->track->IsMuted() : (pRecord->node && pRecord->node->IsMuted());
	pRecord->m_pItem->setText(eCOLUMN_MUTE, canMute ? (muted ? QStringLiteral("M") : QStringLiteral("○")) : QString());
	pRecord->m_pItem->setTextAlignment(eCOLUMN_MUTE, Qt::AlignCenter);
	pRecord->m_pItem->setToolTip(eCOLUMN_MUTE, canMute ? (muted ? tr("Muted") : tr("Unmuted")) : QString());
}

//////////////////////////////////////////////////////////////////////////
void CMannNodesCtrl::FillNodes(CRecord* pRecord)
{
	CSequencerSequence* seq = m_sequence;

	const COLORREF TEXT_COLOR_FOR_MISSING_ENTITY = RGB(255, 0, 0);
	const COLORREF BACK_COLOR_FOR_ACTIVE_DIRECTOR = RGB(192, 192, 255);
	const COLORREF BACK_COLOR_FOR_INACTIVE_DIRECTOR = RGB(224, 224, 224);

	for (int i = 0; i < seq->GetNodeCount(); i++)
	{
		CSequencerNode* node = seq->GetNode(i);

		string nodeName = node->GetName();

		CRecord* pNodeRecord = new CRecord(false, nodeName);
		pNodeRecord->SetItemHeight(16 + 2);

		pNodeRecord->node = node;
		pNodeRecord->track = 0;
		pNodeRecord->paramId = 0;

		m_itemInfos.push_back(pNodeRecord);

		pNodeRecord->m_expanded = node->GetStartExpanded();
		pRecord->AddChild(pNodeRecord);

		FillTracks(pNodeRecord, node);
	}
}

//////////////////////////////////////////////////////////////////////////
void CMannNodesCtrl::OnFillItems()
{
	m_itemInfos.clear();

	CSequencerSequence* seq = m_sequence;
	if (!seq)
		return;

	string seqName = seq->GetName();
	CRecord* pRootGroupRec = new CRecord(true, seqName.c_str());
	pRootGroupRec->SetItemHeight(24);
	pRootGroupRec->m_expanded = true;
	AddRootRecord(pRootGroupRec);

	FillNodes(pRootGroupRec);

	// Additional empty record like space for scrollbar in key control
	CRecord* pGroupRec = new CRecord();
	pGroupRec->SetItemHeight(18);
	AddRootRecord(pGroupRec);
}

//////////////////////////////////////////////////////////////////////////
void CMannNodesCtrl::OnSelectionChanged()
{
	m_keysCtrl->ClearSelection();

	if (!m_sequence)
		return;

	// Clear track selections.
	for (int i = 0; i < m_sequence->GetNodeCount(); i++)
	{
		CSequencerNode* node = m_sequence->GetNode(i);
		for (int t = 0; t < node->GetTrackCount(); t++)
		{
			node->GetTrackByIndex(t)->SetSelected(false);
		}
	}

	for (QTreeWidgetItem* pItem : selectedItems())
	{
		CRecord* pRecord = RecordForItem(pItem);
		if (!pRecord)
			continue;
		if (!pRecord->track)
			continue;

		for (int i = 0; i < m_keysCtrl->GetCount(); i++)
		{
			if (pRecord->track)
				pRecord->track->SetSelected(true);
			if (m_keysCtrl->GetTrack(i) == pRecord->track)
			{
				m_keysCtrl->SelectItem(i);
				break;
			}
		}
	}

	GetIEditorImpl()->Notify(eNotify_OnUpdateSequencerKeySelection);
}

std::vector<CMannNodesCtrl::CRecord*> CMannNodesCtrl::VisibleRecords() const
{
	std::vector<CRecord*> records;
	std::function<void(CRecord*)> appendVisible = [&](CRecord* pRecord)
	{
		records.push_back(pRecord);
		if (pRecord->m_pItem && pRecord->m_pItem->isExpanded())
		{
			for (CRecord* pChild : pRecord->m_children)
				appendVisible(pChild);
		}
	};
	for (CRecord* pRecord : m_rootRecords)
		appendVisible(pRecord);
	return records;
}

//////////////////////////////////////////////////////////////////////////
void CMannNodesCtrl::SyncKeyCtrl()
{
	if (!m_keysCtrl)
		return;

	m_keysCtrl->ResetContent();

	if (!m_sequence)
		return;

	viewport()->update();
	for (CRecord* pRecord : VisibleRecords())
	{
		const QRect rowRect = visualItemRect(pRecord->m_pItem);
		if (rowRect.bottom() < 0)
			continue;
		if (rowRect.top() >= viewport()->height())
			break;

		const int nItemHeight = pRecord->GetItemHeight();

		CSequencerDopeSheet::Item item;

		if (pRecord != NULL && pRecord->track != NULL && pRecord->node != NULL)
		{
			item = CSequencerDopeSheet::Item(nItemHeight, pRecord->node, pRecord->paramId, pRecord->track);
		}
		else
		{
			item = CSequencerDopeSheet::Item(nItemHeight, pRecord->node);
		}
		item.nHeight = nItemHeight;
		item.bSelected = false;
		if (pRecord->track)
		{
			item.bSelected = (pRecord->track->GetFlags() & CSequencerTrack::SEQUENCER_TRACK_SELECTED) != 0;
		}
		m_keysCtrl->AddItem(item);
	}
}

//////////////////////////////////////////////////////////////////////////
void CMannNodesCtrl::ExpandNode(CSequencerNode* node)
{
	for (CRecord* pRecord : m_itemInfos)
	{
		if (pRecord && pRecord->node == node)
		{
			pRecord->m_pItem->setExpanded(true);
			break;
		}
	}
	SyncKeyCtrl();
}

//////////////////////////////////////////////////////////////////////////
bool CMannNodesCtrl::IsNodeExpanded(CSequencerNode* node)
{
	for (CRecord* pRecord : m_itemInfos)
	{
		if (pRecord && pRecord->node == node)
			return pRecord->m_pItem->isExpanded();
	}
	return false;
}

//////////////////////////////////////////////////////////////////////////
void CMannNodesCtrl::SelectNode(const char* sName)
{
	clearSelection();
	for (CRecord* pRecord : m_itemInfos)
	{
		if (pRecord && pRecord->node != NULL && stricmp(pRecord->node->GetName(), sName) == 0)
		{
			pRecord->m_pItem->setSelected(true);
			setCurrentItem(pRecord->m_pItem);
			break;
		}
	}
	SyncKeyCtrl();
}

//////////////////////////////////////////////////////////////////////////
void CMannNodesCtrl::mousePressEvent(QMouseEvent* pEvent)
{
	QTreeWidget::mousePressEvent(pEvent);
	if (pEvent->button() == Qt::LeftButton && columnAt(pEvent->pos().x()) == eCOLUMN_MUTE)
	{
		if (SItemInfo* pItemInfo = RecordForItem(itemAt(pEvent->pos())))
		{
			if (pItemInfo->track || pItemInfo->node)
			{
				ToggleMute(pItemInfo);
				RefreshTracks();
				UpdateMuteCell(pItemInfo);
			}
		}
	}
}

//////////////////////////////////////////////////////////////////////////
void CMannNodesCtrl::contextMenuEvent(QContextMenuEvent* pEvent)
{
	if (!m_sequence)
		return;
	SItemInfo* pItemInfo = RecordForItem(itemAt(pEvent->pos()));
	const uint32 column = columnAt(pEvent->pos().x());

	if (!pItemInfo || !pItemInfo->node)
		return;

	int cmd = ShowPopupMenu(pEvent->pos(), pItemInfo, column);

	float scrollPos = SaveVerticalScrollPos();

	if (cmd >= eMenuItem_AddLayer_First && cmd < eMenuItem_AddLayer_Last)
	{
		if (pItemInfo)
		{
			CSequencerNode* node = pItemInfo->node;
			if (node)
			{
				int paramIndex = cmd - eMenuItem_AddLayer_First;
				AddTrack(paramIndex, node);
			}
		}
	}
	else if (cmd == eMenuItem_CopyLayer)
	{
		m_keysCtrl->CopyTrack();
	}
	else if (cmd == eMenuItem_PasteLayer)
	{
		if (pItemInfo && pItemInfo->node)
		{
			PasteTrack(pItemInfo->node);
		}
	}
	else if (cmd == eMenuItem_RemoveLayer)
	{
		if (pItemInfo)
		{
			CSequencerNode* node = pItemInfo->node;
			if (node)
			{
				RemoveTrack(pItemInfo);
			}
		}
	}
	else if (cmd >= eMenuItem_ShowHide_First && cmd < eMenuItem_ShowHide_Last)
	{
		if (pItemInfo)
		{
			CSequencerNode* node = pItemInfo->node;
			if (node)
			{
				ShowHideTrack(node, cmd - eMenuItem_ShowHide_First);
			}
		}
	}
	else if (cmd == eMenuItem_CopySelectedKeys)
	{
		m_keysCtrl->CopyKeys();
	}
	else if (cmd == eMenuItem_CopyKeys)
	{
		m_keysCtrl->CopyKeys(true, true, true);
	}
	else if (cmd == eMenuItem_PasteKeys)
	{
		SItemInfo* pSii = GetSelectedNode();
		if (pSii)
			m_keysCtrl->PasteKeys(pSii->node, pSii->track, 0);
		else
			m_keysCtrl->PasteKeys(0, 0, 0);
	}
	else if (cmd == eMenuItem_MuteNode)
	{
		ToggleMute(pItemInfo);
		RefreshTracks();
	}
	else if (cmd == eMenuItem_SoloNode)
	{
		MuteAllBut(pItemInfo);
		RefreshTracks();
	}
	else if (cmd == eMenuItem_MuteAll)
	{
		MuteAllNodes();
		RefreshTracks();
	}
	else if (cmd == eMenuItem_UnmuteAll)
	{
		UnmuteAllNodes();
		RefreshTracks();
	}
	else
	{
		if (pItemInfo && pItemInfo->node)
			pItemInfo->node->OnMenuOption(cmd);
	}

	if (cmd)
	{
		RestoreVerticalScrollPos(scrollPos);
		SyncKeyCtrl();
	}

	pEvent->accept();
}

//////////////////////////////////////////////////////////////////////////
void CMannNodesCtrl::startDrag(Qt::DropActions)
{
	m_dragRecords.clear();
	for (QTreeWidgetItem* pItem : selectedItems())
	{
		CRecord* pRecord = RecordForItem(pItem);
		if (!pRecord || !pRecord->node || pRecord->track)
		{
			m_dragRecords.clear();
			return;
		}
		m_dragRecords.push_back(pRecord);
	}
	if (m_dragRecords.empty())
		return;

	auto* pMimeData = new QMimeData();
	pMimeData->setData(MannequinDragDropHelpers::InternalNodeMimeType, QByteArrayLiteral("nodes"));
	auto* pDrag = new QDrag(this);
	pDrag->setMimeData(pMimeData);
	pDrag->exec(Qt::MoveAction, Qt::MoveAction);
	m_dragRecords.clear();
}

void CMannNodesCtrl::dragEnterEvent(QDragEnterEvent* pEvent)
{
	if (ValidAnimationDropRecord(pEvent->pos(), pEvent->mimeData()) ||
		(pEvent->source() == this && pEvent->mimeData()->hasFormat(MannequinDragDropHelpers::InternalNodeMimeType)))
		pEvent->acceptProposedAction();
	else
		pEvent->ignore();
}

void CMannNodesCtrl::dragMoveEvent(QDragMoveEvent* pEvent)
{
	if (ValidAnimationDropRecord(pEvent->pos(), pEvent->mimeData()) ||
		(pEvent->source() == this && pEvent->mimeData()->hasFormat(MannequinDragDropHelpers::InternalNodeMimeType)))
		pEvent->acceptProposedAction();
	else
		pEvent->ignore();
}

void CMannNodesCtrl::dropEvent(QDropEvent* pEvent)
{
	string animationName;
	if (CRecord* pRecord = ValidAnimationDropRecord(pEvent->pos(), pEvent->mimeData(), &animationName))
	{
		if (CreateAnimationLayer(pRecord, animationName))
		{
			pEvent->acceptProposedAction();
			return;
		}
	}
	else if (pEvent->source() == this && pEvent->mimeData()->hasFormat(MannequinDragDropHelpers::InternalNodeMimeType))
	{
		if (ReorderDraggedNodes(RecordForItem(itemAt(pEvent->pos())), pEvent->pos()))
		{
			pEvent->setDropAction(Qt::MoveAction);
			pEvent->accept();
			return;
		}
	}
	pEvent->ignore();
}

CMannNodesCtrl::CRecord* CMannNodesCtrl::ValidAnimationDropRecord(const QPoint& point, const QMimeData* pData, string* pAnimationName) const
{
	CMannequinDialog* pDialog = CMannequinDialog::GetCurrentInstance();
	if (!pDialog || !pDialog->IsFragmentEditorActive() || !m_sequence || m_bEditLock)
		return nullptr;
	const QByteArray payload = MannequinDragDropHelpers::GetAnimationPayload(pData);
	if (payload.isEmpty())
		return nullptr;
	const string animationName(payload.constData());
	if (animationName.empty())
		return nullptr;
	CRecord* pRecord = RecordForItem(itemAt(point));
	if (!pRecord || !pRecord->node || !pRecord->node->CanAddTrackForParameter(SEQUENCER_PARAM_ANIMLAYER))
		return nullptr;
	if (pAnimationName)
		*pAnimationName = animationName;
	return pRecord;
}

bool CMannNodesCtrl::CreateAnimationLayer(CRecord* pRecord, const string& animationName)
{
	if (!pRecord || !pRecord->node || animationName.empty() || !m_sequence)
		return false;

	CSequencerNode::SParamInfo paramInfo;
	bool foundAnimationLayer = false;
	for (int paramIndex = 0; paramIndex < pRecord->node->GetParamCount(); ++paramIndex)
	{
		if (pRecord->node->GetParamInfo(paramIndex, paramInfo) && paramInfo.paramId == SEQUENCER_PARAM_ANIMLAYER)
		{
			foundAnimationLayer = true;
			break;
		}
	}
	if (!foundAnimationLayer)
		return false;

	_smart_ptr<CSequencerNode> pNode = pRecord->node;
	CAnimSequenceUndo undo(m_sequence, "Add Animation Layer");
	CSequencerTrack* pTrack = pNode->CreateTrack(paramInfo.paramId);
	if (!pTrack)
		return false;
	const int key = pTrack->CreateKey(0.0f);
	CClipKey clipKey;
	clipKey.m_time = 0.0f;
	clipKey.animRef.SetByString(animationName);
	pTrack->SetKey(key, &clipKey);
	pTrack->SelectKey(key, true);
	pTrack->OnChange();

	Reload();
	ExpandNode(pNode);
	InvalidateNodes();
	GetIEditorImpl()->Notify(eNotify_OnUpdateSequencerKeySelection);
	return true;
}

bool CMannNodesCtrl::ReorderDraggedNodes(CRecord* pTargetRecord, const QPoint& point)
{
	if (!m_sequence || m_dragRecords.empty() || !pTargetRecord)
		return false;

	CSequencerNode* pTargetNode = pTargetRecord->node;
	for (CRecord* pRecord : m_dragRecords)
	{
		if (!pRecord || !pRecord->node || pRecord->track || pRecord->node == pTargetNode)
			return false;
	}

	const string firstNodeName = m_dragRecords.front()->node->GetName();
	CAnimSequenceUndo undo(m_sequence, pTargetNode ? "Reorder Node" : "Detach Anim Node from Group");
	const bool insertAfter = pTargetRecord->m_pItem && point.y() > visualItemRect(pTargetRecord->m_pItem).center().y();
	for (auto it = m_dragRecords.rbegin(); it != m_dragRecords.rend(); ++it)
		m_sequence->ReorderNode((*it)->node, pTargetNode, pTargetNode ? insertAfter : false);

	Reload();
	SelectNode(firstNodeName.c_str());
	InvalidateNodes();
	return true;
}

//////////////////////////////////////////////////////////////////////////
CMannNodesCtrl::CRecord* CMannNodesCtrl::GetSelectedNode()
{
	if (GetSelectedCount() == 1)
	{
		return RecordForItem(selectedItems().front());
	}
	return 0;
}

//////////////////////////////////////////////////////////////////////////
void CMannNodesCtrl::InvalidateNodes()
{
	GetIEditorImpl()->Notify(eNotify_OnUpdateSequencer);
}

//////////////////////////////////////////////////////////////////////////
bool CMannNodesCtrl::GetSelectedNodes(AnimNodes& nodes)
{
	for (QTreeWidgetItem* pItem : selectedItems())
	{
		CRecord* pRecord = RecordForItem(pItem);
		if (pRecord && pRecord->node)
			stl::push_back_unique(nodes, pRecord->node);
	}

	return !nodes.empty();
}

//////////////////////////////////////////////////////////////////////////
bool CMannNodesCtrl::HasNode(const char* name) const
{
	if (name == NULL)
		return false;

	CSequencerNode* pNode = m_sequence->FindNodeByName(name);
	if (pNode)
		return true;
	else
		return false;
}

void CMannNodesCtrl::AddTrack(int paramIndex, CSequencerNode* node)
{
	CSequencerNode::SParamInfo paramInfo;
	if (!node->GetParamInfo(paramIndex, paramInfo))
	{
		return;
	}

	CAnimSequenceUndo undo(m_sequence, "Add Layer");

	CSequencerTrack* sequenceTrack = node->CreateTrack(paramInfo.paramId);
	if (sequenceTrack)
		sequenceTrack->OnChange();
	InvalidateNodes();
	ExpandNode(node);
}

bool CMannNodesCtrl::CanPasteTrack(CSequencerNode* node)
{
	CClipboard clip;
	if (clip.IsEmpty())
		return false;

	XmlNodeRef copyNode = clip.Get();
	if (copyNode == NULL || strcmp(copyNode->getTag(), "TrackCopy"))
		return false;

	if (copyNode->getChildCount() < 1)
		return false;

	XmlNodeRef trackNode = copyNode->getChild(0);

	int intParamId = 0;
	trackNode->getAttr("paramId", intParamId);
	if (!intParamId)
		return false;

	if (!node->CanAddTrackForParameter(static_cast<ESequencerParamType>(intParamId)))
		return false;

	return true;
}

void CMannNodesCtrl::PasteTrack(CSequencerNode* node)
{
	if (!CanPasteTrack(node))
		return;

	CClipboard clip;
	XmlNodeRef copyNode = clip.Get();
	XmlNodeRef trackNode = copyNode->getChild(0);
	int intParamId = 0;
	trackNode->getAttr("paramId", intParamId);

	CAnimSequenceUndo undo(m_sequence, "Paste Layer");

	CSequencerTrack* sequenceTrack = node->CreateTrack(static_cast<ESequencerParamType>(intParamId));
	if (sequenceTrack)
	{
		sequenceTrack->SerializeSelection(trackNode, true, false, 0.0f);
		sequenceTrack->OnChange();
	}

	InvalidateNodes();
	ExpandNode(node);
}

void CMannNodesCtrl::RemoveTrack(SItemInfo* pItemInfo)
{
	if (QDialogButtonBox::StandardButton::Yes == CQuestionDialog::SQuestion(QObject::tr(""), QObject::tr("Are you sure you want to delete this track ? Undo will not be available !")))
	{
		CAnimSequenceUndo undo(m_sequence, "Remove Track");

		pItemInfo->node->RemoveTrack(pItemInfo->track);
		InvalidateNodes();
	}
}

void CMannNodesCtrl::ShowHideTrack(CSequencerNode* node, int trackIndex)
{
	CAnimSequenceUndo undo(m_sequence, "Modify Track");

	CSequencerTrack* track = node->GetTrackByIndex(trackIndex);

	// change hidden flag for this track.
	if (track->GetFlags() & CSequencerTrack::SEQUENCER_TRACK_HIDDEN)
		track->SetFlags(track->GetFlags() & ~CSequencerTrack::SEQUENCER_TRACK_HIDDEN);
	else
		track->SetFlags(track->GetFlags() | CSequencerTrack::SEQUENCER_TRACK_HIDDEN);

	InvalidateNodes();
}

void CMannNodesCtrl::MuteAllBut(SItemInfo* pItemInfo)
{
	MuteAllNodes();
	MuteNodesRecursive(pItemInfo, false);
}

void CMannNodesCtrl::MuteNodesRecursive(SItemInfo* pItemInfo, bool bMute)
{
	if (pItemInfo)
	{
		if (pItemInfo->track)
		{
			pItemInfo->track->Mute(bMute);

			SItemInfo* pParent = pItemInfo->GetParent();
			if (pParent && pParent->node && !pParent->track && (pParent->node == pItemInfo->node))
			{
				uint32 mutedAnimLayerMask;
				uint32 mutedProcLayerMask;
				GenerateMuteMasks(pParent, mutedAnimLayerMask, mutedProcLayerMask);
				pParent->node->UpdateMutedLayerMasks(mutedAnimLayerMask, mutedProcLayerMask);
			}
		}
		else if (pItemInfo->node)
		{
			pItemInfo->node->Mute(bMute);
		}

		int numRecords = pItemInfo->GetChildCount();
		for (int i = 0; i < numRecords; i++)
		{
			SItemInfo* pChild = (SItemInfo*)pItemInfo->GetChild(i);
			MuteNodesRecursive(pChild, bMute);
		}
	}
}

void CMannNodesCtrl::ToggleMute(SItemInfo* pItemInfo)
{
	if (pItemInfo)
	{
		if (pItemInfo->track)
		{
			MuteNodesRecursive(pItemInfo, !pItemInfo->track->IsMuted());
		}
		else if (pItemInfo->node)
		{
			MuteNodesRecursive(pItemInfo, !pItemInfo->node->IsMuted());
		}
	}
}

void CMannNodesCtrl::MuteAllNodes()
{
	for (SItemInfo* pItem : m_rootRecords)
		MuteNodesRecursive(pItem, true);
}

void CMannNodesCtrl::UnmuteAllNodes()
{
	for (SItemInfo* pItem : m_rootRecords)
		MuteNodesRecursive(pItem, false);
}

void CMannNodesCtrl::RefreshTracks()
{
	for (SItemInfo* pItem : m_itemInfos)
		UpdateMuteCell(pItem);

	if (m_keysCtrl)
	{
		float fTime = m_keysCtrl->GetCurrTime();
		if (CMannequinDialog::GetCurrentInstance()->IsFragmentEditorActive())
			CMannequinDialog::GetCurrentInstance()->FragmentEditor()->SetTime(fTime);
		else if (CMannequinDialog::GetCurrentInstance()->IsPreviewerActive())
			CMannequinDialog::GetCurrentInstance()->Previewer()->SetTime(fTime);
		else if (CMannequinDialog::GetCurrentInstance()->IsTransitionEditorActive())
			CMannequinDialog::GetCurrentInstance()->TransitionEditor()->SetTime(fTime);
	}

	InvalidateNodes();
}

void CMannNodesCtrl::GenerateMuteMasks(SItemInfo* pItem, uint32& mutedAnimLayerMask, uint32& mutedProcLayerMask)
{
	mutedAnimLayerMask = 0;
	mutedProcLayerMask = 0;

	if (pItem)
	{
		uint32 animCount = 0;
		uint32 procCount = 0;
		bool bHasFragmentId = false;

		int numRecords = pItem->GetChildCount();
		for (uint32 i = 0; i < numRecords; ++i)
		{
			SItemInfo* pChild = (SItemInfo*)pItem->GetChild(i);
			if (pChild && pChild->track)
			{
				switch (pChild->paramId)
				{
				case SEQUENCER_PARAM_FRAGMENTID:
					{
						bHasFragmentId = true;
					}
					break;
				case SEQUENCER_PARAM_ANIMLAYER:
					{
						CSequencerTrack* pTrack = pChild->track;
						if (pTrack->IsMuted())
						{
							mutedAnimLayerMask |= BIT(animCount);
						}
						++animCount;
					}
					break;
				case SEQUENCER_PARAM_PROCLAYER:
					{
						CSequencerTrack* pTrack = pChild->track;
						if (pTrack->IsMuted())
						{
							mutedProcLayerMask |= BIT(procCount);
						}
						++procCount;
					}
					break;
				default:
					break;
				}
			}
		}

		if (bHasFragmentId && !animCount && !procCount)
		{
			// special case: if there is a fragmentId, but no anim or proc layers
			// assume everything is controlled by parent state.
			if (pItem->node)
			{
				CSequencerNode* pNode = pItem->node;
				if (pNode->IsMuted())
				{
					mutedAnimLayerMask = 0xFFFFFFFF;
					mutedProcLayerMask = 0xFFFFFFFF;
				}
			}
		}
	}
}

int CMannNodesCtrl::ShowPopupMenu(const QPoint& point, const SItemInfo* pItemInfo, uint32 column)
{
	// Create pop up menu.

	switch (column)
	{
	default:
	case eCOLUMN_NODE:
		{
			return ShowPopupMenuNode(point, pItemInfo);
		}
		break;
	case eCOLUMN_MUTE:
		{
			return ShowPopupMenuMute(point, pItemInfo);
		}
		break;
	}

	return 0;
}

int CMannNodesCtrl::ShowPopupMenuNode(const QPoint& point, const SItemInfo* pItemInfo)
{
	Q_UNUSED(point);
	QMenu menu;
	auto addCommand = [](QMenu& target, const char* text, int command, bool enabled = true)
	{
		QAction* pAction = target.addAction(QObject::tr(text));
		pAction->setData(command);
		pAction->setEnabled(enabled);
		return pAction;
	};

	bool onNode = false;

	if (GetSelectedCount() == 1)
	{
		bool notOnValidItem = !pItemInfo || !pItemInfo->node;
		bool onValidItem = !notOnValidItem;
		onNode = onValidItem && pItemInfo->track == NULL;
		bool onTrack = onValidItem && pItemInfo->track != NULL;
		if (onValidItem)
		{
			if (onNode)
			{
				menu.addSeparator();
				addCommand(menu, "Copy Selected Keys", eMenuItem_CopySelectedKeys);
			}
			else  // On a track
			{
				addCommand(menu, "Copy Keys", eMenuItem_CopyKeys);
			}

			addCommand(menu, "Paste Keys", eMenuItem_PasteKeys);

			if (onNode)
			{
				menu.addSeparator();

				pItemInfo->node->InsertMenuOptions(menu);
			}
		}

		// add layers submenu
		QMenu* pAddTrackMenu = nullptr;
		bool bTracksToAdd = false;
		if (onValidItem)
		{
			menu.addSeparator();
			pAddTrackMenu = menu.addMenu(QObject::tr("Add Layer"));
			// List`s which tracks can be added to animation node.
			const int validParamCount = pItemInfo->node->GetParamCount();
			for (int i = 0; i < validParamCount; ++i)
			{
				CSequencerNode::SParamInfo paramInfo;
				if (!pItemInfo->node->GetParamInfo(i, paramInfo))
				{
					continue;
				}

				if (!pItemInfo->node->CanAddTrackForParameter(paramInfo.paramId))
				{
					continue;
				}

				addCommand(*pAddTrackMenu, paramInfo.name, eMenuItem_AddLayer_First + i);
				bTracksToAdd = true;
			}
		}

		if (pAddTrackMenu)
			pAddTrackMenu->setEnabled(bTracksToAdd);

		if (onTrack)
			addCommand(menu, "Copy Layer", eMenuItem_CopyLayer);

		if (bTracksToAdd)
		{
			bool canPaste = pItemInfo && pItemInfo->node && CanPasteTrack(pItemInfo->node);
			addCommand(menu, "Paste Layer", eMenuItem_PasteLayer, canPaste);
		}

		if (onTrack)
			addCommand(menu, "Remove Layer", eMenuItem_RemoveLayer);

		if (bTracksToAdd || onTrack)
			menu.addSeparator();

		if (onValidItem)
		{
			string str;
			str.Format("%s Tracks", pItemInfo->node->GetName());
			QAction* pHeading = menu.addAction(QString::fromLocal8Bit(str.c_str()));
			pHeading->setEnabled(false);

			// Show tracks in anim node.
			{
				CSequencerNode::SParamInfo paramInfo;
				for (int i = 0; i < pItemInfo->node->GetTrackCount(); i++)
				{
					CSequencerTrack* track = pItemInfo->node->GetTrackByIndex(i);

					if (!pItemInfo->node->GetParamInfoFromId(track->GetParameterType(), paramInfo))
						continue;

					QAction* pAction = addCommand(menu, paramInfo.name, eMenuItem_ShowHide_First + i);
					pAction->setCheckable(true);
					pAction->setChecked(!(track->GetFlags() & CSequencerTrack::SEQUENCER_TRACK_HIDDEN));
				}
			}
		}
	}

	if (m_bEditLock)
		SetPopupMenuLock(&menu);

	QAction* pSelectedAction = menu.exec(QCursor::pos());
	return pSelectedAction ? pSelectedAction->data().toInt() : 0;
}

int CMannNodesCtrl::ShowPopupMenuMute(const QPoint& point, const SItemInfo* pItemInfo)
{
	Q_UNUSED(point);
	QMenu menu;
	auto addCommand = [&menu](const char* text, int command)
	{
		QAction* pAction = menu.addAction(QObject::tr(text));
		pAction->setData(command);
	};

	if (GetSelectedCount() == 1)
	{
		bool notOnValidItem = !pItemInfo || !pItemInfo->node;
		bool onValidItem = !notOnValidItem;
		if (onValidItem)
		{
			if (pItemInfo->track)
			{
				CSequencerTrack* pTrack = pItemInfo->track;
				if (pTrack)
				{
					// solo not active, so mute options are available
					addCommand("Mute All But This", eMenuItem_SoloNode);
					menu.addSeparator();
					addCommand(pTrack->IsMuted() ? "Unmute" : "Mute", eMenuItem_MuteNode);
					menu.addSeparator();
					addCommand("Mute All", eMenuItem_MuteAll);
					addCommand("Unmute All", eMenuItem_UnmuteAll);
				}
			}
			else if (pItemInfo->node)
			{
				CSequencerNode* pNode = pItemInfo->node;
				if (pNode)
				{
					// solo not active, so mute options are available
					addCommand("Mute All But This", eMenuItem_SoloNode);
					menu.addSeparator();
					addCommand(pNode->IsMuted() ? "Unmute" : "Mute", eMenuItem_MuteNode);
					menu.addSeparator();
					addCommand("Mute All", eMenuItem_MuteAll);
					addCommand("Unmute All", eMenuItem_UnmuteAll);
				}
			}

			if (m_bEditLock)
				SetPopupMenuLock(&menu);

			QAction* pSelectedAction = menu.exec(QCursor::pos());
			return pSelectedAction ? pSelectedAction->data().toInt() : 0;
		}
	}

	return 0;
}

//-----------------------------------------------------------------------------
void CMannNodesCtrl::SetPopupMenuLock(QMenu* menu)
{
	if (!m_bEditLock || !menu)
		return;

	for (QAction* pAction : menu->actions())
	{
		if (pAction->text() != QObject::tr("Expand") && pAction->text() != QObject::tr("Collapse"))
			pAction->setEnabled(false);
	}
}

void CMannNodesCtrl::resizeEvent(QResizeEvent* pEvent)
{
	QTreeWidget::resizeEvent(pEvent);
	SyncKeyCtrl();
}

void CMannNodesCtrl::SetEditLock(bool lock)
{
	m_bEditLock = lock;
	setEnabled(!lock);
}

float CMannNodesCtrl::SaveVerticalScrollPos() const
{
	const QScrollBar* pScrollBar = verticalScrollBar();
	return float(pScrollBar->value() - pScrollBar->minimum()) / std::max(float(pScrollBar->maximum() - pScrollBar->minimum()), 1.0f);
}

void CMannNodesCtrl::RestoreVerticalScrollPos(float fScrollPos)
{
	QScrollBar* pScrollBar = verticalScrollBar();
	pScrollBar->setValue(pos_directed_rounding(fScrollPos * (pScrollBar->maximum() - pScrollBar->minimum()) + pScrollBar->minimum()));
}

//////////////////////////////////////////////////////////////////////////
