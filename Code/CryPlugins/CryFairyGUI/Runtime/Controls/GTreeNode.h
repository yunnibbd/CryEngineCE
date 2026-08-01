#pragma once

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

namespace Cry::FairyGUI
{
class CGObject;
class CGTree;

class CGTreeNode
{
public:
	explicit CGTreeNode(bool folder = false, std::string resourceUrl = {});
	~CGTreeNode();

	CGTreeNode* Parent() const { return m_pParent; }
	CGTree* Tree() const { return m_pTree; }
	CGObject* Cell() const { return m_pCell; }
	bool IsFolder() const { return m_folder; }
	bool IsExpanded() const { return m_expanded; }
	void SetExpanded(bool expanded);
	int32_t Level() const { return m_level; }
	const std::string& ResourceUrl() const { return m_resourceUrl; }
	void SetText(const char* text);
	void SetIcon(const char* icon);
	const std::string& Text() const;
	const std::string& Icon() const;

	CGTreeNode* AddChild(std::unique_ptr<CGTreeNode> child);
	std::unique_ptr<CGTreeNode> RemoveChild(CGTreeNode* child);
	CGTreeNode* ChildAt(size_t index) const;
	size_t ChildCount() const { return m_children.size(); }

private:
	friend class CGTree;
	void SetTree(CGTree* pTree, int32_t level);
	void SetCell(CGObject* pCell) { m_pCell = pCell; }

	CGTree* m_pTree = nullptr;
	CGTreeNode* m_pParent = nullptr;
	CGObject* m_pCell = nullptr;
	std::vector<std::unique_ptr<CGTreeNode>> m_children;
	std::string m_resourceUrl;
	std::string m_text;
	std::string m_icon;
	int32_t m_level = 0;
	bool m_expanded = false;
	bool m_folder = false;
};
}
