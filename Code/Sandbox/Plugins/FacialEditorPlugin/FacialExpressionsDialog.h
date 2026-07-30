// Copyright 2005-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include "FacialEdContext.h"
#include "EffectorInfoWnd.h"

#include <QTreeWidget>
#include <QWidget>

class CFacialEdContext;
class QDragEnterEvent;
class QDragMoveEvent;
class QDropEvent;
class QTabWidget;
class QWheelEvent;

//////////////////////////////////////////////////////////////////////////
class CExpressionsTreeCtrl : public QTreeWidget, public IFacialEdListener
{
public:
	CExpressionsTreeCtrl(QWidget* pParent = nullptr);
	~CExpressionsTreeCtrl() override;

	void                                Reload();
	QTreeWidgetItem*                    AddEffector(IFacialEffector* pEffector, IFacialEffCtrl* pCtrl, QTreeWidgetItem* pParent);
	IFacialEffector*                    GetSelectedEffectorParent();
	IFacialEffector*                    GetSelectedEffector();
	IFacialEffCtrl*                     GetSelectedCtrl();
	IFacialEffCtrl*                     GetItemCtrl(const QTreeWidgetItem* pItem) const;

	void                                SetContext(CFacialEdContext* pContext);
	_smart_ptr<IFacialEffectorsLibrary> CreateLibraryOfSelectedEffectors();

protected:
	void                            startDrag(Qt::DropActions supportedActions) override;
	void                            dragEnterEvent(QDragEnterEvent* pEvent) override;
	void                            dragMoveEvent(QDragMoveEvent* pEvent) override;
	void                            dropEvent(QDropEvent* pEvent) override;
	void                            OnSelectionChanged();
	void                            OnItemExpansionChanged(QTreeWidgetItem* pItem, bool expanded);
	void                            OnFacialEdEvent(EFacialEdEvent event, IFacialEffector* pEffector, int nChannelCount, IFacialAnimChannel** ppChannels) override;
	void                            HandleOrphans();

private:
	bool                                  m_bIgnoreEvent;
	QTreeWidgetItem*                      m_pRootItem;
	std::map<IFacialEffector*, QTreeWidgetItem*> m_itemsMap;
	CFacialEdContext*                     m_pContext;
};

//////////////////////////////////////////////////////////////////////////
class CFacialExpressionsDialog : public QWidget, public IFacialEdListener
{
	friend class CExpressionsTreeCtrl;
public:
	static void RegisterViewClass();

	explicit CFacialExpressionsDialog(QWidget* pParent = nullptr);

	void                                SetContext(CFacialEdContext* pContext);

	void                                OnNewFolder();
	void                                OnNewExpression(int nType);
	void                                OnRename();
	void                                OnRemove();
	void                                OnDelete();
	void                                OnEmptyGarbage();
	void                                OnCopy();
	void                                OnSetPoseFromExpression();
	void                                OnPaste();
	_smart_ptr<IFacialEffectorsLibrary> CreateLibraryOfSelectedEffectors();

protected:
	void OnFacialEdEvent(EFacialEdEvent event, IFacialEffector* pEffector, int nChannelCount, IFacialAnimChannel** ppChannels) override;
	void wheelEvent(QWheelEvent* pEvent) override;

private:
	void OnTabSelect(int index);
	void OnTreeRClick(const QPoint& point);

	CExpressionsTreeCtrl m_treeCtrl;
	QTabWidget*          m_pTabWidget;
	CEffectorInfoWnd     m_effectorInfoWnd;

	CFacialEdContext*    m_pContext;
};
