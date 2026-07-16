// Copyright 2018-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include "ItemModel.h"
#include "../Common/SharedData.h"
#include <QAdvancedTreeView.h>

namespace ACE
{
namespace Impl
{
namespace PortAudio
{
constexpr int g_nameColumn = static_cast<int>(CItemModel::EColumns::Name);

class CAudioTreeView final : public QAdvancedTreeView
{
public:

	CAudioTreeView() = delete;
	CAudioTreeView(CAudioTreeView const&) = delete;
	CAudioTreeView(CAudioTreeView&&) = delete;
	CAudioTreeView& operator=(CAudioTreeView const&) = delete;
	CAudioTreeView& operator=(CAudioTreeView&&) = delete;

	explicit CAudioTreeView(QWidget* const pParent);
	virtual ~CAudioTreeView() override = default;

	void ExpandSelection();
	void CollapseSelection();

	void BackupExpanded();
	void RestoreExpanded();

	void BackupSelection();
	void RestoreSelection();

private:

	ControlId GetItemId(QModelIndex const& index) const;

	void      ExpandSelectionRecursively(QModelIndexList const& indexList);
	void      CollapseSelectionRecursively(QModelIndexList const& indexList);

	void      BackupExpandedRecursively(QModelIndex const& index);
	void      RestoreExpandedRecursively(QModelIndex const& index);
	void      RestoreSelectionRecursively(QModelIndex const& index);

	QSet<ControlId> m_expandedBackup;
	QSet<ControlId> m_selectionBackup;
};
} // namespace PortAudio
} // namespace Impl
} // namespace ACE
