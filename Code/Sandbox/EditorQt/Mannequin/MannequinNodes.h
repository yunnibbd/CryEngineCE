// Copyright 2011-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include "ISequencerSystem.h"

#include <QTreeWidget>

class CSequencerNode;
class CSequencerTrack;
class CSequencerSequence;
class CSequencerDopeSheetBase;
class QMenu;
class QDragEnterEvent;
class QDragMoveEvent;
class QDropEvent;
class QMimeData;

class CMannNodesCtrl : public QTreeWidget
{
public:
	typedef std::vector<CSequencerNode*> AnimNodes;

	enum EColumn
	{
		eCOLUMN_NODE = 0,
		eCOLUMN_MUTE
	};

	class CRecord
	{
	public:
		CRecord(bool isGroup = true, const string& name = "")
			: m_name(name), m_bIsGroup(isGroup) {}
		~CRecord();

		bool IsGroup() const { return m_bIsGroup; }
		const string& GetName() const { return m_name; }
		void SetItemHeight(int height) { m_itemHeight = height; }
		int GetItemHeight() const { return m_itemHeight; }
		int GetChildCount() const { return static_cast<int>(m_children.size()); }
		CRecord* GetChild(int index) const { return m_children[index]; }
		CRecord* GetParent() const { return m_pParent; }
		void AddChild(CRecord* pChild);

		string                      m_name;
		bool                        m_bIsGroup;
		int                         paramId { 0 };
		_smart_ptr<CSequencerNode>  node;
		_smart_ptr<CSequencerTrack> track;
		CRecord*                    m_pParent { nullptr };
		std::vector<CRecord*>       m_children;
		QTreeWidgetItem*            m_pItem { nullptr };
		int                         m_itemHeight { 18 };
		bool                        m_expanded { false };
	};
	typedef CRecord SItemInfo;

	explicit CMannNodesCtrl(QWidget* pParent = nullptr);
	~CMannNodesCtrl() override;

	void     SetSequence(CSequencerSequence* seq);
	void     SetKeyListCtrl(CSequencerDopeSheetBase* keysCtrl);
	void     SyncKeyCtrl();
	void     ExpandNode(CSequencerNode* node);
	bool     IsNodeExpanded(CSequencerNode* node);
	void     SelectNode(const char* name);
	CRecord* GetSelectedNode();
	bool     GetSelectedNodes(AnimNodes& nodes);
	int      GetSelectedCount() const { return selectedItems().size(); }
	void     SetEditLock(bool lock);
	float    SaveVerticalScrollPos() const;
	void     RestoreVerticalScrollPos(float scrollPos);
	void     Reload();

protected:
	void mousePressEvent(QMouseEvent* pEvent) override;
	void contextMenuEvent(QContextMenuEvent* pEvent) override;
	void resizeEvent(QResizeEvent* pEvent) override;
	void startDrag(Qt::DropActions supportedActions) override;
	void dragEnterEvent(QDragEnterEvent* pEvent) override;
	void dragMoveEvent(QDragMoveEvent* pEvent) override;
	void dropEvent(QDropEvent* pEvent) override;

private:
	void OnFillItems();
	void OnSelectionChanged();
	void ShowHideTrack(CSequencerNode* node, int trackIndex);
	void RemoveTrack(SItemInfo* pItemInfo);
	void AddTrack(int paramIndex, CSequencerNode* node);
	bool CanPasteTrack(CSequencerNode* node);
	void PasteTrack(CSequencerNode* node);
	void MuteNodesRecursive(SItemInfo* pItemInfo, bool mute);
	void ToggleMute(SItemInfo* pItemInfo);
	void MuteAllNodes();
	void UnmuteAllNodes();
	void RefreshTracks();
	void MuteAllBut(SItemInfo* pItemInfo);
	void GenerateMuteMasks(SItemInfo* pItem, uint32& mutedAnimLayerMask, uint32& mutedProcLayerMask);
	int  ShowPopupMenu(const QPoint& point, const SItemInfo* pItemInfo, uint32 column);
	int  ShowPopupMenuNode(const QPoint& point, const SItemInfo* pItemInfo);
	int  ShowPopupMenuMute(const QPoint& point, const SItemInfo* pItemInfo);
	void SetPopupMenuLock(QMenu* menu);
	void RecordSequenceUndo();
	void InvalidateNodes();
	void FillNodes(CRecord* pRecord);
	void FillTracks(CRecord* pNodeRecord, CSequencerNode* pNode);
	bool HasNode(const char* name) const;
	void SetLayerNodeAnimators();
	void AddRootRecord(CRecord* pRecord);
	void BuildTreeItem(CRecord* pRecord, QTreeWidgetItem* pParentItem = nullptr);
	void DeleteAllRecords();
	CRecord* RecordForItem(QTreeWidgetItem* pItem) const;
	std::vector<CRecord*> VisibleRecords() const;
	void UpdateMuteCell(CRecord* pRecord);
	CRecord* ValidAnimationDropRecord(const QPoint& point, const QMimeData* pData, string* pAnimationName = nullptr) const;
	bool CreateAnimationLayer(CRecord* pRecord, const string& animationName);
	bool ReorderDraggedNodes(CRecord* pTargetRecord, const QPoint& point);

	CSequencerSequence*      m_sequence { nullptr };
	CSequencerDopeSheetBase* m_keysCtrl { nullptr };
	typedef std::vector<SItemInfo*> ItemInfos;
	ItemInfos                m_itemInfos;
	std::vector<CRecord*>    m_rootRecords;
	std::vector<CRecord*>    m_dragRecords;
	bool                     m_bEditLock { false };
};
