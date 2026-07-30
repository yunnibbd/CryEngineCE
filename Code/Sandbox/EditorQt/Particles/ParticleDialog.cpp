// Copyright 2004-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "ParticleDialog.h"

#include "Dialogs/QGroupDialog.h"

#include "ParticleManager.h"
#include "ParticleLibrary.h"
#include "ParticleItem.h"
#include "LogFile.h"

#include "Objects/BrushObject.h"
#include "Objects/EntityObject.h"
#include "Objects/EntityScript.h"
#include "Objects/ParticleEffectObject.h"
#include "Objects/SelectionGroup.h"
#include "ViewManager.h"
#include "CryEditDoc.h"
#include "QT/Widgets/QVarBlockPropertyTree.h"
#include "Util/Clipboard.h"

#include <Cry3DEngine/I3DEngine.h>
#include <CryParticleSystem/ParticleParams.h>
#include <CryCore/CryTypeInfo.h>
#include <CryEntitySystem/IEntitySystem.h>

#include "IResourceSelectorHost.h"
#include "Dialogs/GenericSelectItemDialog.h"

#include <AssetSystem/Asset.h>
#include <AssetSystem/AssetResourceSelector.h>
#include <Controls/EditorDialog.h>
#include <FileDialogs/EngineFileDialog.h>
#include <PathUtils.h>
#include <QtUtil.h>
#include <QAction>
#include <QContextMenuEvent>
#include <QKeyEvent>
#include <QMenu>
#include <QSettings>
#include <QSplitter>
#include <QTimer>
#include <QTreeWidget>
#include <QVBoxLayout>

#include "FileSystem/FileSystem_Enumerator.h"
#include "FileSystem/FileSystem_FileFilter.h"
#include "FileSystem/FileSystem_File.h"

#define CURVE_TYPE
#include "Util/VariableTypeInfo.h"
#include "QT/Widgets/QPreviewWidget.h"

#include <CryParticleSystem/ParticleParams_TypeInfo.h>

#define EDITOR_OBJECTS_PATH string("%EDITOR%/Objects/")
//////////////////////////////////////////////////////////////////////////
// Particle UI structures.
//////////////////////////////////////////////////////////////////////////

/** User Interface definition of particle system.
 */
class CParticleUIDefinition
{
public:
	ParticleParams           m_localParams;
	ParticleParams           m_defaultParams;
	CVarBlockPtr             m_vars;
	IVariable::OnSetCallback m_onSetCallback;

	//////////////////////////////////////////////////////////////////////////
	CVarBlock* CreateVars()
	{
		m_vars = new CVarBlock;

		int nNumGroups = 0;

		// Create UI vars, using ParticleParams TypeInfo.
		CVariableArray* pVarTable = 0;

		const CTypeInfo& partInfo = TypeInfo(&m_localParams);
		ForAllSubVars(pVarInfo, partInfo)
		{
			if (*pVarInfo->GetName() == '_')
				continue;

			string sGroup;
			if (pVarInfo->GetAttr("Group", sGroup))
			{
				pVarTable = AddGroup(sGroup);
				if (nNumGroups++ > 5)
				{
					pVarTable->SetFlags(pVarTable->GetFlags() | IVariable::UI_ROLLUP2);
				}
				if (pVarInfo->Type.IsType<void>())
					continue;
			}

			IVariable* pVar = CVariableTypeInfo::Create(*pVarInfo, &m_localParams, &m_defaultParams);

			// Add to group.
			pVar->AddRef();               // Variables are local and must not be released by CVarBlock.
			if (pVarTable)
				pVarTable->AddVariable(pVar);
		}

		return m_vars;
	}

	//////////////////////////////////////////////////////////////////////////
	void SetFromParticles(CParticleItem* pParticles)
	{
		IParticleEffect* pEffect = pParticles->GetEffect();
		if (!pEffect)
			return;

		// Copy to local params, then run update on all vars.
		m_localParams = pEffect->GetParticleParams();
		m_defaultParams = pEffect->GetDefaultParams();
		m_vars->OnSetValues();
	}

	//////////////////////////////////////////////////////////////////////////
	bool SetToParticles(CParticleItem* pParticles)
	{
		IParticleEffect* pEffect = pParticles->GetEffect();
		if (!pEffect)
			return false;

		// Detect whether inheritance changed, update defaults.
		bool bInheritanceChanged = m_localParams.eInheritance != pEffect->GetParticleParams().eInheritance;

		pEffect->SetParticleParams(m_localParams);

		if (bInheritanceChanged)
			m_defaultParams = pEffect->GetDefaultParams();

		// Update particles.
		pParticles->Update();

		return bInheritanceChanged;
	}

	//////////////////////////////////////////////////////////////////////////
	void ResetParticles(CParticleItem* pParticles)
	{
		IParticleEffect* pEffect = pParticles->GetEffect();
		if (!pEffect)
			return;

		// Set params to defaults, using current inheritance value.
		auto eSave = m_localParams.eInheritance;
		m_localParams = m_defaultParams;
		m_localParams.eInheritance = eSave;

		pEffect->SetParticleParams(m_localParams);

		// Update particles.
		pParticles->Update();
	}

private:

	//////////////////////////////////////////////////////////////////////////
	CVariableArray* AddGroup(const char* sName)
	{
		CVariableArray* pArray = new CVariableArray;
		pArray->AddRef();
		pArray->SetFlags(IVariable::UI_BOLD);
		if (sName)
			pArray->SetName(sName);
		m_vars->AddVariable(pArray);
		return pArray;
	}
};

//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////
class CParticlePickCallback : public IPickObjectCallback
{
public:
	CParticlePickCallback() { m_bActive = true; }
	//! Called when object picked.
	virtual void OnPick(CBaseObject* picked)
	{
		/*
		   m_bActive = false;
		   CParticleItem *pParticles = picked->GetParticle();
		   if (pParticles)
		   GetIEditorImpl()->OpenParticleLibrary( pParticles );
		 */
		delete this;
	}
	//! Called when pick mode cancelled.
	virtual void OnCancelPick()
	{
		m_bActive = false;
		delete this;
	}
	//! Return true if specified object is pickable.
	virtual bool OnPickFilter(CBaseObject* filterObject)
	{
		/*
		   // Check if object have material.
		   if (filterObject->GetParticle())
		   return true;
		 */
		return false;
	}
	static bool IsActive() { return m_bActive; }
private:
	static bool m_bActive;
};
bool CParticlePickCallback::m_bActive = false;
//////////////////////////////////////////////////////////////////////////

//////////////////////////////////////////////////////////////////////////
// CParticleDialog implementation.
//////////////////////////////////////////////////////////////////////////
CParticleDialog::CParticleDialog(QWidget* pParent)
	: CQtLibraryDialog(static_cast<CParticleManager*>(GetIEditorImpl()->GetParticleManager()), pParent)
	, m_pPartManager(static_cast<CParticleManager*>(GetIEditorImpl()->GetParticleManager()))
{
	SetLayoutSettingsKey(QStringLiteral("DataBaseView/Particles/QtLayout2"));
	s_poCurrentInstance = this;
	m_pParticleUI = new CParticleUIDefinition;
	BuildParticleUi();
	ReloadLibs();
}

CParticleDialog::~CParticleDialog()
{
	if (IsLayoutInitialized() && m_pRightSplitter)
		QSettings().setValue(QStringLiteral("DataBaseView/Particles/QtLayout2/RightSplitter"), m_pRightSplitter->saveState());
	ReleasePreviewControl();
	delete m_pParticleUI;
	m_pParticleUI = nullptr;
	s_poCurrentInstance = nullptr;
}

CParticleDialog * CParticleDialog::s_poCurrentInstance = NULL;

void CParticleDialog::BuildParticleUi()
{
	QTreeWidget* pTree = GetTreeWidget();
	pTree->setContextMenuPolicy(Qt::CustomContextMenu);
	pTree->setDragDropMode(QAbstractItemView::InternalMove);
	pTree->setDefaultDropAction(Qt::MoveAction);
	pTree->installEventFilter(this);
	connect(pTree, &QWidget::customContextMenuRequested, this, &CParticleDialog::ShowTreeContextMenu);

	m_pRightSplitter = new QSplitter(Qt::Vertical, GetContentSplitter());
	m_pPreviewCtrl = new QPreviewWidget(QString(), m_pRightSplitter);
	m_pPreviewCtrl->SetGrid(true);
	m_pPreviewCtrl->SetAxis(true);
	m_pPreviewCtrl->EnableUpdate(true);
	m_pPropsTree = new QVarBlockPropertyTree(m_pRightSplitter);
	m_pRightSplitter->addWidget(m_pPreviewCtrl);
	m_pRightSplitter->addWidget(m_pPropsTree);
	m_pRightSplitter->setSizes({ 260, 360 });
	GetContentSplitter()->addWidget(m_pRightSplitter);
	GetContentSplitter()->setStretchFactor(0, 0);
	GetContentSplitter()->setStretchFactor(1, 1);
	GetContentSplitter()->setSizes({ 200, 1000 });
	QTimer::singleShot(0, this, [this]()
	{
		const QByteArray state = QSettings().value(QStringLiteral("DataBaseView/Particles/QtLayout2/RightSplitter")).toByteArray();
		if (!state.isEmpty())
			m_pRightSplitter->restoreState(state);
	});

	m_vars = m_pParticleUI->CreateVars();
	m_pPropsTree->SetVarBlock(m_vars);
	m_pPropsTree->setEnabled(false);

	AddPageToolBarAction("icons:General/Assign_To_Selection.ico", tr("Assign to Selection"), [this]() { OnAssignToSelection(); });
	AddPageToolBarAction("icons:General/Get_From_Selection.ico", tr("Get from Selection"), [this]() { OnGetFromSelection(); });
	AddPageToolBarAction("icons:General/Visibility_True.ico", tr("Enable Particle"), [this]() { OnEnable(); });
	AddPageToolBarAction("icons:General/Tick.ico", tr("Enable All Particles"), [this]() { OnEnableAll(); });
	AddPageToolBarAction("icons:General/Reset_Physics.ico", tr("Reset Particle"), [this]() { OnResetParticles(); });
	AddPageToolBarAction("icons:General/Reload.ico", tr("Reload Particles"), [this]() { OnReloadParticles(); });
}

//////////////////////////////////////////////////////////////////////////
QTreeWidgetItem* CParticleDialog::InsertItemToTree(CBaseLibraryItem* pItem, QTreeWidgetItem* pParent)
{
	auto* pParticles = static_cast<CParticleItem*>(pItem);

	if (pParticles->GetParent())
	{
		if (!pParent || !ItemFromTree(pParent))
			return nullptr;
	}

	QTreeWidgetItem* pTreeItem = CQtLibraryDialog::InsertItemToTree(pItem, pParent);
	UpdateItemState(pParticles);

	for (int i = 0; i < pParticles->GetChildCount(); i++)
		InsertItemToTree(pParticles->GetChild(i), pTreeItem);
	return pTreeItem;
}

//////////////////////////////////////////////////////////////////////////
void CParticleDialog::OnEditorNotifyEvent(EEditorNotifyEvent event)
{
	if (event == eNotify_OnSelectionChange)
		m_bAutoAssignToSelection = false;
	CQtLibraryDialog::OnEditorNotifyEvent(event);
}

//////////////////////////////////////////////////////////////////////////
bool CParticleDialog::AddItem(bool bFromParent)
{
	if (!m_pLibrary)
		return false;

	QGroupDialog dlg(QObject::tr("New particle effect name"));

	if (bFromParent && m_pCurrentItem)
	{
		dlg.SetGroup(m_pCurrentItem->GetGroupName());
		dlg.SetString(m_pCurrentItem->GetShortName());
	}
	else
	{
		dlg.SetGroup(m_pCurrentItem ? (bFromParent ? m_pCurrentItem->GetGroupName() : m_pCurrentItem->GetName()) : m_selectedGroup);
	}

	if (dlg.exec() != QDialog::Accepted || dlg.GetString().IsEmpty())
		return false;

	string fullName = m_pItemManager->MakeFullItemName(m_pLibrary, dlg.GetGroup().GetString(), dlg.GetString().GetString());
	if (m_pItemManager->FindItemByName(fullName))
	{
		Warning("Item with name %s already exists", (const char*)fullName);
		return false;
	}

	CUndo undo("Add particle library item");
	CParticleItem* pParticles = (CParticleItem*)m_pItemManager->CreateItem(m_pLibrary);
	if (!dlg.GetGroup().IsEmpty())
	{
		string parentName = m_pLibrary->GetName() + "." + dlg.GetGroup().GetString();
		if (CParticleItem* pParent = (CParticleItem*)m_pPartManager->FindItemByName(parentName))
			pParticles->SetParent(pParent);
	}
	SetItemName(pParticles, dlg.GetGroup().GetString(), dlg.GetString().GetString());
	pParticles->Update();

	ReloadItems();
	SelectItem(pParticles);

	return true;
}

//////////////////////////////////////////////////////////////////////////
void CParticleDialog::SelectItem(CBaseLibraryItem* item, bool bForceReload)
{
	bool bChanged = item != m_pCurrentItem || bForceReload;
	m_pPropsTree->Flush();
	CQtLibraryDialog::SelectItem(item, bForceReload);

	if (!item)
	{
		m_pPropsTree->setEnabled(false);
		return;
	}

	if (!bChanged)
		return;

	if (!m_pPropsTree->isEnabled())
		m_pPropsTree->setEnabled(true);

	m_pPropsTree->SetUpdatesEnabled(false);

	// Update variables.
	m_pPropsTree->SetUpdatesEnabled(false);
	m_pParticleUI->SetFromParticles(GetSelected());
	m_pPropsTree->SetUpdatesEnabled(true);

	m_pPropsTree->SetUpdateCallback([this](IVariable* pVariable) { OnUpdateProperties(pVariable); });
	m_pPropsTree->SetUpdatesEnabled(true);

	if (m_bForceReloadPropsCtrl)
	{
		m_pPropsTree->SetVarBlock(m_vars);
		m_bForceReloadPropsCtrl = false;
	}

	if (m_bAutoAssignToSelection)
		AssignToSelection();
}

//////////////////////////////////////////////////////////////////////////
void CParticleDialog::Update()
{
}

//////////////////////////////////////////////////////////////////////////
void CParticleDialog::OnUpdateProperties(IVariable* var)
{
	CParticleItem* pParticles = GetSelected();
	if (!pParticles)
		return;

	if (!var || m_pParticleUI->SetToParticles(pParticles))
		SelectItem(pParticles, true);

	// Update visual cues of item and parents.
	CParticleItem* poEditedParticleItem(pParticles);
	for (; pParticles; pParticles = pParticles->GetParent())
	{
		UpdateItemState(pParticles);
		poEditedParticleItem = pParticles;
	}

	GetIEditorImpl()->SetModifiedFlag();
}

//////////////////////////////////////////////////////////////////////////
void CParticleDialog::OnPlay()
{
	m_bRealtimePreviewUpdate = !m_bRealtimePreviewUpdate;
}

//////////////////////////////////////////////////////////////////////////
CParticleItem* CParticleDialog::GetSelected()
{
	CBaseLibraryItem* pItem = m_pCurrentItem;
	return (CParticleItem*)pItem;
}

//////////////////////////////////////////////////////////////////////////
void CParticleDialog::OnAssignToSelection()
{
	m_bAutoAssignToSelection = !m_bAutoAssignToSelection;
	if (m_bAutoAssignToSelection)
		AssignToSelection();
}

void CParticleDialog::AssignToSelection()
{
	CParticleItem* pParticles = GetSelected();
	if (!pParticles)
		return;

	CUndo undo("Assign ParticleEffect");

	const CSelectionGroup* pSel = GetIEditorImpl()->GetSelection();
	if (!pSel->IsEmpty())
	{
		for (int i = 0; i < pSel->GetCount(); i++)
		{
			AssignToEntity(pParticles, pSel->GetObject(i));
		}
	}
}

//////////////////////////////////////////////////////////////////////////
void CParticleDialog::Enable(bool bAll)
{
	CParticleItem* pParticles = GetSelected();
	if (!pParticles)
		return;

	CUndo undo("Enable/Disable Effect");
	if (bAll)
		pParticles->DebugEnable(!pParticles->GetEnabledState());
	else
		pParticles->GetEffect()->SetEnabled(!(pParticles->GetEnabledState() & 1));

	// Update variables.
	m_pPropsTree->SetUpdatesEnabled(false);
	m_pParticleUI->SetFromParticles(pParticles);
	m_pPropsTree->SetUpdatesEnabled(true);

	m_pPropsTree->SetUpdateCallback([this](IVariable* pVariable) { OnUpdateProperties(pVariable); });
	m_pPropsTree->SetUpdatesEnabled(true);

	UpdateItemState(pParticles, bAll);
	pParticles->Update();
}

//////////////////////////////////////////////////////////////////////////
void CParticleDialog::OnSelectAssignedObjects()
{
	//@FIXME
	/*
	   CParticleItem *pParticles = GetSelectedParticle();
	   if (!pParticles)
	   return;

	   CBaseObjectsArray objects;
	   GetIEditorImpl()->GetObjectManager()->GetObjects( objects );
	   for (int i = 0; i < objects.size(); i++)
	   {
	   CBaseObject *pObject = objects[i];
	   if (pObject->GetParticle() != pParticles)
	    continue;
	   if (pObject->IsHidden() || pObject->IsFrozen())
	    continue;
	   GetIEditorImpl()->GetObjectManager()->SelectObject( pObject );
	   }
	 */
}

//////////////////////////////////////////////////////////////////////////
void CParticleDialog::OnReloadParticles()
{
	CUndo undo("Reload Particle");

	CParticleItem* pParticles = GetSelected();
	if (!pParticles)
		return;
	IParticleEffect* pEffect = pParticles->GetEffect();
	if (!pEffect)
		return;

	pEffect->Reload(false);
	m_pParticleUI->SetFromParticles(pParticles);

	// Update particles.
	pParticles->Update();

	SelectItem(pParticles, true);
	OnUpdateProperties(NULL);
}

void CParticleDialog::OnResetParticles()
{
	CUndo undo("Reset Particle");

	CParticleItem* pParticles = GetSelected();
	if (!pParticles)
		return;

	m_pParticleUI->ResetParticles(pParticles);

	SelectItem(pParticles, true);
	OnUpdateProperties(NULL);
}

CEntityObject* CParticleDialog::GetItemFromEntity()
{
	const CSelectionGroup* pSel = GetIEditorImpl()->GetSelection();
	for (int i = 0; i < pSel->GetCount(); i++)
	{
		if (CEntityObject* pEntity = dynamic_cast<CEntityObject*>(pSel->GetObject(i)))
		{
			if (pEntity->GetProperties())
			{
				if (IVariable* pVar = pEntity->GetProperties()->FindVariable("ParticleEffect"))
				{
					string effect = pVar->GetDisplayValue();
					if (CBaseLibraryItem* pItem = (CBaseLibraryItem*)m_pItemManager->LoadItemByName(effect))
					{
						SelectItem(pItem);
						return pEntity;
					}
				}
			}
		}
	}
	return NULL;
}

void CParticleDialog::OnGetFromSelection()
{
	GetItemFromEntity();
	m_bAutoAssignToSelection = false;
}

void CParticleDialog::OnExpandAll()
{
	ExpandCollapseAll(true);
}

void CParticleDialog::OnCollapseAll()
{
	ExpandCollapseAll(false);
}

//////////////////////////////////////////////////////////////////////////
bool CParticleDialog::AssignToEntity(CParticleItem* pItem, CBaseObject* pObject, Vec3 const* pPos)
{
	// Assign ParticleEffect field if it has one.
	// Otherwise, spawn/attach an emitter to the entity
	assert(pItem);
	assert(pObject);
	if (CParticleEffectObject* pEntity = dynamic_cast<CParticleEffectObject*>(pObject))
	{
		string effect = pItem->GetFullName();
		pEntity->AssignEffect(effect);
		return true;
	}
	return false;
}

//////////////////////////////////////////////////////////////////////////
CBaseObject* CParticleDialog::CreateParticleEntity(CParticleItem* pItem, Vec3 const& pos, CBaseObject* pParent)
{
	if (!GetIEditorImpl()->GetDocument()->IsDocumentReady())
		return nullptr;

	CBaseObject* pObject = GetIEditorImpl()->NewObject("ParticleEntity");
	if (pObject)
	{
		// Set pos, offset by object size.
		AABB box;
		pObject->GetLocalBounds(box);
		pObject->SetPos(pos - Vec3(0, 0, box.min.z));
		pObject->SetRotation(Quat::CreateRotationXYZ(Ang3(DEG2RAD(90), 0, 0)));

		if (pParent)
			pParent->AttachChild(pObject);
		AssignToEntity(pItem, pObject);
	}
	return pObject;
}

void CParticleDialog::UpdateItemState(CParticleItem* pItem, bool bRecursive)
{
	auto itemIt = m_itemsToTree.find(pItem);
	if (itemIt != m_itemsToTree.end())
	{
		const bool enabled = (pItem->GetEnabledState() & 1) != 0;
		itemIt->second->setForeground(0, enabled ? palette().brush(QPalette::Text) : palette().brush(QPalette::Disabled, QPalette::Text));
		QFont font = itemIt->second->font(0);
		font.setItalic(!enabled);
		itemIt->second->setFont(0, font);
	}
	if (bRecursive)
		for (int i = 0; i < pItem->GetChildCount(); i++)
			UpdateItemState(pItem->GetChild(i), true);
}

//////////////////////////////////////////////////////////////////////////
bool CParticleDialog::eventFilter(QObject* pObject, QEvent* pEvent)
{
	if (pObject == GetTreeWidget() && pEvent->type() == QEvent::KeyPress)
	{
		auto* pKeyEvent = static_cast<QKeyEvent*>(pEvent);
		const bool control = pKeyEvent->modifiers().testFlag(Qt::ControlModifier);
		if (control && pKeyEvent->key() == Qt::Key_Space)
		{
			Enable(pKeyEvent->modifiers().testFlag(Qt::ShiftModifier));
			return true;
		}
		if (pKeyEvent->key() == Qt::Key_Insert)
		{
			OnAddItem();
			return true;
		}
		if (pKeyEvent->key() == Qt::Key_Delete)
		{
			OnRemoveItem();
			return true;
		}
		if (control && pKeyEvent->key() == Qt::Key_C) { OnCopy(); return true; }
		if (control && pKeyEvent->key() == Qt::Key_V) { OnPaste(); return true; }
		if (control && pKeyEvent->key() == Qt::Key_X) { OnCut(); return true; }
		if (control && pKeyEvent->key() == Qt::Key_D) { OnClone(); return true; }
	}

	if (pObject == GetTreeWidget() && pEvent->type() == QEvent::Drop)
	{
		QTreeWidgetItem* pMovedTreeItem = GetTreeWidget()->currentItem();
		CParticleItem* pMovedItem = static_cast<CParticleItem*>(ItemFromTree(pMovedTreeItem));
		QTimer::singleShot(0, this, [this, pMovedTreeItem, pMovedItem]()
		{
			if (!pMovedTreeItem || !pMovedItem)
				return;
			QTreeWidgetItem* pParentTreeItem = pMovedTreeItem->parent();
			auto* pTargetItem = static_cast<CParticleItem*>(ItemFromTree(pParentTreeItem));
			for (CParticleItem* pAncestor = pTargetItem; pAncestor; pAncestor = pAncestor->GetParent())
			{
				if (pAncestor == pMovedItem)
				{
					ReloadItems();
					SelectItem(pMovedItem);
					return;
				}
			}

			pMovedItem->GetLibrary()->SetModified();
			pMovedItem->SetParent(pTargetItem);
			if (!pTargetItem && pParentTreeItem)
			{
				const string group = pParentTreeItem->data(0, GroupPathRole).toString().toLocal8Bit().constData();
				SetItemName(pMovedItem, group, pMovedItem->GetShortName());
			}
			ReloadItems();
			SelectItem(pMovedItem);
		});
	}
	return QWidget::eventFilter(pObject, pEvent);
}

void CParticleDialog::OnSelectionChanged()
{
	CQtLibraryDialog::OnSelectionChanged();
}

void CParticleDialog::ShowTreeContextMenu(const QPoint& point)
{
	QTreeWidgetItem* pTreeItem = GetTreeWidget()->itemAt(point);
	auto* pParticles = static_cast<CParticleItem*>(ItemFromTree(pTreeItem));
	if (pParticles)
	{
		GetTreeWidget()->setCurrentItem(pTreeItem);
		SelectItem(pParticles);
	}

	QMenu menu(this);
	if (!pParticles)
	{
		menu.addAction(tr("Expand All"), this, &CParticleDialog::OnExpandAll);
		menu.addAction(tr("Collapse All"), this, &CParticleDialog::OnCollapseAll);
		menu.exec(GetTreeWidget()->viewport()->mapToGlobal(point));
		return;
	}

	menu.addAction(tr("Cut"), this, [this]() { OnCut(); });
	menu.addAction(tr("Copy"), this, &CParticleDialog::OnCopy);
	QAction* pPaste = menu.addAction(tr("Paste"), this, &CParticleDialog::OnPaste);
	CClipboard clipboard;
	pPaste->setEnabled(!clipboard.IsEmpty());
	menu.addAction(tr("Clone"), this, &CParticleDialog::OnClone);
	menu.addSeparator();
	menu.addAction(tr("Rename"), this, [this]() { OnRenameItem(); });
	menu.addAction(tr("Delete"), this, [this]() { OnRemoveItem(); });
	menu.addAction(tr("Reset"), this, &CParticleDialog::OnResetParticles);
	menu.addAction(pParticles->GetEnabledState() & 1 ? tr("Disable") : tr("Enable"), this, &CParticleDialog::OnEnable);
	menu.addAction(pParticles->GetEnabledState() ? tr("Disable All") : tr("Enable All"), this, &CParticleDialog::OnEnableAll);
	menu.addSeparator();
	menu.addAction(tr("Assign to Selected Objects"), this, &CParticleDialog::AssignToSelection);
	menu.exec(GetTreeWidget()->viewport()->mapToGlobal(point));
}

//////////////////////////////////////////////////////////////////////////
void CParticleDialog::OnPick()
{
	if (!CParticlePickCallback::IsActive())
		GetIEditorImpl()->GetLevelEditorSharedState()->PickObject(new CParticlePickCallback);
	else
		GetIEditorImpl()->GetLevelEditorSharedState()->CancelPick();
}

//////////////////////////////////////////////////////////////////////////
void CParticleDialog::OnCopy()
{
	CParticleItem* pParticles = GetSelected();
	if (pParticles)
	{
		XmlNodeRef node = XmlHelpers::CreateXmlNode("Particles");
		CBaseLibraryItem::SerializeContext ctx(node, false);
		ctx.bCopyPaste = true;

		CClipboard clipboard;
		pParticles->Serialize(ctx);
		clipboard.Put(node);
	}
}

//////////////////////////////////////////////////////////////////////////
void CParticleDialog::OnPaste()
{
	if (!m_pLibrary)
		return;

	CParticleItem* pItem = GetSelected();
	if (!pItem)
		return;

	CClipboard clipboard;
	if (clipboard.IsEmpty())
		return;
	XmlNodeRef node = clipboard.Get();
	if (!node)
		return;

	if (strcmp(node->getTag(), "Particles") == 0)
	{
		CUndo undo("Add particle library item");
		node->delAttr("Name");

		m_pPartManager->PasteToParticleItem(pItem, node, true);
		ReloadItems();
		SelectItem(pItem);
	}
}

//////////////////////////////////////////////////////////////////////////
void CParticleDialog::OnClone()
{
	if (!m_pLibrary || !m_pCurrentItem)
		return;

	OnCopy();
	if (AddItem(true))
		OnPaste();
}

void CParticleDialog::ReleasePreviewControl()
{
	if (m_pPreviewCtrl)
	{
		m_pPreviewCtrl->ReleaseObject();
		m_pPreviewCtrl->IdleUpdate(true);
	}
}

//////////////////////////////////////////////////////////////////////////
void CParticleDialog::ExpandCollapseAll(bool expand)
{
	if (expand)
		GetTreeWidget()->expandAll();
	else
		GetTreeWidget()->collapseAll();
}

//////////////////////////////////////////////////////////////////////////
CParticleDialog* CParticleDialog::GetCurrentInstance()
{
	return s_poCurrentInstance;
}

//////////////////////////////////////////////////////////////////////////
SResourceSelectionResult ParticleResourceSelector(const SResourceSelectorContext& context, const char* szPreviousValue)
{
	SResourceSelectionResult result{ false, szPreviousValue };

	if (context.useLegacyPicker)
	{
		std::vector<string> items;
		const char* openLibraryText = "[ Open Particle Database (might crash with empty DB!) ]";
		items.push_back(openLibraryText);
		{
			CParticleManager* pParticleManager = GetIEditorImpl()->GetParticleManager();

			IDataBaseItemEnumerator* pEnumerator = pParticleManager->GetItemEnumerator();
			for (IDataBaseItem* pItem = pEnumerator->GetFirst(); pItem; pItem = pEnumerator->GetNext())
			{
				items.emplace_back(pItem->GetFullName());
			}
			pEnumerator->Release();
		}

		CRY_ASSERT(context.parentWidget);
		CGenericSelectItemDialog dialog(context.parentWidget);
		dialog.SetMode(CGenericSelectItemDialog::eMODE_TREE);
		dialog.SetItems(items);
		dialog.SetTreeSeparator(".");

		dialog.PreSelectItem(szPreviousValue);
		bool accepted = dialog.DoModal() == IDOK;
		result.selectionAccepted = accepted;
		if (accepted)
		{
			if (dialog.GetSelectedItem() == openLibraryText)
			{
				GetIEditorImpl()->OpenDataBaseLibrary(EDB_TYPE_PARTICLE);
				result.selectedResource = "";
			}
			else
			{
				result.selectedResource = dialog.GetSelectedItem().c_str();
			}
		}

	}
	else
	{
		QString relativeFilename(szPreviousValue);

		CEngineFileDialog::OpenParams dialogParams(CEngineFileDialog::OpenFile);
		dialogParams.initialDir = QtUtil::ToQString(PathUtil::GetPathWithoutFilename(relativeFilename.toLocal8Bit().constData()));
		if (!relativeFilename.isEmpty())
		{
			dialogParams.initialFile = szPreviousValue;
		}

		dialogParams.extensionFilters = CExtensionFilter::Parse("Particle Files (*.pfx)|*.pfx||");
		CEngineFileDialog fileDialog(dialogParams);
		bool accepted = fileDialog.exec() == QDialog::Accepted;
		result.selectionAccepted = accepted;
		if (accepted)
		{
			auto files = fileDialog.GetSelectedFiles();
			CRY_ASSERT(!files.empty());
			result.selectedResource = files.front().toLocal8Bit().constData();
		}
	}

	return result;
}

SResourceSelectionResult ParticleAssetSelector(const SResourceSelectorContext& context, const char* szPreviousValue)
{
	return SStaticAssetSelectorEntry::SelectFromAsset(context, { "Particles" }, szPreviousValue);
}

SResourceSelectionResult ParticleSelector(const SResourceSelectorContext& context, const char* szPreviousValue)
{
	const auto pickerState = (EAssetResourcePickerState)GetIEditor()->GetSystem()->GetIConsole()->GetCVar("ed_enableAssetPickers")->GetIVal();
	if (!context.useLegacyPicker && pickerState == EAssetResourcePickerState::EnableRecommended || pickerState == EAssetResourcePickerState::EnableAll)
	{
		return ParticleAssetSelector(context, szPreviousValue);
	}
	else
	{
		return ParticleResourceSelector(context, szPreviousValue);
	}
}

SResourceValidationResult ValidateParticlePath(const SResourceSelectorContext& context, const char* szNewValue, const char* szPreviousValue)
{
	SResourceValidationResult result{ true, szNewValue };
	if (!szNewValue || !*szNewValue)
	{
		result.validatedResource = "";
		result.isValid = false;
		return result;
	}

	QString newPath(szNewValue);
	if (newPath.indexOf(".pfx") != -1)
	{
		const FileSystem::SnapshotPtr& snapshot = GetIEditorImpl()->GetFileSystemEnumerator()->GetCurrentSnapshot();

		if (!snapshot->GetFileByEnginePath(newPath))
		{
			if (!snapshot->GetFileByEnginePath(PathUtil::GetGameFolder() + "/" + QString(newPath)))
			{
				result.validatedResource = szPreviousValue;
				result.isValid = false;
			}
		}
	}
	else
	{
		CParticleManager* pParticleManager = GetIEditorImpl()->GetParticleManager();
		IDataBaseItem* pDBItem = pParticleManager->FindItemByName(szPreviousValue);

		if (!pDBItem)
		{
			result.validatedResource = szPreviousValue;
			result.isValid = false;
		}
	}

	return result;
}

void EditParticle(const SResourceSelectorContext& context, const char* szAssetPath)
{
	QString path(szAssetPath);
	if (path.indexOf(".pfx") == -1)
	{
		IDataBaseManager* pDBManager = GetIEditorImpl()->GetParticleManager();

		if (!pDBManager)
			return;

		IDataBaseItem* pDBItem = pDBManager->FindItemByName(szAssetPath);
		if (!pDBItem)
			return;

		GetIEditorImpl()->OpenDataBaseLibrary(EDB_TYPE_PARTICLE, pDBItem);
	}
	else
	{
		GetIEditorImpl()->ExecuteCommand(QString("particle.show_effect '%1'").arg(szAssetPath).toLocal8Bit().constData());
	}
}

REGISTER_RESOURCE_EDITING_SELECTOR_WITH_LEGACY_SUPPORT("ParticleLegacy", ParticleSelector, ValidateParticlePath, EditParticle, "")
REGISTER_RESOURCE_EDITING_SELECTOR("Particle", ParticleSelector, ValidateParticlePath, EditParticle, "")
