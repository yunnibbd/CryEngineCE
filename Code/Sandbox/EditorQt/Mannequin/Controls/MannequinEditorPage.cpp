// Copyright 2014-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "MannequinEditorPage.h"
#include "../MannequinModelViewport.h"
#include "../MannequinNodes.h"
#include "MannDopeSheet.h"

#include <QApplication>
#include <QKeyEvent>

CMannequinEditorPage::CMannequinEditorPage(QWidget* pParent)
	: QWidget(pParent)
{
	qApp->installEventFilter(this);
}

CMannequinEditorPage::~CMannequinEditorPage()
{
	qApp->removeEventFilter(this);
}

bool CMannequinEditorPage::eventFilter(QObject* pObject, QEvent* pEvent)
{
	if (isVisible() && pEvent->type() == QEvent::KeyPress && static_cast<QKeyEvent*>(pEvent)->key() == Qt::Key_F)
	{
		FocusSelection();
	}
	return QWidget::eventFilter(pObject, pEvent);
}

void CMannequinEditorPage::FocusSelection()
{
	CMannequinModelViewport* pViewport = ModelViewport();
	CMannDopeSheet* pTrackPanel = TrackPanel();
	CMannNodesCtrl* pNodeCtrl = Nodes();

	if (pViewport == nullptr)
		return;

	std::vector<CSequencerNode*> pNodes;
	std::vector<CSequencerNode*> pSelectedNodes;

	if (pTrackPanel)
		pTrackPanel->GetSelectedNodes(pSelectedNodes);
	if (pNodeCtrl)
		pNodeCtrl->GetSelectedNodes(pNodes);

	if (pNodeCtrl)
	{
		for (auto it = pSelectedNodes.rbegin(); it != pSelectedNodes.rend(); ++it)
		{
			if (!pNodeCtrl->IsNodeExpanded(*it))
			{
				pSelectedNodes.erase(std::next(it).base());
				break;
			}
		}
	}

	stl::push_back_range_unique(pSelectedNodes, pNodes.begin(), pNodes.end());
	if (pSelectedNodes.empty())
		return;

	AABB selectionBB, entityBB;
	bool bInitialised = false;
	for (CSequencerNode* pNode : pSelectedNodes)
	{
		IEntity* pEntity = pNode->GetEntity();

		if (pEntity == nullptr)
			continue;

		pEntity->GetWorldBounds(entityBB);

		if (!bInitialised)
		{
			selectionBB = entityBB;
			bInitialised = true;
		}
		else
			selectionBB.Add(entityBB);
	}

	if (bInitialised)
	{
		pViewport->Focus(selectionBB);
		ValidateToolbarButtonsState();
	}
}
