// Copyright 2012-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include <CryRenderer/IFlares.h>
#include "LensFlareAtomicList.h"
#include "LensFlareUtil.h"
#include "LensFlareEditor.h"
#include "LensFlareElementTree.h"
#include "LensFlareItemTree.h"
#include <Util/Image.h>
#include <Util/ImageUtil.h>
#include <IUndoObject.h>

#include <QApplication>
#include <QMouseEvent>
#include <QStyle>

namespace
{
constexpr int FlareTypeRole = Qt::UserRole;
}

CLensFlareAtomicList::CLensFlareAtomicList(QWidget* pParent)
	: QListWidget(pParent)
{
	setViewMode(QListView::IconMode);
	setIconSize(QSize(96, 96));
	setGridSize(QSize(100, 112));
	setResizeMode(QListView::Adjust);
	setMovement(QListView::Static);
	setSelectionMode(QAbstractItemView::SingleSelection);
	setWordWrap(true);
}

bool CLensFlareAtomicList::InsertItem(const FlareInfo& flareInfo)
{
	QIcon icon = style()->standardIcon(QStyle::SP_FileIcon);
	if (flareInfo.imagename)
	{
		CImageEx image;
		if (CImageUtil::LoadImage(flareInfo.imagename, image))
		{
			icon = QPixmap::fromImage(image.ToQImage().copy());
		}
	}

	auto* pItem = new QListWidgetItem(icon, QString::fromUtf8(flareInfo.name), this);
	pItem->setData(FlareTypeRole, static_cast<int>(flareInfo.type));
	pItem->setTextAlignment(Qt::AlignHCenter);
	return true;
}

void CLensFlareAtomicList::FillAtomicItems()
{
	clear();
	const FlareInfoArray::Props array = FlareInfoArray::Get();
	for (size_t i = 0; i < array.size; ++i)
	{
		const FlareInfo& flareInfo = array.p[i];
		if (LensFlareUtil::IsElement(flareInfo.type))
			InsertItem(flareInfo);
	}
}

void CLensFlareAtomicList::mousePressEvent(QMouseEvent* pEvent)
{
	QListWidget::mousePressEvent(pEvent);
	if (pEvent->button() == Qt::LeftButton)
	{
		m_dragStartPosition = pEvent->pos();
		m_dragging = false;
	}
}

void CLensFlareAtomicList::mouseMoveEvent(QMouseEvent* pEvent)
{
	if ((pEvent->buttons() & Qt::LeftButton) && currentItem())
	{
		if (!m_dragging && (pEvent->pos() - m_dragStartPosition).manhattanLength() >= QApplication::startDragDistance())
			m_dragging = true;
		if (m_dragging)
		{
			OnDraggingItem(pEvent->pos());
			return;
		}
	}
	QListWidget::mouseMoveEvent(pEvent);
}

void CLensFlareAtomicList::mouseReleaseEvent(QMouseEvent* pEvent)
{
	if (m_dragging && pEvent->button() == Qt::LeftButton)
	{
		OnDropItem(pEvent->pos());
		m_dragging = false;
		return;
	}
	QListWidget::mouseReleaseEvent(pEvent);
}

void CLensFlareAtomicList::OnDropItem(const QPoint& point)
{
	CLensFlareEditor* pEditor = CLensFlareEditor::GetLensFlareEditor();
	QListWidgetItem* pItem = currentItem();
	if (!pEditor || !pItem)
		return;

	const QPoint screenPoint = mapToGlobal(point);
	const EFlareType flareType = static_cast<EFlareType>(pItem->data(FlareTypeRole).toInt());
	CUndo undo("Add Atomic Lens Flare Item");

	if (pEditor->IsPointInLensFlareElementTree(screenPoint))
	{
		if (CLensFlareElementTree* pElementTree = pEditor->GetLensFlareElementTree())
			pElementTree->AddElement(flareType);
	}
	else if (pEditor->IsPointInLensFlareItemTree(screenPoint))
	{
		pEditor->AddNewItemByAtomicOptics(flareType);
	}
}

void CLensFlareAtomicList::OnDraggingItem(const QPoint& point)
{
	CLensFlareEditor* pEditor = CLensFlareEditor::GetLensFlareEditor();
	if (!pEditor)
		return;

	const QPoint screenPoint = mapToGlobal(point);
	if (pEditor->IsPointInLensFlareElementTree(screenPoint))
	{
		if (CLensFlareElementTree* pElementTree = pEditor->GetLensFlareElementTree())
			pElementTree->UpdateDraggingFromOtherWindow();
	}
	else if (pEditor->IsPointInLensFlareItemTree(screenPoint))
	{
		pEditor->GetLensFlareItemTree()->UpdateDraggingFromOtherWindow();
	}
}
