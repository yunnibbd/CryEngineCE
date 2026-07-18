// Copyright 2005-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "SelectGameTokenDialog.h"

#include "IEditorImpl.h"
#include "HyperGraph/FlowGraph.h"
#include "HyperGraphEditorWnd.h"

#include <GameTokens/GameTokenItem.h>
#include <GameTokens/GameTokenManager.h>
#include <IDataBaseItem.h>
#include <IDataBaseLibrary.h>
#include <IDataBaseManager.h>

#include <QDialogButtonBox>
#include <QPushButton>
#include <QTreeWidget>
#include <QVBoxLayout>

namespace
{
constexpr int TokenNameRole = Qt::UserRole;

QTreeWidgetItem* AddTreeItem(QTreeWidget& tree, QTreeWidgetItem* pParent, const QString& text)
{
	auto* pItem = pParent ? new QTreeWidgetItem(pParent) : new QTreeWidgetItem(&tree);
	pItem->setText(0, text);
	return pItem;
}

void MarkAsToken(QTreeWidgetItem& item, const QString& tokenName)
{
	item.setData(0, TokenNameRole, tokenName);
	QFont font = item.font(0);
	font.setBold(true);
	item.setFont(0, font);
}
}

CSelectGameTokenDialog::CSelectGameTokenDialog(QWidget* pParent)
	: QDialog(pParent)
{
	setWindowTitle(tr("Select Game Token"));
	resize(520, 620);

	auto* pLayout = new QVBoxLayout(this);
	m_pTree = new QTreeWidget(this);
	m_pTree->setHeaderHidden(true);
	m_pTree->setUniformRowHeights(true);
	pLayout->addWidget(m_pTree, 1);

	m_pButtonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
	m_pButtonBox->button(QDialogButtonBox::Ok)->setEnabled(false);
	pLayout->addWidget(m_pButtonBox);

	connect(m_pTree, &QTreeWidget::currentItemChanged, this,
	        [this](QTreeWidgetItem* pCurrent) { OnCurrentItemChanged(pCurrent); });
	connect(m_pTree, &QTreeWidget::itemDoubleClicked, this,
	        [this](QTreeWidgetItem* pItem)
	        {
		        OnCurrentItemChanged(pItem);
		        if (!m_selectedItem.isEmpty())
			        accept();
	        });
	connect(m_pButtonBox, &QDialogButtonBox::accepted, this, &QDialog::accept);
	connect(m_pButtonBox, &QDialogButtonBox::rejected, this, &QDialog::reject);
}

void CSelectGameTokenDialog::PreSelectGameToken(const QString& name)
{
	m_preselect = name;
	ReloadGameTokens();
}

void CSelectGameTokenDialog::ReloadGameTokens()
{
	m_pTree->clear();
	m_selectedItem.clear();
	QTreeWidgetItem* pSelectedItem = nullptr;
	QHash<QString, QTreeWidgetItem*> treeItems;

	CWnd* pWnd = GetIEditorImpl()->FindView("Flow Graph");
	if (pWnd && pWnd->IsKindOf(RUNTIME_CLASS(CHyperGraphDialog)))
	{
		auto* pHyperGraphDialog = static_cast<CHyperGraphDialog*>(pWnd);
		if (CHyperGraphView* pGraphView = pHyperGraphDialog->GetGraphView())
		{
			CHyperGraph* pGraph = pGraphView->GetGraph();
			if (pGraph && pGraph->IsFlowGraph())
			{
				IFlowGraph* pFlowGraph = static_cast<CHyperFlowGraph*>(pGraph)->GetIFlowGraph();
				const size_t tokenCount = pFlowGraph->GetGraphTokenCount();
				if (tokenCount > 0)
				{
					QTreeWidgetItem* pGraphTokens = AddTreeItem(*m_pTree, nullptr, tr("Graph Tokens"));
					for (size_t i = 0; i < tokenCount; ++i)
					{
						const QString tokenName = QString::fromUtf8(pFlowGraph->GetGraphToken(i)->name.c_str());
						QTreeWidgetItem* pItem = AddTreeItem(*m_pTree, pGraphTokens, tokenName);
						MarkAsToken(*pItem, tokenName);
						if (!m_preselect.isEmpty() && m_preselect.compare(tokenName, Qt::CaseInsensitive) == 0)
							pSelectedItem = pItem;
					}
				}
			}
		}
	}

	CGameTokenManager* pManager = GetIEditorImpl()->GetGameTokenManager();
	IDataBaseItemEnumerator* pEnumerator = pManager->GetItemEnumerator();
	std::map<string, CGameTokenItem*> items;
	for (IDataBaseItem* pItem = pEnumerator->GetFirst(); pItem; pItem = pEnumerator->GetNext())
	{
		auto* pToken = static_cast<CGameTokenItem*>(pItem);
		items[pToken->GetFullName().GetString()] = pToken;
	}
	pEnumerator->Release();

	for (const auto& entry : items)
	{
		CGameTokenItem* pToken = entry.second;
		QTreeWidgetItem* pParent = nullptr;

		string libraryName;
		if (IDataBaseLibrary* pLibrary = pToken->GetLibrary())
			libraryName = pLibrary->GetName();
		const string& groupName = pToken->GetGroupName();

		if (!libraryName.IsEmpty())
		{
			const QString key = QString::fromUtf8(libraryName.c_str());
			pParent = treeItems.value(key, nullptr);
			if (!pParent)
			{
				pParent = AddTreeItem(*m_pTree, nullptr, key);
				treeItems.insert(key, pParent);
			}
		}

		if (!groupName.IsEmpty())
		{
			string combinedName = libraryName;
			if (!combinedName.IsEmpty())
				combinedName += ".";
			combinedName += groupName;
			const QString key = QString::fromUtf8(combinedName.c_str());
			QTreeWidgetItem* pGroup = treeItems.value(key, nullptr);
			if (!pGroup)
			{
				pGroup = AddTreeItem(*m_pTree, pParent, QString::fromUtf8(groupName.c_str()));
				treeItems.insert(key, pGroup);
			}
			pParent = pGroup;
		}

		string shortName = pToken->GetName();
		const int groupPrefix = shortName.Find(groupName + ".");
		if (groupPrefix >= 0)
			shortName = shortName.Mid(groupName.GetLength() + 1);

		const QString fullName = QString::fromUtf8(pToken->GetFullName().GetString());
		QTreeWidgetItem* pItem = AddTreeItem(*m_pTree, pParent, QString::fromUtf8(shortName.c_str()));
		MarkAsToken(*pItem, fullName);
		if (!m_preselect.isEmpty() && m_preselect.compare(fullName, Qt::CaseInsensitive) == 0)
			pSelectedItem = pItem;
	}

	if (pSelectedItem)
	{
		for (QTreeWidgetItem* pParent = pSelectedItem->parent(); pParent; pParent = pParent->parent())
			pParent->setExpanded(true);
		m_pTree->setCurrentItem(pSelectedItem);
		m_pTree->scrollToItem(pSelectedItem);
	}
}

void CSelectGameTokenDialog::OnCurrentItemChanged(QTreeWidgetItem* pCurrent)
{
	m_selectedItem = pCurrent ? pCurrent->data(0, TokenNameRole).toString() : QString();
	m_pButtonBox->button(QDialogButtonBox::Ok)->setEnabled(!m_selectedItem.isEmpty());
}
