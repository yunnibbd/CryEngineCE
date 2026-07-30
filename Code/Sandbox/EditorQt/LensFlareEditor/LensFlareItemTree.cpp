// Copyright 2013-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "LensFlareItemTree.h"

#include "IEditorImpl.h"
#include "LensFlareEditor.h"
#include "LensFlareElementTree.h"
#include "LensFlareItem.h"
#include "LensFlareManager.h"
#include "LensFlareUtil.h"
#include "Objects/EntityObject.h"
#include "ViewManager.h"

#include <QKeyEvent>
#include <QMouseEvent>

CLensFlareItemTree::CLensFlareItemTree(QWidget* pParent)
	: CLensFlareTreeWidget(pParent)
{
	setDragEnabled(true);
	setMouseTracking(true);
}

void CLensFlareItemTree::mousePressEvent(QMouseEvent* pEvent)
{
	CUndo undo("Changed lens flare item");
	CLensFlareTreeWidget::mousePressEvent(pEvent);
}

void CLensFlareItemTree::keyPressEvent(QKeyEvent* pEvent)
{
	CUndo undo("Changed lens flare item");
	CLensFlareTreeWidget::keyPressEvent(pEvent);
}

void CLensFlareItemTree::startDrag(Qt::DropActions)
{
	auto* pEditor = CLensFlareEditor::GetLensFlareEditor();
	if (!pEditor || !currentItem())
		return;

	const bool copy = QGuiApplication::keyboardModifiers().testFlag(Qt::ControlModifier);
	XmlNodeRef xmlNode = pEditor->CreateXML(copy ? FLARECLIPBOARDTYPE_COPY : FLARECLIPBOARDTYPE_CUT);
	if (xmlNode)
		LensFlareUtil::BeginDragDrop(*this, viewport()->mapFromGlobal(QCursor::pos()), xmlNode);
}

void CLensFlareItemTree::mouseMoveEvent(QMouseEvent* pEvent)
{
	LensFlareUtil::MoveDragDrop(*this, pEvent->pos(), [this](QTreeWidgetItem* pItem, const QPoint& globalPos)
	{
		UpdateLensFlareItem(pItem, globalPos);
	});
	CLensFlareTreeWidget::mouseMoveEvent(pEvent);
}

void CLensFlareItemTree::mouseReleaseEvent(QMouseEvent* pEvent)
{
	LensFlareUtil::EndDragDrop(*this, pEvent->pos(), [this](XmlNodeRef xmlNode, const QPoint& globalPos)
	{
		Drop(xmlNode, globalPos);
	});
	CLensFlareTreeWidget::mouseReleaseEvent(pEvent);
}

void CLensFlareItemTree::UpdateLensFlareItem(QTreeWidgetItem* pSelectedItem, const QPoint& screenPos)
{
	auto* pEditor = CLensFlareEditor::GetLensFlareEditor();
	if (!pEditor)
		return;

	if (pEditor->IsPointInLensFlareElementTree(screenPos))
	{
		if (auto* pElementTree = pEditor->GetLensFlareElementTree())
			pElementTree->UpdateDraggingFromOtherWindow();
	}
	else if (pEditor->IsPointInLensFlareItemTree(screenPos) && pSelectedItem)
	{
		pEditor->UpdateLensFlareItem(pEditor->GetLensFlareItem(pSelectedItem));
	}
}

void CLensFlareItemTree::Drop(XmlNodeRef xmlNode, const QPoint& screenPos)
{
	if (!xmlNode)
		return;

	auto* pEditor = CLensFlareEditor::GetLensFlareEditor();
	if (!pEditor)
		return;

	if (pEditor->IsPointInLensFlareElementTree(screenPos))
	{
		if (auto* pElementTree = pEditor->GetLensFlareElementTree())
		{
			pElementTree->SelectTreeItemByCursorPos();
			CUndo undo("Copy/Cut & Paste library item");
			pElementTree->Paste(xmlNode);
		}
	}
	else if (pEditor->IsPointInLensFlareItemTree(screenPos))
	{
		CUndo undo("Copy/Cut & Paste library item");
		pEditor->Paste(xmlNode);
	}
	else
	{
		AssignLensFlareToLightEntity(xmlNode, screenPos);
	}
}

void CLensFlareItemTree::AssignLensFlareToLightEntity(XmlNodeRef xmlNode, const QPoint& screenPos) const
{
	POINT point { screenPos.x(), screenPos.y() };
	CViewport* pViewport = GetIEditorImpl()->GetViewManager()->GetViewportAtPoint(point);
	if (!pViewport)
		return;

	pViewport->ScreenToClient(&point);
	HitContext hit(pViewport);
	if (!pViewport->HitTest(point, hit))
		return;

	auto* pEntity = hit.object ? dynamic_cast<CEntityObject*>(hit.object) : nullptr;
	if (!pEntity || !pEntity->IsLight() || xmlNode->getChildCount() == 0)
		return;

	LensFlareUtil::SClipboardData clipboardData;
	clipboardData.FillThisFromXmlNode(xmlNode->getChild(0));
	auto* pLensFlareItem = static_cast<CLensFlareItem*>(GetIEditorImpl()->GetLensFlareManager()->FindItemByName(clipboardData.m_LensFlareFullPath));
	if (!pLensFlareItem)
		return;

	CUndo undo("Assign a lens flare item to a light entity");
	pEntity->ApplyOptics(clipboardData.m_LensFlareFullPath, pLensFlareItem->GetOptics());
}

bool CLensFlareItemTree::SelectItemByCursorPos(bool* pOutChanged)
{
	QTreeWidgetItem* pOldItem = currentItem();
	QTreeWidgetItem* pItem = LensFlareUtil::GetTreeItemByHitTest(*this);
	if (!pItem)
		return false;
	setCurrentItem(pItem);
	if (pOutChanged)
		*pOutChanged = pOldItem != pItem;
	return true;
}

void CLensFlareItemTree::UpdateDraggingFromOtherWindow()
{
	bool changed = false;
	SelectItemByCursorPos(&changed);
	if (QTreeWidgetItem* pItem = currentItem())
	{
		if (pItem->childCount() && !pItem->isExpanded())
		{
			pItem->setExpanded(true);
			changed = true;
		}
	}
	if (changed)
		viewport()->update();
}
