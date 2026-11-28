// Copyright 2004-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include <QAbstractItemModel>
#include <QFontMetrics>
#include <QIcon>
#include <QPainter>
#include <QPalette>
#include <QStyle>
#include <QTreeView>

namespace TreeBranchRenderer
{
inline bool HasVisibleRow(const QTreeView& tree, const QModelIndex& parent, int firstRow)
{
	const int rowCount = tree.model()->rowCount(parent);
	for (int row = firstRow; row < rowCount; ++row)
	{
		if (!tree.isRowHidden(row, parent))
			return true;
	}
	return false;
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
	const int rowEndY = rect.top() + rect.height();
	const QModelIndex parentIndex = index.parent();
	int branchX = rect.right() - indentation / 2;

	// Ancestor lines continue through this row only when the ancestor has a
	// following sibling. This recreates the native TVS_HASLINES hierarchy.
	for (QModelIndex parent = parentIndex; parent.isValid(); parent = parent.parent())
	{
		branchX -= indentation;
		if (!drawTopLevelLines && !parent.parent().isValid())
			continue;
		if (HasVisibleRow(tree, parent.parent(), parent.row() + 1))
			pPainter->drawLine(branchX, rect.top(), branchX, rowEndY);
	}

	branchX = rect.right() - indentation / 2;
	if (parentIndex.isValid() || drawTopLevelLines)
	{
		const bool connectsAbove = parentIndex.isValid() || index.row() > 0;
		const bool connectsBelow = HasVisibleRow(tree, parentIndex, index.row() + 1);
		if (connectsAbove || connectsBelow)
			pPainter->drawLine(branchX, connectsAbove ? rect.top() : centerY, branchX, connectsBelow ? rowEndY : centerY);
		pPainter->drawLine(branchX, centerY, rect.right(), centerY);
	}

	if (HasVisibleRow(tree, index, 0))
	{
		const bool expanded = tree.isExpanded(index);
		if (expanded)
		{
			// Join this row to the first child at the next indentation level.
			const int childBranchX = branchX + indentation;
			const QIcon icon = index.data(Qt::DecorationRole).value<QIcon>();
			const int smallIconSize = tree.style()->pixelMetric(QStyle::PM_SmallIconSize, nullptr, &tree);
			const QSize iconSize = tree.iconSize().isValid() ? tree.iconSize() : QSize(smallIconSize, smallIconSize);
			const int contentHeight = icon.isNull() ? tree.fontMetrics().height() : icon.actualSize(iconSize).height();
			const int stemTop = qMin(rowEndY, rect.top() + (rect.height() + contentHeight) / 2);
			pPainter->drawLine(childBranchX, stemTop, childBranchX, rowEndY);
		}

		constexpr int indicatorSize = 9;
		const QRect indicatorRect(branchX - indicatorSize / 2, centerY - indicatorSize / 2,
		                          indicatorSize, indicatorSize);
		pPainter->setPen(QPen(lineColor));
		pPainter->setBrush(tree.palette().color(QPalette::Base));
		pPainter->drawRect(indicatorRect);
		pPainter->drawLine(indicatorRect.left() + 2, centerY, indicatorRect.right() - 2, centerY);
		if (!expanded)
			pPainter->drawLine(branchX, indicatorRect.top() + 2, branchX, indicatorRect.bottom() - 2);
	}

	pPainter->restore();
}

inline void DrawGreen(const QTreeView& tree, QPainter* pPainter, const QRect& rect, const QModelIndex& index)
{
	Draw(tree, pPainter, rect, index, QColor(104, 215, 142), Qt::SolidLine, false);
}
}
