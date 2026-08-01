#include "GTree.h"

#include "../../Format/ByteBuffer.h"
#include "../Controller/Controller.h"

#include <algorithm>
#include <unordered_set>

namespace Cry::FairyGUI
{
CGTree::CGTree(CUIContext& context)
	: CGList(context, EObjectType::Tree)
	, m_root(std::make_unique<CGTreeNode>(true))
{
	m_root->m_expanded = true;
	m_root->SetTree(this, 0);
	m_treeClickListener = AddEventListener(EFairyGuiEventId::Click, &OnTreeClick, this);
	m_treeDoubleClickListener = AddEventListener(EFairyGuiEventId::DoubleClick, &OnTreeDoubleClick, this);
}

Format::TResult<void> CGTree::SetupTree(const Format::FBufferView& data,
	const Format::FPackageData& packageData)
{
	Format::CByteBuffer buffer(data);
	buffer.SetVersion(packageData.header.version);
	buffer.SetStringTable(&packageData.stringTable);
	auto found = buffer.SeekBlock(0, 9);
	if (!found) return Format::TResult<void>::Failure(found.Error());
	if (!found.Value()) return Format::TResult<void>::Success();
	auto indent = buffer.ReadI32();
	auto clickToExpand = buffer.ReadU8();
	if (!indent || !clickToExpand || clickToExpand.Value() > 2)
		return Format::TResult<void>::Failure(Format::MakeFuiError(
			Format::EFuiErrorCode::MalformedRecord, buffer.AbsoluteOffset(), "tree setup is invalid"));
	m_indent = indent.Value();
	m_clickToExpand = clickToExpand.Value();
	return Format::TResult<void>::Success();
}

CGTreeNode* CGTree::AddNode(CGTreeNode& parent, std::unique_ptr<CGTreeNode> node,
	std::unique_ptr<CGObject> cell)
{
	if (!node || !cell || parent.Tree() != this) return nullptr;
	CGTreeNode* pNode = node.get();
	CGObject* pCell = cell.get();
	if (!CGList::AddChild(std::move(cell))) return nullptr;
	pNode->SetCell(pCell);
	if (parent.AddChild(std::move(node)) == nullptr)
	{
		std::unique_ptr<CGObject> removed = RemoveChild(pCell);
		return nullptr;
	}
	RefreshTree();
	return pNode;
}

void CGTree::CollectVisible(CGTreeNode& parent, std::vector<CGTreeNode*>& visible) const
{
	for (size_t index = 0; index < parent.ChildCount(); ++index)
	{
		CGTreeNode* pNode = parent.ChildAt(index);
		if (pNode == nullptr) continue;
		visible.push_back(pNode);
		if (pNode->IsFolder() && pNode->IsExpanded()) CollectVisible(*pNode, visible);
	}
}

void CGTree::RefreshNodeCell(CGTreeNode& node, bool visible)
{
	CGObject* pCell = node.Cell();
	if (pCell == nullptr) return;
	pCell->SetVisible(visible);
	if (CGComponent* pComponent = dynamic_cast<CGComponent*>(pCell))
	{
		if (CGObject* pIndent = pComponent->FindChildByName("indent"))
			pIndent->SetSize(std::max(0, node.Level() - 1) * static_cast<float>(m_indent), pIndent->Size().y);
		if (CController* pExpanded = pComponent->FindController("expanded"))
			pExpanded->SetSelectedIndex(node.IsExpanded() ? 1 : 0, false);
		if (CController* pLeaf = pComponent->FindController("leaf"))
			pLeaf->SetSelectedIndex(node.IsFolder() ? 0 : 1, false);
	}
}

void CGTree::RefreshTree()
{
	std::vector<CGTreeNode*> visible;
	CollectVisible(*m_root, visible);
	std::unordered_set<CGObject*> visibleCells;
	for (CGTreeNode* pNode : visible)
		if (pNode->Cell() != nullptr) visibleCells.insert(pNode->Cell());
	for (size_t index = 0; index < ChildCount(); ++index)
		if (CGObject* pCell = ChildAt(index)) pCell->SetVisible(visibleCells.find(pCell) != visibleCells.end());
	for (size_t index = 0; index < visible.size(); ++index)
	{
		RefreshNodeCell(*visible[index], true);
		SetChildIndex(visible[index]->Cell(), index);
	}
	LayoutItems();
}

CGTreeNode* CGTree::FindNodeByCell(const CGObject* pCell) const
{
	std::vector<CGTreeNode*> pending;
	for (size_t index = 0; index < m_root->ChildCount(); ++index) pending.push_back(m_root->ChildAt(index));
	while (!pending.empty())
	{
		CGTreeNode* pNode = pending.back();
		pending.pop_back();
		if (pNode->Cell() == pCell) return pNode;
		for (size_t index = 0; index < pNode->ChildCount(); ++index) pending.push_back(pNode->ChildAt(index));
	}
	return nullptr;
}

CGTreeNode* CGTree::SelectedNode() const
{
	const int32_t index = SelectedIndex();
	return index >= 0 ? FindNodeByCell(ChildAt(static_cast<size_t>(index))) : nullptr;
}

void CGTree::SelectNode(CGTreeNode* pNode)
{
	if (pNode == nullptr || pNode->Tree() != this || pNode->Cell() == nullptr) return;
	for (CGTreeNode* pParent = pNode->Parent(); pParent != nullptr && pParent != m_root.get();
		pParent = pParent->Parent()) pParent->SetExpanded(true);
	const int32_t index = ChildIndex(pNode->Cell());
	if (index >= 0) SetSelectedIndex(index);
}

void CGTree::ExpandAll(CGTreeNode& node)
{
	SetExpandedRecursive(node, true, true);
	RefreshTree();
}

void CGTree::CollapseAll(CGTreeNode& node)
{
	SetExpandedRecursive(node, false, &node != m_root.get());
	RefreshTree();
}

void CGTree::SetExpandedRecursive(CGTreeNode& node, bool expanded, bool includeNode)
{
	if (includeNode && node.IsFolder()) node.m_expanded = expanded;
	for (size_t index = 0; index < node.ChildCount(); ++index)
		SetExpandedRecursive(*node.ChildAt(index), expanded, true);
}

void CGTree::OnTreeClick(SFairyGuiEvent& event, void* pUserData)
{
	auto* tree = static_cast<CGTree*>(pUserData);
	if (tree->m_clickToExpand != 1) return;
	const int32_t index = tree->DirectChildIndex(event.target);
	CGTreeNode* pNode = index >= 0 ? tree->FindNodeByCell(tree->ChildAt(static_cast<size_t>(index))) : nullptr;
	if (pNode != nullptr && pNode->IsFolder()) pNode->SetExpanded(!pNode->IsExpanded());
}

void CGTree::OnTreeDoubleClick(SFairyGuiEvent& event, void* pUserData)
{
	auto* tree = static_cast<CGTree*>(pUserData);
	if (tree->m_clickToExpand != 2) return;
	const int32_t index = tree->DirectChildIndex(event.target);
	CGTreeNode* pNode = index >= 0 ? tree->FindNodeByCell(tree->ChildAt(static_cast<size_t>(index))) : nullptr;
	if (pNode != nullptr && pNode->IsFolder()) pNode->SetExpanded(!pNode->IsExpanded());
}
}
