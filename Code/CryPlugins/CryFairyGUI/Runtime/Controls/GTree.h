#pragma once

#include "GList.h"
#include "GTreeNode.h"

namespace Cry::FairyGUI
{
class CGTree final : public CGList
{
public:
	explicit CGTree(CUIContext& context);
	CGTreeNode& RootNode() const { return *m_root; }
	CGTreeNode* AddNode(CGTreeNode& parent, std::unique_ptr<CGTreeNode> node,
		std::unique_ptr<CGObject> cell);
	CGTreeNode* SelectedNode() const;
	void SelectNode(CGTreeNode* pNode);
	void ExpandAll(CGTreeNode& node);
	void CollapseAll(CGTreeNode& node);
	void RefreshTree();
	Format::TResult<void> SetupTree(const Format::FBufferView& data,
		const Format::FPackageData& packageData);

private:
	static void OnTreeClick(SFairyGuiEvent& event, void* pUserData);
	static void OnTreeDoubleClick(SFairyGuiEvent& event, void* pUserData);
	CGTreeNode* FindNodeByCell(const CGObject* pCell) const;
	void CollectVisible(CGTreeNode& parent, std::vector<CGTreeNode*>& visible) const;
	void RefreshNodeCell(CGTreeNode& node, bool visible);
	static void SetExpandedRecursive(CGTreeNode& node, bool expanded, bool includeNode);

	std::unique_ptr<CGTreeNode> m_root;
	int32_t m_indent = 30;
	uint8_t m_clickToExpand = 0;
	SFairyGuiListenerHandle m_treeClickListener;
	SFairyGuiListenerHandle m_treeDoubleClickListener;
};
}
