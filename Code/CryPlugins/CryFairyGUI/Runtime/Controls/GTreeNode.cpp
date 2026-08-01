#include "GTreeNode.h"

#include "GObject.h"
#include "GTree.h"

#include <algorithm>

namespace Cry::FairyGUI
{
CGTreeNode::CGTreeNode(bool folder, std::string resourceUrl)
	: m_resourceUrl(std::move(resourceUrl))
	, m_folder(folder)
{
}

CGTreeNode::~CGTreeNode() = default;

void CGTreeNode::SetExpanded(bool expanded)
{
	if (!m_folder || m_expanded == expanded) return;
	m_expanded = expanded;
	if (m_pTree != nullptr) m_pTree->RefreshTree();
}

void CGTreeNode::SetText(const char* text)
{
	m_text = text != nullptr ? text : "";
	if (m_pCell != nullptr) m_pCell->SetText(m_text.c_str());
}

void CGTreeNode::SetIcon(const char* icon)
{
	m_icon = icon != nullptr ? icon : "";
	if (m_pCell != nullptr) m_pCell->SetIcon(m_icon.c_str());
}

const std::string& CGTreeNode::Text() const
{
	return m_pCell != nullptr ? m_pCell->GetText() : m_text;
}

const std::string& CGTreeNode::Icon() const
{
	return m_pCell != nullptr ? m_pCell->GetIcon() : m_icon;
}

CGTreeNode* CGTreeNode::AddChild(std::unique_ptr<CGTreeNode> child)
{
	if (!child || child.get() == this || child->m_pParent != nullptr) return nullptr;
	CGTreeNode* pResult = child.get();
	child->m_pParent = this;
	child->SetTree(m_pTree, m_level + 1);
	m_children.push_back(std::move(child));
	if (m_pTree != nullptr) m_pTree->RefreshTree();
	return pResult;
}

std::unique_ptr<CGTreeNode> CGTreeNode::RemoveChild(CGTreeNode* child)
{
	const auto iterator = std::find_if(m_children.begin(), m_children.end(),
		[child](const std::unique_ptr<CGTreeNode>& candidate) { return candidate.get() == child; });
	if (iterator == m_children.end()) return {};
	std::unique_ptr<CGTreeNode> result = std::move(*iterator);
	m_children.erase(iterator);
	result->m_pParent = nullptr;
	result->SetTree(nullptr, 0);
	if (m_pTree != nullptr) m_pTree->RefreshTree();
	return result;
}

CGTreeNode* CGTreeNode::ChildAt(size_t index) const
{
	return index < m_children.size() ? m_children[index].get() : nullptr;
}

void CGTreeNode::SetTree(CGTree* pTree, int32_t level)
{
	m_pTree = pTree;
	m_level = level;
	for (const std::unique_ptr<CGTreeNode>& child : m_children)
	{
		child->m_pParent = this;
		child->SetTree(pTree, level + 1);
	}
}
}
