// Copyright 2017-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "HyperGraphEditorNodeList.h"
#include "IEditorImpl.h"

#include "HyperGraph/FlowGraphManager.h"
#include "HyperGraph/FlowGraphNode.h"
#include "HyperGraphEditorWnd.h"
#include "FlowGraphTreeBranchRenderer.h"

#include <CryIcon.h>

#include <QCursor>
#include <QDrag>
#include <QHash>
#include <QHeaderView>
#include <QMimeData>

namespace
{
constexpr int NodeClassRole = Qt::UserRole;

QString NodeListToQString(const string& value)
{
	return QString::fromLocal8Bit(value.c_str());
}

struct NodeFilter
{
	explicit NodeFilter(uint32 mask)
		: mask(mask)
	{}

	bool Visit(CHyperNode* pNode)
	{
		if (pNode->IsEditorSpecialNode())
			return false;

		const CFlowNode* pFlowNode = static_cast<CFlowNode*>(pNode);
		return (pFlowNode->GetCategory() & mask) != 0;
	}

	uint32 mask;
};

QColor GetCategoryColor(uint32 category)
{
	switch (category)
	{
	case EFLN_APPROVED:
		return QColor(104, 215, 142);
	case EFLN_ADVANCED:
		return QColor(104, 162, 255);
	case EFLN_DEBUG:
		return QColor(220, 180, 20);
	case EFLN_OBSOLETE:
		return QColor(255, 0, 0);
	default:
		return QColor();
	}
}
}

CHyperGraphComponentsReportCtrl::CHyperGraphComponentsReportCtrl(QWidget* pParent)
	: QTreeWidget(pParent)
{
	setColumnCount(2);
	setHeaderLabels({ tr("Node"), tr("Category") });
	setHeaderHidden(true);
	header()->setStretchLastSection(false);
	header()->setSectionResizeMode(0, QHeaderView::Stretch);
	header()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
	setSelectionMode(QAbstractItemView::SingleSelection);
	setDragEnabled(true);
	setDragDropMode(QAbstractItemView::DragOnly);
	setRootIsDecorated(true);
	setItemsExpandable(true);
	setIndentation(15);
	setStyleSheet(QStringLiteral("QTreeWidget::item { min-height: 20px; }"));
	setUniformRowHeights(true);
	setExpandsOnDoubleClick(true);
}

void CHyperGraphComponentsReportCtrl::drawBranches(QPainter* pPainter, const QRect& rect, const QModelIndex& index) const
{
	QTreeWidget::drawBranches(pPainter, rect, index);
	FlowGraphTreeBranchRenderer::Draw(*this, pPainter, rect, index, QColor(104, 215, 142), Qt::SolidLine, false);
}

void CHyperGraphComponentsReportCtrl::SetSearchKeyword(const QString& keyword)
{
	string searchWords(keyword.toLocal8Bit().constData());
	searchWords.MakeLower();

	m_searchKeywords.clear();
	int position = 0;
	do
	{
		string search = searchWords.Tokenize(" ", position);
		search.Trim();
		if (!search.empty())
			m_searchKeywords.push_back(search);
	}
	while (position != -1);

	Reload();
}

void CHyperGraphComponentsReportCtrl::Reload()
{
	setUpdatesEnabled(false);
	setSortingEnabled(false);
	clear();

	QHash<QString, QTreeWidgetItem*> groups;
	CFlowGraphManager* pManager = GetIEditorImpl()->GetFlowGraphManager();
	std::vector<THyperNodePtr> prototypes;
	NodeFilter filter(m_mask);
	pManager->GetPrototypesEx(prototypes, true, functor_ret(filter, &NodeFilter::Visit));

	for (const THyperNodePtr& pPrototype : prototypes)
	{
		const CHyperNode* pNode = pPrototype;
		const CFlowNode* pFlowNode = static_cast<const CFlowNode*>(pNode);
		string fullClassName = pFlowNode->GetUIClassName();

		if (!m_searchKeywords.empty())
		{
			string searchableText = fullClassName;
			searchableText.MakeLower();
			bool matches = true;
			for (const string& word : m_searchKeywords)
			{
				if (searchableText.Find(word) < 0)
				{
					matches = false;
					break;
				}
			}
			if (!matches)
				continue;
		}

		int position = 0;
		const int length = fullClassName.GetLength();
		string segment = fullClassName.Tokenize(":", position);
		if (position < 0 || position >= length)
		{
			fullClassName.Insert(0, "Misc:");
			position = 0;
			segment = fullClassName.Tokenize(":", position);
		}

		QString path;
		QTreeWidgetItem* pParent = nullptr;
		int shortNamePosition = position;
		while (position >= 0 && position < fullClassName.GetLength())
		{
			path += NodeListToQString(segment) + ":";
			shortNamePosition = position;

			QTreeWidgetItem* pGroup = groups.value(path, nullptr);
			if (!pGroup)
			{
				pGroup = pParent ? new QTreeWidgetItem(pParent) : new QTreeWidgetItem(this);
				pGroup->setText(0, NodeListToQString(segment));
				pGroup->setIcon(0, CryIcon("icons:General/Folder_Tree.ico"));
				pGroup->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);
				groups.insert(path, pGroup);
			}
			pParent = pGroup;
			segment = fullClassName.Tokenize(":", position);
		}

		if (!pParent)
			continue;

		string shortName = fullClassName.Mid(shortNamePosition);
		auto* pNodeItem = new QTreeWidgetItem(pParent);
		pNodeItem->setText(0, NodeListToQString(shortName));
		pNodeItem->setText(1, QString::fromLocal8Bit(pFlowNode->GetCategoryName()));
		pNodeItem->setData(0, NodeClassRole, QString::fromLocal8Bit(pFlowNode->GetClassName()));
		pNodeItem->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable | Qt::ItemIsDragEnabled);

		const QColor color = GetCategoryColor(pFlowNode->GetCategory());
		if (color.isValid())
		{
			pNodeItem->setForeground(0, color);
			pNodeItem->setForeground(1, color);
		}
	}

	setSortingEnabled(true);
	sortItems(0, Qt::AscendingOrder);
	if (m_searchKeywords.empty())
		collapseAll();
	else
		expandAll();
	setUpdatesEnabled(true);
}

void CHyperGraphComponentsReportCtrl::startDrag(Qt::DropActions)
{
	QTreeWidgetItem* pItem = currentItem();
	if (!pItem || !m_pDialog)
		return;

	const QString nodeClass = pItem->data(0, NodeClassRole).toString();
	if (nodeClass.isEmpty())
		return;

	auto* pMimeData = new QMimeData();
	pMimeData->setData("application/x-cryengine-flowgraph-node", nodeClass.toUtf8());
	pMimeData->setText(nodeClass);

	QDrag drag(this);
	drag.setMimeData(pMimeData);
	drag.exec(Qt::CopyAction);

	m_pDialog->CreateNodeFromList(nodeClass.toUtf8().constData(), QCursor::pos());
}
