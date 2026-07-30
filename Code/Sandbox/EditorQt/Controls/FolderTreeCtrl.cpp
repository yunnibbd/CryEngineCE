// Copyright 2012-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "FolderTreeCtrl.h"

#include "PathUtils.h"
#include <Util/FileEnum.h>

#include <CrySystem/File/ICryPak.h>
#include <CrySystem/ISystem.h>

#include <QDesktopServices>
#include <QDir>
#include <QMenu>
#include <QProcess>
#include <QStyle>
#include <QUrl>

#include <algorithm>
#include <io.h>

CFolderTreeCtrl::CFolderTreeCtrl(const std::vector<string>& folders, const string& fileNameSpec,
	const string& rootName, bool disableMonitor, bool flatTree, QWidget* pParent)
	: QTreeWidget(pParent)
	, m_disableMonitor(disableMonitor)
	, m_flatTree(flatTree)
	, m_fileNameSpec(fileNameSpec)
	, m_folders(folders)
	, m_rootName(rootName)
{
	setHeaderHidden(true);
	setContextMenuPolicy(Qt::CustomContextMenu);
	connect(this, &QWidget::customContextMenuRequested, this, &CFolderTreeCtrl::ShowContextMenu);

	for (string& folder : m_folders)
	{
		folder = PathUtil::RemoveSlash(PathUtil::ToUnixPath(folder));
		if (!gEnv->pCryPak->IsFolder(folder.c_str()))
			folder.clear();
	}
	InitTree();
}

CFolderTreeCtrl::~CFolderTreeCtrl()
{
	if (!m_disableMonitor)
		CFileChangeMonitor::Instance()->Unsubscribe(this);
	m_rootTreeItem.reset();
}

string CFolderTreeCtrl::GetPath(QTreeWidgetItem* pItem) const
{
	if (!pItem)
		return string();
	auto* pTreeItem = reinterpret_cast<CTreeItem*>(pItem->data(0, Qt::UserRole).value<quintptr>());
	return pTreeItem ? pTreeItem->GetPath() : string();
}

bool CFolderTreeCtrl::IsFolder(QTreeWidgetItem* pItem) const
{
	return pItem && pItem->data(0, Qt::UserRole + 1).toBool();
}

void CFolderTreeCtrl::OnFileMonitorChange(const SFileChangeInfo& change)
{
	const string filePath = PathUtil::ToUnixPath(PathUtil::AbsolutePathToCryPakPath(change.filename));
	for (const string& folder : m_folders)
	{
		if (folder.empty() || filePath.compareNoCase(0, folder.length(), folder) != 0)
			continue;

		if (change.changeType == change.eChangeType_Created || change.changeType == change.eChangeType_RenamedNewName)
		{
			if (gEnv->pCryPak->IsFolder(filePath.c_str()))
				LoadTreeRec(filePath);
			else
				AddItem(filePath);
		}
		else if (change.changeType == change.eChangeType_Deleted || change.changeType == change.eChangeType_RenamedOldName)
			RemoveItem(filePath);
	}
}

void CFolderTreeCtrl::ShowContextMenu(const QPoint& point)
{
	QTreeWidgetItem* pItem = itemAt(point);
	if (!pItem)
		return;

	const string path = GetPath(pItem);
	QMenu menu(this);
	if (IsFile(pItem))
		menu.addAction(tr("Edit"), this, [this, path]() { Edit(path); });
	menu.addAction(tr("Show in Explorer"), this, [this, path]() { ShowInExplorer(path); });
	menu.exec(viewport()->mapToGlobal(point));
}

void CFolderTreeCtrl::InitTree()
{
	m_rootTreeItem.reset(new CTreeItem(*this, m_rootName));
	for (const string& folder : m_folders)
	{
		if (!folder.empty())
			LoadTreeRec(folder);
	}
	if (!m_disableMonitor)
		CFileChangeMonitor::Instance()->Subscribe(this);
	m_rootTreeItem->Item()->setExpanded(true);
}

void CFolderTreeCtrl::LoadTreeRec(const string& currentFolder)
{
	CFileEnum fileEnum;
	__finddata64_t fileData;
	const string folderWithSlash = PathUtil::AddSlash(currentFolder);
	for (bool found = fileEnum.StartEnumeration(currentFolder.c_str(), "*", &fileData); found; found = fileEnum.GetNextFile(&fileData))
	{
		const string fileName = fileData.name;
		if (fileData.attrib & _A_SUBDIR)
		{
			if (fileName == "." || fileName == "..")
				continue;
			LoadTreeRec(folderWithSlash + fileName);
		}
		AddItem(folderWithSlash + fileName);
	}
}

void CFolderTreeCtrl::AddItem(const string& path)
{
	string folder;
	string fileName;
	string extension;
	PathUtil::Split(path, folder, fileName, extension);
	if (QDir::match(QString::fromUtf8(m_fileNameSpec.c_str()), QString::fromUtf8((fileName + extension).c_str())) && !GetItem(path))
		CreateFolderItems(folder)->AddChild(fileName, path, false);
}

void CFolderTreeCtrl::RemoveItem(const string& path)
{
	if (gEnv->pCryPak->IsFileExist(path.c_str()))
		return;
	auto it = m_pathToTreeItem.find(path);
	if (it != m_pathToTreeItem.end())
	{
		it->second->Remove();
		RemoveEmptyFolderItems(PathUtil::GetPathWithoutFilename(path));
	}
}

CFolderTreeCtrl::CTreeItem* CFolderTreeCtrl::GetItem(const string& path)
{
	auto it = m_pathToTreeItem.find(path);
	return it == m_pathToTreeItem.end() ? nullptr : it->second;
}

string CFolderTreeCtrl::CalculateFolderFullPath(const std::vector<string>& folders, int index)
{
	string path;
	for (int i = 0; i <= index; ++i)
	{
		if (i)
			path += "/";
		path += folders[i];
	}
	return path;
}

CFolderTreeCtrl::CTreeItem* CFolderTreeCtrl::CreateFolderItems(const string& folder)
{
	const std::vector<string> folders = PathUtil::SplitIntoSegments(folder);
	CTreeItem* pCurrent = m_rootTreeItem.get();
	if (!m_flatTree)
	{
		for (int i = 0; i < folders.size(); ++i)
		{
			const string name = PathUtil::RemoveSlash(folders[i]);
			const string fullPath = CalculateFolderFullPath(folders, i);
			CTreeItem* pFolder = GetItem(fullPath);
			pCurrent = pFolder ? pFolder : pCurrent->AddChild(name, fullPath, true);
			pCurrent->Item()->setExpanded(true);
		}
	}
	m_rootTreeItem->Item()->setExpanded(true);
	return pCurrent;
}

void CFolderTreeCtrl::RemoveEmptyFolderItems(const string& folder)
{
	const std::vector<string> folders = PathUtil::SplitIntoSegments(folder);
	for (int i = static_cast<int>(folders.size()) - 1; i >= 0; --i)
	{
		CTreeItem* pFolder = GetItem(CalculateFolderFullPath(folders, i));
		if (pFolder && !pFolder->HasChildren())
			pFolder->Remove();
	}
}

void CFolderTreeCtrl::Edit(const string& path)
{
	const QString absolutePath = QDir(QString::fromUtf8(PathUtil::GetGameProjectAssetsPath().c_str())).absoluteFilePath(QString::fromUtf8(path.c_str()));
	QDesktopServices::openUrl(QUrl::fromLocalFile(absolutePath));
}

void CFolderTreeCtrl::ShowInExplorer(const string& path)
{
	QString absolutePath = QString::fromUtf8(PathUtil::GetGameProjectAssetsPath().c_str());
	if (GetItem(path) != m_rootTreeItem.get())
		absolutePath = QDir(absolutePath).absoluteFilePath(QString::fromUtf8(path.c_str()));
	QProcess::startDetached(QStringLiteral("explorer.exe"), { QStringLiteral("/select,") + QDir::toNativeSeparators(absolutePath) });
}

CFolderTreeCtrl::CTreeItem::CTreeItem(CFolderTreeCtrl& tree, const string& path)
	: m_tree(tree)
	, m_pItem(new QTreeWidgetItem(&tree, QStringList(QString::fromUtf8(tree.m_rootName.c_str()))))
	, m_pParent(nullptr)
	, m_path(path)
{
	m_pItem->setData(0, Qt::UserRole, QVariant::fromValue(reinterpret_cast<quintptr>(this)));
	m_pItem->setData(0, Qt::UserRole + 1, true);
	m_pItem->setIcon(0, tree.style()->standardIcon(QStyle::SP_DirIcon));
	m_tree.m_pathToTreeItem[m_path] = this;
}

CFolderTreeCtrl::CTreeItem::CTreeItem(CFolderTreeCtrl& tree, CTreeItem* pParent,
	const string& name, const string& path, bool folder)
	: m_tree(tree)
	, m_pItem(new QTreeWidgetItem(pParent->m_pItem, QStringList(QString::fromUtf8(name.c_str()))))
	, m_pParent(pParent)
	, m_path(path)
{
	m_pItem->setData(0, Qt::UserRole, QVariant::fromValue(reinterpret_cast<quintptr>(this)));
	m_pItem->setData(0, Qt::UserRole + 1, folder);
	m_pItem->setIcon(0, tree.style()->standardIcon(folder ? QStyle::SP_DirIcon : QStyle::SP_FileIcon));
	m_tree.m_pathToTreeItem[m_path] = this;
}

CFolderTreeCtrl::CTreeItem::~CTreeItem()
{
	m_children.clear();
	m_tree.m_pathToTreeItem.erase(m_path);
	if (m_pParent)
		m_pParent->m_pItem->removeChild(m_pItem);
	else
		m_tree.takeTopLevelItem(m_tree.indexOfTopLevelItem(m_pItem));
	delete m_pItem;
}

void CFolderTreeCtrl::CTreeItem::Remove()
{
	if (m_pParent)
		m_pParent->RemoveChild(this);
}

CFolderTreeCtrl::CTreeItem* CFolderTreeCtrl::CTreeItem::AddChild(const string& name, const string& path, bool folder)
{
	auto pItem = std::make_unique<CTreeItem>(m_tree, this, name, path, folder);
	CTreeItem* pResult = pItem.get();
	m_children.emplace_back(std::move(pItem));
	m_pItem->sortChildren(0, Qt::AscendingOrder);
	return pResult;
}

void CFolderTreeCtrl::CTreeItem::RemoveChild(CTreeItem* pItem)
{
	auto it = std::find_if(m_children.begin(), m_children.end(), [pItem](const std::unique_ptr<CTreeItem>& child) { return child.get() == pItem; });
	if (it != m_children.end())
		m_children.erase(it);
}
