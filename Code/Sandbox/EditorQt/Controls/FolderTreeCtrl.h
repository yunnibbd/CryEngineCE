// Copyright 2012-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include "Util/FileChangeMonitor.h"
#include <CryCore/StlUtils.h>
#include <CryString/CryString.h>

#include <QTreeWidget>

#include <map>
#include <memory>
#include <vector>

class CFolderTreeCtrl : public QTreeWidget, public CFileChangeMonitorListener
{
public:
	CFolderTreeCtrl(const std::vector<string>& folders, const string& fileNameSpec,
	                const string& rootName, bool disableMonitor = false, bool flatTree = true,
	                QWidget* pParent = nullptr);
	~CFolderTreeCtrl() override;

	string GetPath(QTreeWidgetItem* pItem) const;
	bool IsFolder(QTreeWidgetItem* pItem) const;
	bool IsFile(QTreeWidgetItem* pItem) const { return pItem && !IsFolder(pItem); }

private:
	class CTreeItem
	{
		friend struct std::default_delete<CTreeItem>;
	public:
		CTreeItem(CFolderTreeCtrl& tree, const string& path);
		CTreeItem(CFolderTreeCtrl& tree, CTreeItem* pParent, const string& name, const string& path, bool folder);

		void Remove();
		CTreeItem* AddChild(const string& name, const string& path, bool folder);
		void RemoveChild(CTreeItem* pItem);
		bool HasChildren() const { return !m_children.empty(); }
		const string& GetPath() const { return m_path; }
		QTreeWidgetItem* Item() const { return m_pItem; }

	private:
		~CTreeItem();

		CFolderTreeCtrl&                        m_tree;
		QTreeWidgetItem*                       m_pItem;
		CTreeItem*                              m_pParent;
		string                                  m_path;
		std::vector<std::unique_ptr<CTreeItem>> m_children;
	};

	void OnFileMonitorChange(const SFileChangeInfo& change) override;
	void ShowContextMenu(const QPoint& point);
	void InitTree();
	void LoadTreeRec(const string& currentFolder);
	void AddItem(const string& path);
	void RemoveItem(const string& path);
	CTreeItem* GetItem(const string& path);
	string CalculateFolderFullPath(const std::vector<string>& folders, int index);
	CTreeItem* CreateFolderItems(const string& folder);
	void RemoveEmptyFolderItems(const string& folder);
	void Edit(const string& path);
	void ShowInExplorer(const string& path);

	bool                       m_disableMonitor;
	bool                       m_flatTree;
	std::unique_ptr<CTreeItem> m_rootTreeItem;
	string                     m_fileNameSpec;
	std::vector<string>        m_folders;
	string                     m_rootName;
	std::map<string, CTreeItem*, stl::less_stricmp<string>> m_pathToTreeItem;
};
