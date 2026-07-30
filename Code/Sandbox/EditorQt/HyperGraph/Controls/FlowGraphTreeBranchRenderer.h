// Copyright 2004-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include <QAbstractItemModel>
#include <QPainter>
#include <QPalette>
#include <QTreeView>

namespace FlowGraphTreeBranchRenderer
{
inline bool HasNextSibling(const QModelIndex& index)
{
	const QAbstractItemModel* pModel = index.model();
	return pModel && index.row() + 1 < pModel->rowCount(index.parent());
}

inline void Draw(const QTreeView& tree, QPainter* pPainter, const QRect& rect, const QModelIndex& index,
                 const QColor& requestedLineColor = QColor(), Qt::PenStyle lineStyle = Qt::DotLine,
                 bool drawTopLevelLines = true)
{
	if (!pPainter || !index.isValid() || rect.isEmpty() || tree.layoutDirection() == Qt::RightToLeft)
		return;

	const int indentation = tree.indentation();
	if (indentation <= 0)
		return;

	QColor lineColor = requestedLineColor;
	if (!lineColor.isValid())
	{
		lineColor = tree.palette().color(QPalette::Midlight);
		if (lineColor.value() < 110)
			lineColor = QColor(145, 145, 145);
	}

	pPainter->save();
	QPen branchPen(lineColor);
	branchPen.setStyle(lineStyle);
	branchPen.setCosmetic(true);
	pPainter->setPen(branchPen);

	const int centerY = rect.center().y();
	int branchX = rect.right() - indentation / 2;

	// Ancestor lines continue through this row only when the ancestor has a
	// following sibling. This recreates the native TVS_HASLINES hierarchy.
	for (QModelIndex parent = index.parent(); parent.isValid(); parent = parent.parent())
	{
		branchX -= indentation;
		if (!drawTopLevelLines && !parent.parent().isValid())
			continue;
		if (HasNextSibling(parent))
			pPainter->drawLine(branchX, rect.top(), branchX, rect.bottom());
	}

	branchX = rect.right() - indentation / 2;
	const bool isTopLevel = !index.parent().isValid();
	const bool hasPreviousSibling = index.row() > 0;
	const bool hasNextSibling = HasNextSibling(index);
	const bool connectFirstChildToParent = index.row() == 0
	                                       && index.parent().isValid() && !index.parent().parent().isValid();
	if (!isTopLevel || drawTopLevelLines)
	{
		if (hasPreviousSibling || hasNextSibling || connectFirstChildToParent)
		{
			pPainter->drawLine(branchX, (hasPreviousSibling || connectFirstChildToParent) ? rect.top() : centerY,
			                   branchX, hasNextSibling ? rect.bottom() : centerY);
		}
		pPainter->drawLine(branchX, centerY, rect.right(), centerY);
	}

	if (tree.model() && tree.model()->hasChildren(index))
	{
		constexpr int indicatorSize = 9;
		const QRect indicatorRect(branchX - indicatorSize / 2, centerY - indicatorSize / 2,
		                          indicatorSize, indicatorSize);
		pPainter->setPen(QPen(lineColor));
		pPainter->setBrush(tree.palette().color(QPalette::Base));
		pPainter->drawRect(indicatorRect);
		pPainter->drawLine(indicatorRect.left() + 2, centerY, indicatorRect.right() - 2, centerY);
		if (!tree.isExpanded(index))
			pPainter->drawLine(branchX, indicatorRect.top() + 2, branchX, indicatorRect.bottom() - 2);
	}

	pPainter->restore();
}
}
