// Copyright 2026 CryEngine contributors. All rights reserved.

#pragma once

#include <QTreeWidget>

//! Small Qt tree helper used while the legacy Lens Flare editor is migrated.
//! It intentionally exposes domain-neutral traversal helpers so the editor
//! logic does not depend on Win32 tree handles or MFC controls.
class CLensFlareTreeWidget : public QTreeWidget
{
public:
	explicit CLensFlareTreeWidget(QWidget* pParent = nullptr)
		: QTreeWidget(pParent)
	{
		setHeaderHidden(true);
		setUniformRowHeights(true);
		setSelectionMode(QAbstractItemView::SingleSelection);
	}

	QTreeWidgetItem* GetSelectedItem() const { return currentItem(); }
	QTreeWidgetItem* GetRootItem() const { return topLevelItemCount() ? topLevelItem(0) : nullptr; }
	QTreeWidgetItem* GetParentItem(QTreeWidgetItem* pItem) const { return pItem ? pItem->parent() : nullptr; }
	QTreeWidgetItem* GetChildItem(QTreeWidgetItem* pItem) const { return pItem && pItem->childCount() ? pItem->child(0) : nullptr; }

	QTreeWidgetItem* GetNextSiblingItem(QTreeWidgetItem* pItem) const
	{
		if (!pItem)
			return nullptr;
		QTreeWidgetItem* pParent = pItem->parent();
		const int index = pParent ? pParent->indexOfChild(pItem) : indexOfTopLevelItem(pItem);
		const int count = pParent ? pParent->childCount() : topLevelItemCount();
		return index >= 0 && index + 1 < count ? (pParent ? pParent->child(index + 1) : topLevelItem(index + 1)) : nullptr;
	}

	QTreeWidgetItem* GetPrevSiblingItem(QTreeWidgetItem* pItem) const
	{
		if (!pItem)
			return nullptr;
		QTreeWidgetItem* pParent = pItem->parent();
		const int index = pParent ? pParent->indexOfChild(pItem) : indexOfTopLevelItem(pItem);
		return index > 0 ? (pParent ? pParent->child(index - 1) : topLevelItem(index - 1)) : nullptr;
	}

	QTreeWidgetItem* GetFirstVisibleItem() const
	{
		return topLevelItemCount() ? topLevelItem(0) : nullptr;
	}

	QTreeWidgetItem* GetNextVisibleItem(QTreeWidgetItem* pItem) const
	{
		return pItem ? itemBelow(pItem) : nullptr;
	}

	QTreeWidgetItem* InsertItem(const QString& text, QTreeWidgetItem* pParent = nullptr)
	{
		auto* pItem = pParent ? new QTreeWidgetItem(pParent) : new QTreeWidgetItem(this);
		pItem->setText(0, text);
		pItem->setFlags(pItem->flags() | Qt::ItemIsEditable | Qt::ItemIsUserCheckable);
		pItem->setCheckState(0, Qt::Checked);
		return pItem;
	}

	QTreeWidgetItem* InsertItem(const QString& text, int, int, QTreeWidgetItem* pParent = nullptr)
	{
		return InsertItem(text, pParent);
	}

	void SelectItem(QTreeWidgetItem* pItem)
	{
		setCurrentItem(pItem);
		if (pItem)
			pItem->setSelected(true);
	}

	bool ItemHasChildren(QTreeWidgetItem* pItem) const { return pItem && pItem->childCount() > 0; }
	bool Expand(QTreeWidgetItem* pItem)
	{
		if (!pItem)
			return false;
		const bool changed = !pItem->isExpanded();
		pItem->setExpanded(true);
		return changed;
	}

	void SetItemData(QTreeWidgetItem* pItem, quintptr value)
	{
		if (pItem)
			pItem->setData(0, Qt::UserRole, QVariant::fromValue(value));
	}

	quintptr GetItemData(QTreeWidgetItem* pItem) const
	{
		return pItem ? pItem->data(0, Qt::UserRole).value<quintptr>() : 0;
	}

	void SetCheck(QTreeWidgetItem* pItem, bool checked)
	{
		if (pItem)
			pItem->setCheckState(0, checked ? Qt::Checked : Qt::Unchecked);
	}

	bool GetCheck(QTreeWidgetItem* pItem) const { return pItem && pItem->checkState(0) == Qt::Checked; }
	QString GetItemText(QTreeWidgetItem* pItem) const { return pItem ? pItem->text(0) : QString(); }
	void SetItemText(QTreeWidgetItem* pItem, const QString& text) { if (pItem) pItem->setText(0, text); }
	void EditLabel(QTreeWidgetItem* pItem) { if (pItem) editItem(pItem, 0); }
	void DeleteAllItems() { clear(); }
	void DeleteItem(QTreeWidgetItem* pItem) { delete pItem; }
	void RedrawWindow() { viewport()->update(); }
	void EnsureVisible(QTreeWidgetItem* pItem) { if (pItem) scrollToItem(pItem); }
	void SortChildren(QTreeWidgetItem* pItem) { if (pItem) pItem->sortChildren(0, Qt::AscendingOrder); }
};
