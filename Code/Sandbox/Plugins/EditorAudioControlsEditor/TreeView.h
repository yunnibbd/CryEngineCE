// Copyright 2017-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include "Common/SharedData.h"
#include <QAdvancedTreeView.h>

namespace ACE
{
class CAudioTreeView final : public QAdvancedTreeView
{
	Q_OBJECT

public:

	CAudioTreeView() = delete;
	CAudioTreeView(CAudioTreeView const&) = delete;
	CAudioTreeView(CAudioTreeView&&) = delete;
	CAudioTreeView& operator=(CAudioTreeView const&) = delete;
	CAudioTreeView& operator=(CAudioTreeView&&) = delete;

	explicit CAudioTreeView(QWidget* pParent);
	explicit CAudioTreeView(QWidget* pParent, QAdvancedTreeView::BehaviorFlags flags);
	virtual ~CAudioTreeView() override = default;

	bool IsEditing() const { return state() == QAbstractItemView::EditingState; }

	void ExpandSelection();
	void CollapseSelection();

	void BackupExpanded();
	void RestoreExpanded();

	void BackupSelection();
	void RestoreSelection();

	void SetNameColumn(int nameColumn) { m_nameColumn = nameColumn; }

private:

	ControlId GetItemId(QModelIndex const& index) const;

	void      ExpandSelectionRecursively(QModelIndexList const& indexList);
	void      CollapseSelectionRecursively(QModelIndexList const& indexList);

	void      BackupExpandedRecursively(QModelIndex const& index);
	void      RestoreExpandedRecursively(QModelIndex const& index);
	void      RestoreSelectionRecursively(QModelIndex const& index);

	int             m_nameColumn;
	QSet<ControlId> m_expandedBackup;
	QSet<ControlId> m_selectionBackup;
};
} // namespace ACE
