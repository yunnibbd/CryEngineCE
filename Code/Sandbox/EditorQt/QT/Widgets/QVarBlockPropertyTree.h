// Copyright 2006-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include <EditorCommonAPI.h>
#include <Util/Variable.h>

#include <QHash>
#include <QSet>
#include <QTreeWidget>

#include <functional>
#include <vector>

//! Qt property editor for the legacy CVarBlock/IVariable model.
//!
//! This class is the migration boundary between legacy editor data models and
//! Qt UI. New panels can keep their existing variable blocks without depending
//! on the former property-control implementation.
class EDITOR_COMMON_API QVarBlockPropertyTree : public QTreeWidget
{
public:
	explicit QVarBlockPropertyTree(QWidget* pParent = nullptr);
	~QVarBlockPropertyTree() override;

	void SetVarBlock(CVarBlock* pVarBlock);
	void ReplaceVarBlock(IVariable* pParentVariable, CVarBlock* pVarBlock);
	void Clear();
	void Flush();
	void ReloadValues();
	void ClearSelection();
	void SetRootName(const QString& rootName);
	void SetScriptDefault(IVariable* pVariable, const char* pDefaultValue);
	bool ContainsVariable(IVariable* pVariable) const;
	void SelectVariable(IVariable* pVariable);
	void SetVariableExpanded(IVariable* pVariable, bool expanded);
	IVariable* GetSelectedVariable() const;
	IVariable* GetParentVariable(IVariable* pVariable) const;

	void SetReadOnly(bool readOnly);
	void SetDisplayOnlyModified(bool displayOnlyModified);
	void SetUpdatesEnabled(bool enabled);
	void SetUpdateCallback(std::function<void(IVariable*)> callback);
	void SetSelectionCallback(std::function<void(IVariable*)> callback);
	void SetUndoCallback(std::function<void(IVariable*)> callback);
	void SetEnterCallback(std::function<void()> callback);

	int GetVisibleHeight() const;

protected:
	bool eventFilter(QObject* pWatched, QEvent* pEvent) override;

private:
	void Rebuild();
	void DetachVariables();
	void AddVariable(IVariable* pVariable, QTreeWidgetItem* pParent);
	void TrackVariable(IVariable* pVariable);
	QWidget* CreateEditor(IVariable* pVariable);
	void UpdateEditor(IVariable* pVariable);
	void CommitDisplayValue(IVariable* pVariable, const QString& value);
	void OnVariableChanged(IVariable* pVariable);
	void ApplyModifiedFilter();
	void ClearUnmodifiedEditor(IVariable* pVariable);

	CVarBlockPtr                         m_pVarBlock;
	std::vector<IVariablePtr>            m_variables;
	QSet<IVariable*>                     m_trackedVariables;
	QSet<IVariable*>                     m_modifiedVariables;
	QHash<IVariable*, QTreeWidgetItem*>  m_items;
	QHash<IVariable*, QWidget*>          m_editors;
	QHash<IVariable*, CVarBlockPtr>      m_replacementBlocks;
	std::function<void(IVariable*)>      m_updateCallback;
	std::function<void(IVariable*)>      m_selectionCallback;
	std::function<void(IVariable*)>      m_undoCallback;
	std::function<void()>                m_enterCallback;
	bool                                m_readOnly = false;
	bool                                m_displayOnlyModified = false;
	bool                                m_updatesEnabled = true;
	bool                                m_updatingEditors = false;
};
