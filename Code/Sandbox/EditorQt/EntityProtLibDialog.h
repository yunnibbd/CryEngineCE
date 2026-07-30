// Copyright 2004-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include "QtLibraryDialog.h"

struct IEntitySystem;
struct IEntity;

class CEntityPrototypeManager;
class CEntityPrototype;
class QLabel;
class QPreviewWidget;
class QPropertyTreeLegacy;
class QSplitter;
class QVarBlockPropertyTree;

/** Qt entity-archetype library page. */
class CEntityProtLibDialog final : public CQtLibraryDialog
{
public:
	explicit CEntityProtLibDialog(QWidget* pParent = nullptr);
	~CEntityProtLibDialog() override;

	void Update() override;
	void SelectItem(CBaseLibraryItem* pItem, bool bForceReload = false) override;

protected:
	void OnAddItem() override { OnAddPrototype(); }
	void OnCopy() override;
	void OnPaste() override;
	void OnRemoveLibrary() override;

private:
	void BuildEntityUi();
	void ShowTreeContextMenu(const QPoint& point);
	void OnAddPrototype();
	void OnPlay();
	void OnShowDescription();
	void OnDescriptionChange();
	void OnAssignToSelection();
	void OnSelectAssignedObjects();
	void SpawnEntity(CEntityPrototype* pPrototype);
	void ReleaseEntity();
	void OnUpdateProperties(IVariable* pVariable);
	void OnReloadEntityScript();
	string SelectEntityClass();
	CEntityPrototype* GetSelectedPrototype();
	void OnChangeEntityClass();
	void UpdatePreview();
	void OnArchetypeExtensionPropsChanged();

	bool MarkOrUnmarkPropertyField(IVariable* pArchetypeVariable, IVariable* pEntityScriptVariable);
	void MarkFieldsThatDifferFromScriptDefaults(IVariable* pArchetypeVariable, IVariable* pEntityScriptVariable);
	void MarkFieldsThatDifferFromScriptDefaults(CVarBlock* pArchetypeVariables, CVarBlock* pEntityScriptVariables);

	QPreviewWidget*       m_pPreviewCtrl { nullptr };
	QVarBlockPropertyTree* m_pPropsTree { nullptr };
	QVarBlockPropertyTree* m_pObjectPropsTree { nullptr };
	QPropertyTreeLegacy*  m_pArchetypeExtensionPropsTree { nullptr };
	QLabel*               m_pEntityClassCaption { nullptr };
	QSplitter*            m_pHorizontalSplitter { nullptr };
	QSplitter*            m_pPropertiesSplitter { nullptr };
	QSplitter*            m_pPreviewSplitter { nullptr };

	IEntity*       m_entity { nullptr };
	IEntitySystem* m_pEntitySystem { nullptr };
	string         m_visualObject;
	string         m_PrototypeMaterial;
	bool           m_bEntityPlaying { false };
	bool           m_bShowDescription { false };
	CEntityPrototypeManager* m_pEntityManager { nullptr };
};
