// Copyright 2004-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include "QtLibraryDialog.h"

class CParticleItem;
class CParticleManager;
class CBaseObject;
class CEntityObject;
class QContextMenuEvent;
class QPreviewWidget;
class QSplitter;
class QTreeWidgetItem;
class QVarBlockPropertyTree;
struct SResourceSelectionResult;
struct SResourceSelectorContext;

/** Qt particle-library editor page. */
class CParticleDialog final : public CQtLibraryDialog
{
public:
	explicit CParticleDialog(QWidget* pParent = nullptr);
	~CParticleDialog() override;

	void Update() override;
	void SelectItem(CBaseLibraryItem* pItem, bool bForceReload = false) override;

	static CParticleDialog* s_poCurrentInstance;
	static CParticleDialog* GetCurrentInstance();
	CParticleItem*          GetSelected();

	void OnAssignToSelection();
	void OnGetFromSelection();
	void OnResetParticles();
	void OnReloadParticles();
	void OnEnable() { Enable(false); }
	void OnEnableAll() { Enable(true); }
	void OnExpandAll();
	void OnCollapseAll();
	void OnSelectAssignedObjects();

protected:
	bool eventFilter(QObject* pObject, QEvent* pEvent) override;
	void OnAddItem() override { AddItem(false); }
	void OnCopy() override;
	void OnPaste() override;
	void OnClone() override;
	void OnSelectionChanged() override;
	void OnEditorNotifyEvent(EEditorNotifyEvent event) override;
	QTreeWidgetItem* InsertItemToTree(CBaseLibraryItem* pItem, QTreeWidgetItem* pParent) override;

private:
	void BuildParticleUi();
	void ShowTreeContextMenu(const QPoint& point);
	void ExpandCollapseAll(bool expand);
	void Enable(bool bAll);
	bool AddItem(bool bFromParent);
	void OnPlay();
	void OnPick();
	void OnUpdateProperties(IVariable* pVariable);
	void AssignToSelection();
	bool AssignToEntity(CParticleItem* pItem, CBaseObject* pObject, const Vec3* pPos = nullptr);
	CBaseObject* CreateParticleEntity(CParticleItem* pItem, const Vec3& pos, CBaseObject* pParent = nullptr);
	CEntityObject* GetItemFromEntity();
	void UpdateItemState(CParticleItem* pItem, bool bRecursive = false);
	void ReleasePreviewControl();

	bool                            m_bForceReloadPropsCtrl { true };
	bool                            m_bAutoAssignToSelection { false };
	bool                            m_bRealtimePreviewUpdate { true };
	CParticleManager*               m_pPartManager { nullptr };
	CVarBlockPtr                    m_vars;
	class CParticleUIDefinition*    m_pParticleUI { nullptr };
	QPreviewWidget*                 m_pPreviewCtrl { nullptr };
	QVarBlockPropertyTree*          m_pPropsTree { nullptr };
	QSplitter*                      m_pRightSplitter { nullptr };
};

SResourceSelectionResult ParticleResourceSelector(const SResourceSelectorContext& context, const char* szPreviousValue);
