// Copyright 2017-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "HyperGraphEditorNodeList.h"
#include "IEditorImpl.h"

#include "HyperGraph/FlowGraphManager.h"
#include "HyperGraph/FlowGraphNode.h"
#include "HyperGraphEditorWnd.h"

#include <QCursor>
#include <QDrag>
#include <QHash>
#include <QMimeData>

namespace
{
constexpr int NodeClassRole = Qt::UserRole;

QString NodeListToQString(const CString& value)
{
	return QString::fromLocal8Bit(value.GetString());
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
	setSelectionMode(QAbstractItemView::SingleSelection);
	setDragEnabled(true);
	setDragDropMode(QAbstractItemView::DragOnly);
	setRootIsDecorated(true);
	setUniformRowHeights(true);
	setExpandsOnDoubleClick(true);
}

void CHyperGraphComponentsReportCtrl::SetSearchKeyword(const QString& keyword)
{
	CString searchWords(keyword.toLocal8Bit().constData());
	searchWords.MakeLower();

	m_searchKeywords.clear();
	int position = 0;
	do
	{
		CString search = searchWords.Tokenize(" ", position);
		search.Trim();
		if (!search.IsEmpty())
			m_searchKeywords.push_back(search);
	}
	while (position != -1);

	Reload();
}

void CHyperGraphComponentsReportCtrl::Reload()
{
	setUpdatesEnabled(false);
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
		CString fullClassName = pFlowNode->GetUIClassName();

		if (!m_searchKeywords.empty())
		{
			CString searchableText = fullClassName;
			searchableText.MakeLower();
			bool matches = true;
			for (const CString& word : m_searchKeywords)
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
		CString segment = fullClassName.Tokenize(":", position);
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
				pGroup->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);
				groups.insert(path, pGroup);
			}
			pParent = pGroup;
			segment = fullClassName.Tokenize(":", position);
		}

		if (!pParent)
			continue;

		CString shortName = fullClassName.Mid(shortNamePosition);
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

	expandToDepth(0);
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

	m_pDialog->CreateNodeFromList(CString(nodeClass.toLocal8Bit().constData()), QCursor::pos());
}
