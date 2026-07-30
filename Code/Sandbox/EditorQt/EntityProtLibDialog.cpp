// Copyright 2004-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "EntityProtLibDialog.h"

#include "Material/MaterialManager.h"
#include "Objects/ProtEntityObject.h"
#include "Objects/SelectionGroup.h"
#include "Objects/EntityScript.h"
#include "EntityPrototypeManager.h"
#include "SelectEntityClsDialog.h"
#include "ViewManager.h"
#include "IEditorImpl.h"
#include "QT/Widgets/QVarBlockPropertyTree.h"
#include "QT/Widgets/QPreviewWidget.h"

#include <IObjectManager.h>
#include <Controls/QuestionDialog.h>
#include <Util/Clipboard.h>

#include <Dialogs/QGroupDialog.h>
#include <Serialization/QPropertyTreeLegacy/QPropertyTreeLegacy.h>
#include <QAction>
#include <QDialogButtonBox>
#include <QLabel>
#include <QMenu>
#include <QSettings>
#include <QSizePolicy>
#include <QSplitter>
#include <QTimer>
#include <QTreeWidget>
#include <QVBoxLayout>

CEntityProtLibDialog::CEntityProtLibDialog(QWidget* pParent)
	: CQtLibraryDialog(GetIEditorImpl()->GetEntityProtManager(), pParent)
	, m_pEntityManager(GetIEditorImpl()->GetEntityProtManager())
{
	SetLayoutSettingsKey(QStringLiteral("DataBaseView/EntityLibrary/QtLayout2"));
	m_pEntitySystem = GetIEditorImpl()->GetSystem()->GetIEntitySystem();
	BuildEntityUi();
	ReloadLibs();
}

CEntityProtLibDialog::~CEntityProtLibDialog()
{
	if (IsLayoutInitialized())
	{
		QSettings settings;
		if (m_pHorizontalSplitter)
			settings.setValue(QStringLiteral("DataBaseView/EntityLibrary/QtLayout2/HorizontalSplitter"), m_pHorizontalSplitter->saveState());
		if (m_pPropertiesSplitter)
			settings.setValue(QStringLiteral("DataBaseView/EntityLibrary/QtLayout2/PropertiesSplitter"), m_pPropertiesSplitter->saveState());
		if (m_pPreviewSplitter)
			settings.setValue(QStringLiteral("DataBaseView/EntityLibrary/QtLayout2/PreviewSplitter"), m_pPreviewSplitter->saveState());
	}
	ReleaseEntity();
}

void CEntityProtLibDialog::BuildEntityUi()
{
	QTreeWidget* pTree = GetTreeWidget();
	pTree->setContextMenuPolicy(Qt::CustomContextMenu);
	connect(pTree, &QWidget::customContextMenuRequested, this, &CEntityProtLibDialog::ShowTreeContextMenu);

	auto* pDetails = new QWidget;
	auto* pDetailsLayout = new QVBoxLayout(pDetails);
	pDetailsLayout->setContentsMargins(0, 0, 0, 0);
	pDetailsLayout->setSpacing(2);
	m_pEntityClassCaption = new QLabel(pDetails);
	m_pEntityClassCaption->setAlignment(Qt::AlignCenter);
	m_pEntityClassCaption->setFrameShape(QFrame::StyledPanel);
	m_pEntityClassCaption->setFixedHeight(30);
	m_pEntityClassCaption->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
	pDetailsLayout->addWidget(m_pEntityClassCaption);

	m_pHorizontalSplitter = new QSplitter(Qt::Horizontal, pDetails);
	m_pPropertiesSplitter = new QSplitter(Qt::Vertical);
	m_pPropsTree = new QVarBlockPropertyTree;
	m_pArchetypeExtensionPropsTree = new QPropertyTreeLegacy;
	m_pArchetypeExtensionPropsTree->setUndoEnabled(true);
	PropertyTreeStyle archetypeExtensionTreeStyle(QPropertyTreeLegacy::defaultTreeStyle());
	archetypeExtensionTreeStyle.propertySplitter = false;
	m_pArchetypeExtensionPropsTree->setTreeStyle(archetypeExtensionTreeStyle);
	m_pArchetypeExtensionPropsTree->setCompact(true);
	m_pArchetypeExtensionPropsTree->setHideSelection(true);
	m_pArchetypeExtensionPropsTree->setExpandLevels(1);
	connect(m_pArchetypeExtensionPropsTree, &QPropertyTreeLegacy::signalChanged, this, [this]() { OnArchetypeExtensionPropsChanged(); });
	m_pPropertiesSplitter->addWidget(m_pPropsTree);
	if (m_pEntitySystem->GetEntityArchetypeManagerExtension())
	{
		m_pPropertiesSplitter->addWidget(m_pArchetypeExtensionPropsTree);
		m_pPropertiesSplitter->setStretchFactor(0, 1);
		m_pPropertiesSplitter->setStretchFactor(1, 0);
		m_pPropertiesSplitter->setSizes({ 1000, 10 });
	}

	m_pPreviewSplitter = new QSplitter(Qt::Vertical);
	m_pObjectPropsTree = new QVarBlockPropertyTree;
	m_pPreviewCtrl = new QPreviewWidget(QString());
	m_pPreviewSplitter->addWidget(m_pObjectPropsTree);
	m_pPreviewSplitter->addWidget(m_pPreviewCtrl);
	m_pPreviewSplitter->setStretchFactor(0, 3);
	m_pPreviewSplitter->setStretchFactor(1, 1);
	m_pPreviewSplitter->setSizes({ 300, 100 });
	m_pHorizontalSplitter->addWidget(m_pPropertiesSplitter);
	m_pHorizontalSplitter->addWidget(m_pPreviewSplitter);
	m_pHorizontalSplitter->setStretchFactor(0, 0);
	m_pHorizontalSplitter->setStretchFactor(1, 1);
	m_pHorizontalSplitter->setSizes({ 400, 1000 });
	pDetailsLayout->addWidget(m_pHorizontalSplitter, 1);
	GetContentSplitter()->addWidget(pDetails);
	GetContentSplitter()->setStretchFactor(0, 0);
	GetContentSplitter()->setStretchFactor(1, 1);
	GetContentSplitter()->setSizes({ 200, 1000 });

	AddPageToolBarAction("icons:General/Assign_To_Selection.ico", tr("Assign to Selected Objects"), [this]() { OnAssignToSelection(); });
	AddPageToolBarAction("icons:General/Go_To_Selection.ico", tr("Select Assigned Objects"), [this]() { OnSelectAssignedObjects(); });
	AddPageToolBarAction("icons:General/Reload.ico", tr("Reload Entity Script"), [this]() { OnReloadEntityScript(); });

	QTimer::singleShot(0, this, [this]()
	{
		auto setFirstPaneSize = [](QSplitter* pSplitter, int firstPaneSize)
		{
			if (pSplitter->count() < 2)
				return;
			const int extent = (pSplitter->orientation() == Qt::Horizontal ? pSplitter->width() : pSplitter->height()) - pSplitter->handleWidth();
			if (extent <= 1)
				return;
			const int firstSize = qBound(1, firstPaneSize, extent - 1);
			pSplitter->setSizes({ firstSize, extent - firstSize });
		};

		QSettings settings;
		const auto restoreOrDefault = [&settings, &setFirstPaneSize](QSplitter* pSplitter, const char* key, int defaultSize)
		{
			const QByteArray state = settings.value(QString::fromLatin1(key)).toByteArray();
			if (state.isEmpty() || !pSplitter->restoreState(state))
				setFirstPaneSize(pSplitter, defaultSize);
		};

		restoreOrDefault(m_pHorizontalSplitter, "DataBaseView/EntityLibrary/QtLayout2/HorizontalSplitter", 400);
		if (m_pPropertiesSplitter->count() > 1)
			restoreOrDefault(m_pPropertiesSplitter, "DataBaseView/EntityLibrary/QtLayout2/PropertiesSplitter", m_pPropertiesSplitter->height() - m_pPropertiesSplitter->handleWidth() - 10);
		restoreOrDefault(m_pPreviewSplitter, "DataBaseView/EntityLibrary/QtLayout2/PreviewSplitter", (m_pPreviewSplitter->height() - m_pPreviewSplitter->handleWidth()) * 3 / 4);
	});
}

void CEntityProtLibDialog::OnAddPrototype()
{
	if (!m_pLibrary)
		return;
	string library = m_selectedLib;
	if (library.IsEmpty())
		return;
	string entityClass = SelectEntityClass();
	if (entityClass.IsEmpty())
		return;

	QGroupDialog dlg(QObject::tr("New Entity Name"));
	dlg.SetGroup(m_selectedGroup);
	dlg.SetString(entityClass);
	if (dlg.exec() != QDialog::Accepted || dlg.GetString().IsEmpty())
	{
		return;
	}

	CUndo undo("Add entity prototype library item");
	CEntityPrototype* prototype = static_cast<CEntityPrototype*>(m_pEntityManager->CreateItem(m_pLibrary));

	// Make prototype name.
	if (!SetItemName(prototype, dlg.GetGroup().GetString(), dlg.GetString().GetString()))
	{
		m_pEntityManager->DeleteItem(prototype);
		return;
	}
	// Assign entity class to prototype.
	prototype->SetEntityClassName(entityClass);

	ReloadItems();
	SelectItem(prototype);
}

string CEntityProtLibDialog::SelectEntityClass()
{
	CSelectEntityClsDialog dlg;
	if (dlg.DoModal() == IDOK)
	{
		return dlg.GetEntityClass();
	}
	return "";
}

bool CEntityProtLibDialog::MarkOrUnmarkPropertyField(IVariable* varArchetype, IVariable* varEntScript)
{
	bool bUpdated = false;

	if (varArchetype && varEntScript && varArchetype->GetName() == varEntScript->GetName())
	{
		// Determine if flags or name needs to change
		string strArchetypeValue = varArchetype->GetDisplayValue();
		string strEntScriptValue = varEntScript->GetDisplayValue();
		int nOldFlags = varArchetype->GetFlags();
		int nNewFlags = nOldFlags;
		if (strArchetypeValue == strEntScriptValue)
		{
			nNewFlags &= ~IVariable::UI_BOLD;
		}
		else
		{
			nNewFlags |= IVariable::UI_BOLD;
		}

		// Update anything that changed
		if (nOldFlags != nNewFlags)
		{
			varArchetype->SetFlags(nNewFlags);
			bUpdated = true;
		}

		// Set/Clear the script default shown in conjunction with the tooltip.
		ASSERT(m_pPropsTree && m_pPropsTree->ContainsVariable(varArchetype));
		if (m_pPropsTree)
		{
			m_pPropsTree->SetScriptDefault(
			  varArchetype,
			  strArchetypeValue == strEntScriptValue ? nullptr : strEntScriptValue.c_str());
		}
	}

	return bUpdated;
}

void CEntityProtLibDialog::MarkFieldsThatDifferFromScriptDefaults(IVariable* varArchetype, IVariable* varEntScript)
{
	if (varArchetype && varEntScript && varArchetype->GetName() == varEntScript->GetName())
	{
		if (varArchetype->GetNumVariables() > 0 && varEntScript->GetNumVariables() > 0)
		{
			for (int i = 0; i < varArchetype->GetNumVariables(); i++)
			{
				IVariable* varArchetype2 = varArchetype->GetVariable(i);
				string strNameArchetype2 = varArchetype2 ? varArchetype2->GetName() : "{unknown}";
				IVariable* varEntScript2 = NULL;
				string strNameEntScript2 = "<unknown>";
				for (int j = 0; strNameArchetype2 != strNameEntScript2 && j < varEntScript->GetNumVariables(); j++)
				{
					varEntScript2 = varEntScript->GetVariable(j);
					strNameEntScript2 = varEntScript2 ? varEntScript2->GetName() : "<unknown>";
				}
				MarkFieldsThatDifferFromScriptDefaults(varArchetype2, varEntScript2);
			}
		}
		else if (varArchetype->GetNumVariables() == 0 && varEntScript->GetNumVariables() == 0)
		{
			MarkOrUnmarkPropertyField(varArchetype, varEntScript);
		}
	}
}

void CEntityProtLibDialog::MarkFieldsThatDifferFromScriptDefaults(CVarBlock* pArchetypeVarBlock, CVarBlock* pEntScriptVarBlock)
{
	if (pArchetypeVarBlock && pEntScriptVarBlock)
	{
		for (int i = 0; i < pArchetypeVarBlock->GetNumVariables(); i++)
		{
			IVariable* varArchetype = pArchetypeVarBlock->GetVariable(i);
			IVariable* varEntScript = pEntScriptVarBlock->FindVariable(varArchetype ? varArchetype->GetName() : "");
			MarkFieldsThatDifferFromScriptDefaults(varArchetype, varEntScript);
		}
	}
}

class CArchetypeExtensionPropsWrapper
{
public:
	CArchetypeExtensionPropsWrapper()
		: m_pArchetype()
	{}

	void SetArchetype(IEntityArchetype* pArchetype)
	{
		m_pArchetype = pArchetype;
	}

	void Serialize(Serialization::IArchive& archive)
	{
		if (m_pArchetype)
		{
			if (IEntityArchetypeManagerExtension* pExtension = gEnv->pEntitySystem->GetEntityArchetypeManagerExtension())
			{
				pExtension->Serialize(*m_pArchetype, archive);
			}
		}
	}

private:
	IEntityArchetype* m_pArchetype;
};

void CEntityProtLibDialog::SelectItem(CBaseLibraryItem* item, bool bForceReload)
{
	bool bChanged = item != m_pCurrentItem || bForceReload;
	CQtLibraryDialog::SelectItem(item, bForceReload);

	if (!bChanged)
		return;

	CEntityPrototype* prototype = (CEntityPrototype*)item;

	// Empty preview control.
	m_pPreviewCtrl->SetEntity(nullptr);
	m_pPreviewCtrl->LoadFile(QString(), false);

	m_pEntityClassCaption->clear();
	m_pPropsTree->Clear();
	m_pObjectPropsTree->Clear();

	string scriptName;
	if (prototype && prototype->GetScript())
	{
		scriptName = prototype->GetScript()->GetName();
		string caption = scriptName + "   :   " + item->GetFullName();
		m_pEntityClassCaption->setText(QString::fromLocal8Bit(caption.c_str()));
	}

	if (prototype && prototype->GetProperties())
	{
		m_pPropsTree->SetRootName(QStringLiteral("Class Properties"));
		m_pPropsTree->SetUpdateCallback([this](IVariable* pVariable) { OnUpdateProperties(pVariable); });
		m_pPropsTree->SetVarBlock(prototype->GetProperties());

		CVarBlock* pArchetypeVarBlock = prototype->GetProperties();
		CVarBlock* pEntScriptVarBlock = prototype->GetScript() ? prototype->GetScript()->GetDefaultProperties() : NULL;
		MarkFieldsThatDifferFromScriptDefaults(pArchetypeVarBlock, pEntScriptVarBlock);

		m_pObjectPropsTree->SetRootName(QStringLiteral("Object Params"));
		m_pObjectPropsTree->SetUpdateCallback([this](IVariable* pVariable) { OnUpdateProperties(pVariable); });
		m_pObjectPropsTree->SetVarBlock(prototype->GetObjectVarBlock());
	}

	if (prototype)
	{
		IEntityArchetype* pArchetype = prototype->GetIEntityArchetype();
		if (gEnv->pEntitySystem->GetEntityArchetypeManagerExtension())
		{
			static CArchetypeExtensionPropsWrapper wrapper;
			wrapper.SetArchetype(pArchetype);

			m_pArchetypeExtensionPropsTree->attach(Serialization::SStruct(wrapper));
		}
		else
		{
			m_pArchetypeExtensionPropsTree->detach();
		}
	}

	UpdatePreview();
}

void CEntityProtLibDialog::UpdatePreview()
{
	CEntityPrototype* prototype = GetSelectedPrototype();
	if (!prototype)
		return;

	CEntityScript* script = prototype->GetScript();
	if (!script)
		return;
	// Load script if its not loaded yet.
	if (!script->IsValid())
	{
		if (!script->Load())
			return;
	}

	// Make visual object for this entity.
	m_visualObject = "";
	m_PrototypeMaterial = "";

	CVarBlock* pObjectVarBlock = prototype->GetProperties();
	if (pObjectVarBlock)
	{
		IVariable* pPrototypeMaterial = pObjectVarBlock->FindVariable("PrototypeMaterial");
		if (pPrototypeMaterial)
			pPrototypeMaterial->Get(m_PrototypeMaterial);
	}

	string visualObjectPath = "";

	CVarBlock* pProperties = prototype->GetProperties();
	if (pProperties)
	{
		IVariable* pVar = pProperties->FindVariable("object_Model", true);
		if (pVar)
			pVar->Get(visualObjectPath);

		if (visualObjectPath.IsEmpty())
		{
			pVar = pProperties->FindVariable("fileModel", true);
			if (pVar)
				pVar->Get(visualObjectPath);
		}
		if (visualObjectPath.IsEmpty())
		{
			pVar = pProperties->FindVariable("objModel", true);
			if (pVar)
				pVar->Get(visualObjectPath);
		}
	}

	if (m_visualObject.IsEmpty())
	{
		m_visualObject = script->GetClass()->GetEditorClassInfo().sHelper;
	}

	const QString visualObject = QString::fromLocal8Bit(m_visualObject.GetString());
	if (!m_visualObject.IsEmpty() && visualObject != m_pPreviewCtrl->GetLoadedFile())
	{
		m_pPreviewCtrl->LoadFile(visualObject, false);
		m_pPreviewCtrl->FitToScreen();
	}

	if (!m_PrototypeMaterial.IsEmpty())
	{
		CMaterial* poPrototypeMaterial = GetIEditorImpl()->GetMaterialManager()->LoadMaterial(m_PrototypeMaterial);
		m_pPreviewCtrl->SetMaterial(poPrototypeMaterial);
	}

	m_pPreviewCtrl->SetGrid(true);
}

void CEntityProtLibDialog::SpawnEntity(CEntityPrototype* prototype)
{
	assert(prototype);

	ReleaseEntity();

	CEntityScript* script = prototype->GetScript();
	if (!script)
		return;
	// Load script if its not loaded yet.
	if (!script->IsValid())
	{
		if (!script->Load())
			return;
	}

	/*
	   CEntityDesc ed;
	   ed.ClassId = script->GetClsId();
	   ed.name = prototype->GetName();

	   m_entity = m_pEntitySystem->SpawnEntity( ed,false );
	   if (m_entity)
	   {
	   if (prototype->GetProperties())
	   {
	    // Assign to entity properties of prototype.
	    script->SetProperties( m_entity,prototype->GetProperties(),false );
	   }
	   // Initialize properties.
	   if (!m_pEntitySystem->InitEntity( m_entity,ed ))
	    m_entity = 0;

	   //////////////////////////////////////////////////////////////////////////
	   // Make visual object for this entity.
	   //////////////////////////////////////////////////////////////////////////
	   m_visualObject = script->GetVisualObject();

	   m_scriptDialog.SetScript( script,m_entity );
	   }
	 */
}

void CEntityProtLibDialog::ReleaseEntity()
{
	m_visualObject = "";
	m_PrototypeMaterial = "";
	/*
	   if (m_entity)
	   {
	   m_entity->SetDestroyable(true);
	   m_pEntitySystem->RemoveEntity( m_entity->GetId(),true );
	   }
	 */
	m_entity = 0;
	//m_scriptDialog.SetScript( 0,0 );
}

void CEntityProtLibDialog::Update()
{
	if (!m_bEntityPlaying)
		return;

	// Update preview control.
	if (m_entity)
	{
		m_pPreviewCtrl->IdleUpdate(true);
	}
}

void CEntityProtLibDialog::OnUpdateProperties(IVariable* var)
{
	CEntityPrototype* prototype = GetSelectedPrototype();
	if (prototype != 0)
	{
		// Mark prototype library modified.
		prototype->GetLibrary()->SetModified();

		CEntityScript* script = prototype->GetScript();
		CVarBlock* props = prototype->GetProperties();
		if (script && props && m_entity != 0)
		{
			// Set entity properties.
			script->CopyPropertiesToScriptTable(m_entity, props, true);
		}
		prototype->Update();

		CVarBlock* pEntScriptVarBlock = script ? script->GetDefaultProperties() : NULL;
		IVariable* varEntScript = pEntScriptVarBlock ? pEntScriptVarBlock->FindVariable(var ? var->GetName() : "") : NULL;
		if (var && varEntScript && MarkOrUnmarkPropertyField(var, varEntScript))
		{
			// If flags have been changed for this field, make sure the item gets redrawn.
			ASSERT(m_pPropsTree->ContainsVariable(var));
			m_pPropsTree->ReloadValues();
		}
	}

	if (var && var->GetType() == IVariable::STRING)
	{
		// When model is updated we need to reload preview.
		UpdatePreview();
	}
}

void CEntityProtLibDialog::OnShowDescription()
{
}

void CEntityProtLibDialog::OnPlay()
{
	m_bEntityPlaying = !m_bEntityPlaying;

}

void CEntityProtLibDialog::OnArchetypeExtensionPropsChanged()
{
	if (CEntityPrototype* pPrototype = GetSelectedPrototype())
	{
		pPrototype->GetLibrary()->SetModified();
		pPrototype->Update();
	}
}

void CEntityProtLibDialog::OnReloadEntityScript()
{
	CEntityPrototype* prototype = GetSelectedPrototype();
	if (prototype)
	{
		prototype->Reload();
		_smart_ptr<CEntityPrototype> sel = prototype;
		SelectItem(prototype);
	}
}

CEntityPrototype* CEntityProtLibDialog::GetSelectedPrototype()
{
	CBaseLibraryItem* item = m_pCurrentItem;
	return (CEntityPrototype*)item;
}

void CEntityProtLibDialog::OnDescriptionChange()
{
	/*
	   string desc;
	   m_descriptionEditBox.GetWindowText( desc );
	   if (GetSelectedPrototype())
	   {
	   GetSelectedPrototype()->SetDescription( desc );
	   GetSelectedPrototype()->GetLibrary()->SetModified();
	   }
	 */
}

void CEntityProtLibDialog::OnAssignToSelection()
{
	CEntityPrototype* pPrototype = GetSelectedPrototype();
	if (!pPrototype)
		return;

	CUndo undo("Assign Archetype");

	const CSelectionGroup* pSel = GetIEditorImpl()->GetSelection();
	if (!pSel->IsEmpty())
	{
		for (int i = 0; i < pSel->GetCount(); i++)
		{
			CBaseObject* pObject = pSel->GetObject(i);
			if (dynamic_cast<const CProtEntityObject*>(pObject))
			{
				CProtEntityObject* pProtEntity = (CProtEntityObject*)pObject;
				pProtEntity->SetPrototype(pPrototype, true);
			}
		}
	}
}

void CEntityProtLibDialog::OnSelectAssignedObjects()
{
	CEntityPrototype* pItem = GetSelectedPrototype();
	if (!pItem)
		return;

	CBaseObjectsArray objects;
	GetIEditorImpl()->GetObjectManager()->GetObjects(objects);
	for (int i = 0; i < objects.size(); i++)
	{
		CBaseObject* pObject = objects[i];
		if (dynamic_cast<const CProtEntityObject*>(pObject))
		{
			CProtEntityObject* protEntity = (CProtEntityObject*)pObject;
			if (protEntity->GetPrototype() != pItem)
				continue;
			if (pObject->IsHidden() || pObject->IsFrozen())
				continue;
			GetIEditorImpl()->GetObjectManager()->AddObjectToSelection(pObject);
		}
	}
}

void CEntityProtLibDialog::ShowTreeContextMenu(const QPoint& point)
{
	QTreeWidgetItem* pTreeItem = GetTreeWidget()->itemAt(point);
	auto* pItem = static_cast<CEntityPrototype*>(ItemFromTree(pTreeItem));
	if (!pItem)
		return;
	GetTreeWidget()->setCurrentItem(pTreeItem);
	SelectItem(pItem);

	QMenu menu(this);
	menu.addAction(tr("Cut"), this, [this]() { OnCut(); });
	menu.addAction(tr("Copy"), this, &CEntityProtLibDialog::OnCopy);
	QAction* pPaste = menu.addAction(tr("Paste"), this, &CEntityProtLibDialog::OnPaste);
	CClipboard clipboard;
	pPaste->setEnabled(!clipboard.IsEmpty());
	menu.addAction(tr("Clone"), this, [this]() { OnClone(); });
	menu.addSeparator();
	menu.addAction(tr("Rename"), this, [this]() { OnRenameItem(); });
	menu.addAction(tr("Delete"), this, [this]() { OnRemoveItem(); });
	menu.addSeparator();
	menu.addAction(tr("Assign to Selected Objects"), this, &CEntityProtLibDialog::OnAssignToSelection);
	menu.addAction(tr("Select Assigned Objects"), this, &CEntityProtLibDialog::OnSelectAssignedObjects);
	menu.addAction(tr("Reload"), this, &CEntityProtLibDialog::OnReloadEntityScript);
	menu.addAction(tr("Change Entity Class"), this, &CEntityProtLibDialog::OnChangeEntityClass);
	menu.exec(GetTreeWidget()->viewport()->mapToGlobal(point));
}

void CEntityProtLibDialog::OnCopy()
{
	CBaseLibraryItem* pItem = m_pCurrentItem;
	if (pItem)
	{
		CClipboard clipboard;
		XmlNodeRef node = XmlHelpers::CreateXmlNode("EntityPrototype");
		CBaseLibraryItem::SerializeContext ctx(node, false);
		ctx.bCopyPaste = true;
		pItem->Serialize(ctx);
		clipboard.Put(node);
	}
}

void CEntityProtLibDialog::OnPaste()
{
	if (!m_pLibrary)
		return;

	CClipboard clipboard;
	XmlNodeRef node = clipboard.Get();
	if (!node)
		return;

	if (strcmp(node->getTag(), "EntityPrototype") == 0)
	{
		// This is material node.
		CUndo undo("Add entity prototype library item");
		CBaseLibrary* pLib = m_pLibrary;
		CEntityPrototype* pItem = m_pEntityManager->LoadPrototype((CEntityPrototypeLibrary*)pLib, node);
		if (pItem)
		{
			ReloadItems();
			SelectItem(pItem);
		}
	}
}

void CEntityProtLibDialog::OnChangeEntityClass()
{
	CBaseLibraryItem* pItem = m_pCurrentItem;
	if (pItem)
	{
		CEntityPrototype* pPrototype = (CEntityPrototype*)pItem;
		string entityClass = SelectEntityClass();
		if (entityClass.IsEmpty())
			return;

		pPrototype->SetEntityClassName(entityClass);

		SelectItem(pItem, true);

		//////////////////////////////////////////////////////////////////////////
		// Reload entity prototype on all entities.
		//////////////////////////////////////////////////////////////////////////
		CBaseObjectsArray objects;
		GetIEditorImpl()->GetObjectManager()->GetObjects(objects);
		for (int i = 0; i < objects.size(); i++)
		{
			CBaseObject* pObject = objects[i];
			if (dynamic_cast<const CProtEntityObject*>(pObject))
			{
				CProtEntityObject* pProtEntity = (CProtEntityObject*)pObject;
				if (pProtEntity->GetPrototype()->GetGUID() == pPrototype->GetGUID())
				{
					pProtEntity->SetPrototype(pPrototype, true);
				}
			}
		}
	}
}

void CEntityProtLibDialog::OnRemoveLibrary()
{
	string library = m_selectedLib;
	if (library.IsEmpty())
		return;

	if (QDialogButtonBox::StandardButton::Yes == CQuestionDialog::SQuestion(QObject::tr(""), QObject::tr("All objects from this library will be deleted from the level.\r\nAre you sure you want to delete this library?")))
	{
		CBaseObjectsArray objects;
		GetIEditorImpl()->GetObjectManager()->GetObjects(objects);
		for (int i = 0; i < objects.size(); i++)
		{
			CBaseObject* pObject = objects[i];
			if (dynamic_cast<const CProtEntityObject*>(pObject))
			{
				CProtEntityObject* pProtEntity = (CProtEntityObject*)pObject;
				if (pProtEntity && pProtEntity->GetPrototype() && pProtEntity->GetPrototype()->GetLibrary())
				{
					string name = pProtEntity->GetPrototype()->GetLibrary()->GetName();
					if (!strcmp(name, library))
						GetIEditorImpl()->GetObjectManager()->DeleteObject(pObject);
				}
			}
		}
		CQtLibraryDialog::OnRemoveLibrary();
	}
}
