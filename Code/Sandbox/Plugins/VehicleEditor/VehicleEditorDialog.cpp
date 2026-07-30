// Copyright 2005-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"

#include "VehicleEditorDialog.h"
#include "QtViewPane.h"
#include "Objects/EntityObject.h"
#include "Util/PakFile.h"
#include "Objects/SelectionGroup.h"

#include "VehiclePrototype.h"
#include "VehicleData.h"
#include "VehicleXMLSaver.h"
#include "VehicleMovementPanel.h"
#include "VehiclePartsPanel.h"
#include "VehicleFXPanel.h"
#include "VehicleHelperObject.h"
#include "VehiclePart.h"
#include "VehicleComp.h"
#include "VehicleModificationDialog.h"
#include "VehiclePaintsPanel.h"
#include "VehicleXMLHelper.h"
#include "Controls/QuestionDialog.h"
#include "PathUtils.h"
#include "IUndoObject.h"

#include <FileDialogs/SystemFileDialog.h>
#include <QApplication>
#include <QDir>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QPushButton>
#include <QTabWidget>
#include <QVBoxLayout>

REGISTER_VIEWPANE_FACTORY_AND_MENU(CVehicleEditorDialog, "Vehicle Editor", "Game", false, "Deprecated")

//////////////////////////////////////////////////////////////////////////
CVehicleEditorDialog::CVehicleEditorDialog(QWidget* pParent)
	: CDockableWidget(pParent)
	, m_pVehicle(nullptr)
	, m_movementPanel(nullptr)
	, m_partsPanel(nullptr)
	, m_FXPanel(nullptr)
	, m_paintsPanel(nullptr)
	, m_pTabs(new QTabWidget(this))
	, m_pSaveButton(new QPushButton(tr("Save"), this))
	, m_pSaveAsButton(new QPushButton(tr("Save As..."), this))
	, m_pModificationsButton(new QPushButton(tr("Modifications..."), this))
{
	setWindowTitle(tr("Vehicle Editor"));

	auto* pOpenButton = new QPushButton(tr("Open Selected"), this);
	auto* pNewButton = new QPushButton(tr("New"), this);
	auto* pTaskLayout = new QHBoxLayout;
	pTaskLayout->addWidget(pNewButton);
	pTaskLayout->addWidget(pOpenButton);
	pTaskLayout->addWidget(m_pSaveButton);
	pTaskLayout->addWidget(m_pSaveAsButton);
	pTaskLayout->addWidget(m_pModificationsButton);
	pTaskLayout->addStretch();

	m_partsPanel = new CVehiclePartsPanel(this, m_pTabs);
	m_movementPanel = new CVehicleMovementPanel(this, m_pTabs);
	m_FXPanel = new CVehicleFXPanel(this, m_pTabs);
	m_paintsPanel = new CVehiclePaintsPanel(m_pTabs);
	m_pTabs->addTab(m_partsPanel, tr("Structure"));
	m_pTabs->addTab(m_movementPanel, tr("Movement"));
	m_pTabs->addTab(m_FXPanel, tr("Particles"));
	m_pTabs->addTab(m_paintsPanel, tr("Paints"));

	m_panels.push_back(m_partsPanel);
	m_panels.push_back(m_movementPanel);
	m_panels.push_back(m_FXPanel);

	auto* pLayout = new QVBoxLayout(this);
	pLayout->setContentsMargins(0, 0, 0, 0);
	pLayout->addLayout(pTaskLayout);
	pLayout->addWidget(m_pTabs, 1);

	connect(pNewButton, &QPushButton::clicked, this, [this]() { OnFileNew(); });
	connect(pOpenButton, &QPushButton::clicked, this, [this]() { OnFileOpen(); });
	connect(m_pSaveButton, &QPushButton::clicked, this, [this]() { OnFileSave(); });
	connect(m_pSaveAsButton, &QPushButton::clicked, this, [this]() { OnFileSaveAs(); });
	connect(m_pModificationsButton, &QPushButton::clicked, this, [this]() { OnModsEdit(); });

	EnableEditingLinks(false);
}

//////////////////////////////////////////////////////////////////////////
CVehicleEditorDialog::~CVehicleEditorDialog()
{
	DeleteEditorObjects();
	DestroyVehiclePrototype();
}

//////////////////////////////////////////////////////////////////////////
void CVehicleEditorDialog::SetVehiclePrototype(CVehiclePrototype* pProt)
{
	// delete current objects, if present
	DeleteEditorObjects();

	DestroyVehiclePrototype();

	assert(pProt && pProt->GetVariable());
	m_pVehicle = pProt;

	m_pVehicle->signalChanged.Connect(this, &CVehicleEditorDialog::OnPrototypeEvent);

	if (m_pVehicle->GetCEntity())
	{
		m_pVehicle->GetCEntity()->signalChanged.Connect(this, &CVehicleEditorDialog::OnEntityEvent);
	}

	for (TVeedComponent::iterator it = m_panels.begin(); it != m_panels.end(); ++it)
	{
		(*it)->UpdateVehiclePrototype(m_pVehicle);
	}

	if (IVariable* pPaints = GetOrCreateChildVar(pProt->GetVariable(), "Paints"))
	{
		m_paintsPanel->InitPaints(pPaints);
	}

	m_pTabs->setCurrentWidget(m_partsPanel);
}

//////////////////////////////////////////////////////////////////////////
void CVehicleEditorDialog::OnPrototypeEvent(const CBaseObject* pObject, const CObjectEvent& event)
{
	// called upon prototype deletion
	if (event.m_type == OBJECT_ON_DELETE)
	{
		m_pVehicle = 0;
		EnableEditingLinks(false);
	}
}

//////////////////////////////////////////////////////////////////////////
void CVehicleEditorDialog::OnEntityEvent(const CBaseObject* pObject, const CObjectEvent& event)
{
	// called upon deletion of the entity the prototype points to
	if (event.m_type == OBJECT_ON_DELETE)
	{
		// delete prototype
		if (m_pVehicle)
		{
			GetIEditor()->GetObjectManager()->DeleteObject(m_pVehicle);
		}
	}
}

//////////////////////////////////////////////////////////////////////////
void CVehicleEditorDialog::EnableEditingLinks(bool enable)
{
	m_pSaveButton->setEnabled(enable);
	m_pSaveAsButton->setEnabled(enable);
	m_pModificationsButton->setEnabled(enable);
	for (int i = 0; i < m_pTabs->count(); ++i)
		m_pTabs->setTabEnabled(i, enable);
}

//////////////////////////////////////////////////////////////////////////
void CVehicleEditorDialog::OnMovementEdit()
{
	if (m_pVehicle)
		m_pTabs->setCurrentWidget(m_movementPanel);
}

//////////////////////////////////////////////////////////////////////////
void CVehicleEditorDialog::OnPartsEdit()
{
	if (m_pVehicle)
		m_pTabs->setCurrentWidget(m_partsPanel);
}

//////////////////////////////////////////////////////////////////////////
void CVehicleEditorDialog::OnFXEdit()
{
	if (m_pVehicle)
		m_pTabs->setCurrentWidget(m_FXPanel);
}

//////////////////////////////////////////////////////////////////////////
bool CVehicleEditorDialog::ApplyToVehicle(string filename, bool mergeFile)
{
	if (!m_pVehicle)
	{
		return false;
	}

	// save xml
	if (filename.GetLength() == 0)
	{
		filename = m_pVehicle->GetCEntity()->GetEntityClass() + string(".xml");
	}

	//update vehicle name corresponding to chosen filename
	if (IVariable* pName = GetChildVar(m_pVehicle->GetVariable(), "name"))
	{
		pName->Set(PathUtil::GetFileName(filename.GetString()));
	}

	m_pVehicle->ApplyClonedData();

	/*CPakFile pakFile;
	   if (pakFile.Open( VEHICLE_XML_PATH + filename )) // absolute path?
	   {
	   string xmlString = node->getXML();
	   pakFile.UpdateFile( VEHICLE_XML_PATH + filename, (void*)((const char*)xmlString), xmlString.GetLength() );
	   }*/

	string absDir = PathUtil::GamePathToCryPakPath(VEHICLE_XML_PATH);
	QDir().mkpath(QString::fromLocal8Bit(absDir.c_str()));
	string targetFile = absDir + filename;
	XmlNodeRef node;

	if (mergeFile)
	{
		const XmlNodeRef& vehicleDef = CVehicleData::GetXMLDef();
		DefinitionTable::ReloadUseReferenceTables(vehicleDef);
		node = VehicleDataMergeAndSave(targetFile, vehicleDef, m_pVehicle->GetVehicleData());
	}
	else
	{
		node = VehicleDataSave(VEHICLE_XML_DEF, m_pVehicle->GetVehicleData());
	}

	if (node != 0 && XmlHelpers::SaveXmlNode(node, targetFile))
	{
		CryLog("[CVehicleEditorDialog]: saved to %s.", targetFile);
	}
	else
	{
		CryLog("[CVehicleEditorDialog]: not saved!", targetFile);
		return false;
	}

	// update the vehicle prototype
	bool res = m_pVehicle->ReloadEntity();

	return res;
}

//////////////////////////////////////////////////////////////////////////
void CVehicleEditorDialog::DestroyVehiclePrototype()
{
	if (m_pVehicle == NULL)
	{
		return;
	}

	VehicleXml::CleanUp(m_pVehicle->GetVariable());

	m_pVehicle->signalChanged.DisconnectObject(this);

	if (m_pVehicle->GetCEntity() != NULL)
	{
		m_pVehicle->GetCEntity()->signalChanged.DisconnectObject(this);
	}

	GetIEditor()->DeleteObject(m_pVehicle);

	m_pVehicle = NULL;
}

//////////////////////////////////////////////////////////////////////////
void CVehicleEditorDialog::OnFileNew()
{
	CQuestionDialog::SWarning(tr("Vehicle Editor"),
		tr("To create a new vehicle, place an existing prototype in your level "
		   "(use DefaultVehicle for a nearly empty template), then use Save As. "
		   "Restart the editor to register the new vehicle class."));
}

//////////////////////////////////////////////////////////////////////////
void CVehicleEditorDialog::OnFileOpen()
{
	OpenVehicle();
}

//////////////////////////////////////////////////////////////////////////
void CVehicleEditorDialog::OnFileSave()
{
	if (!m_pVehicle)
	{
		CryLog("No active vehicle prototype, can't save to file");
		return;
	}

	ApplyToVehicle();
}

//////////////////////////////////////////////////////////////////////////
void CVehicleEditorDialog::OnFileSaveAs()
{
	if (!m_pVehicle)
	{
		CryLog("No active vehicle prototype");
		return;
	}

	// string dir = Path::GetPath(filename);
	const string path = PathUtil::GamePathToCryPakPath(VEHICLE_XML_PATH);
	CSystemFileDialog::RunParams dialogParams;
	dialogParams.title = QObject::tr("Save Vehicle Definition");
	dialogParams.initialDir = QDir(QString::fromLocal8Bit(path.c_str())).absolutePath();
	dialogParams.initialFile = QStringLiteral("MyVehicle.xml");
	dialogParams.extensionFilters << CExtensionFilter(QObject::tr("Vehicle XML Files"), QStringLiteral("xml"));
	const QString selectedFile = CSystemFileDialog::RunExportFile(dialogParams);

	if (!selectedFile.isEmpty())
	{
		QApplication::setOverrideCursor(Qt::WaitCursor);
		const string filename = selectedFile.toLocal8Bit().constData();

		if (ApplyToVehicle(PathUtil::GetFile(filename), false))
		{
			CryWarning(VALIDATOR_MODULE_EDITOR, VALIDATOR_WARNING, "The new vehicle entity will be registered at next Editor/Game launch.");
		}
		QApplication::restoreOverrideCursor();
	}
}

//////////////////////////////////////////////////////////////////////////////
namespace
{
void GetObjectsByClassRec(CBaseObject* pObject, const SObjectTypeQuery& typeQuery, std::vector<CBaseObject*>& objectsOut)
{
	if (pObject == NULL)
	{
		return;
	}

	if (typeQuery.Matches(pObject))
	{
		objectsOut.push_back(pObject);
	}

	for (int i = 0; i < pObject->GetChildCount(); i++)
	{
		CBaseObject* pChildObject = pObject->GetChild(i);
		GetObjectsByClassRec(pChildObject, typeQuery, objectsOut);
	}
}
}

void CVehicleEditorDialog::GetObjectsByClass(const SObjectTypeQuery& typeQuery, std::vector<CBaseObject*>& objects)
{
	GetObjectsByClassRec(m_pVehicle, typeQuery, objects);
}

//////////////////////////////////////////////////////////////////////////////
inline bool SortObjectsByName(CBaseObject* pObject1, CBaseObject* pObject2)
{
	return stricmp(pObject1->GetName(), pObject2->GetName()) < 0;
}

//////////////////////////////////////////////////////////////////////////////
void CVehicleEditorDialog::OnPropsSelChanged(IVariable* pVariable)
{
	if (!pVariable)
		return;

	int varType = pVariable->GetDataType();

	if (varType != IVariable::DT_VEEDHELPER && varType != IVariable::DT_VEEDPART
	    && varType != IVariable::DT_VEEDCOMP)
	{
		return;
	}

	std::vector<CBaseObject*> objects;

	switch (varType)
	{
	case IVariable::DT_VEEDHELPER:
		GetObjectsByClass(MakeObjectTypeQuery<CVehicleHelper>(), objects);
		// Components can be also specified as helpers...
		GetObjectsByClass(MakeObjectTypeQuery<CVehicleComponent>(), objects);
		break;

	case IVariable::DT_VEEDPART:
		GetObjectsByClass(MakeObjectTypeQuery<CVehiclePart>(), objects);
		break;

	case IVariable::DT_VEEDCOMP:
		GetObjectsByClass(MakeObjectTypeQuery<CVehicleComponent>(), objects);
		break;
	}

	std::sort(objects.begin(), objects.end(), SortObjectsByName);

	// store current value
	string val;
	pVariable->Get(val);

	CVarEnumList<string>* list = new CVarEnumList<string>;
	list->AddItem("", "");

	for (std::vector<CBaseObject*>::iterator it = objects.begin(); it != objects.end(); ++it)
	{
		string name = (*it)->GetName();
		list->AddItem(name, name);
	}

	CVariableEnum<string>* pEnum = static_cast<CVariableEnum<string>*>(pVariable);
	pEnum->SetEnumList(list);
	//pEnum->Set(val);
}

//////////////////////////////////////////////////////////////////////////////
void CVehicleEditorDialog::DeleteEditorObjects()
{
	CScopedSuspendUndo susp;
	IObjectManager* pObjMan = GetIEditor()->GetObjectManager();

	// notify panels of deletion
	for (TVeedComponent::iterator it = m_panels.begin(); it != m_panels.end(); ++it)
	{
		(*it)->NotifyObjectsDeletion(m_pVehicle);
	}

	// gather objects for deletion
	std::list<CBaseObject*> delObjs;

	for (TPartToTreeMap::iterator it = m_partToTree.begin(); it != m_partToTree.end(); ++it)
	{
		// this function is used for cleanup only and therefore must not delete variables
		if (IVeedObject* pVO = IVeedObject::GetVeedObject(it->first))
		{
			pVO->DeleteVar(false);
		}

		// only mark top-level parts for deletion, they take care of children
		if ((*it).first->GetParent() == m_pVehicle)
		{
			delObjs.push_back(it->first);
		}
	}

	for (std::list<CBaseObject*>::iterator it = delObjs.begin(); it != delObjs.end(); ++it)
	{
		pObjMan->DeleteObject(*it);
	}

	m_partToTree.clear();
	GetIEditor()->SetModifiedFlag();
}

//////////////////////////////////////////////////////////////////////////
bool CVehicleEditorDialog::OpenVehicle(bool silent /*=false*/)
{
	// create prototype for currently selected vehicle
	const CSelectionGroup* group = GetIEditor()->GetObjectManager()->GetSelection();

	if (!group || group->IsEmpty())
	{
		if (!silent)
		{
			CQuestionDialog::SWarning(QObject::tr(""), QObject::tr("No vehicle selected."));
		}

		return false;
	}

	if (group->GetCount() > 1)
	{
		if (!silent)
		{
			CQuestionDialog::SWarning(QObject::tr(""), QObject::tr("Error, multiple objects selected."));
		}

		return false;
	}

	string sFile, sClass;

	CBaseObject* obj = group->GetObject(0);

	if (!obj)
	{
		return false;
	}

	if (!dynamic_cast<const CEntityObject*>(obj))
	{
		if (!silent)
		{
			CryLog("Selected object %s is no vehicle entity.", obj->GetName());
		}

		return false;
	}

	CEntityObject* pEnt = (CEntityObject*)obj;
	CEntityScript* pScript = pEnt->GetScript();

	if (!pScript)
	{
		if (!silent)
		{
			CryWarning(VALIDATOR_MODULE_EDITOR, VALIDATOR_WARNING, "%s: Entity script is NULL!");
		}

		return false;
	}

	sFile = pScript->GetFile();

	if (-1 == sFile.MakeLower().Find("vehiclepool"))
	{
		if (!silent)
		{
			CryWarning(VALIDATOR_MODULE_EDITOR, VALIDATOR_WARNING, "%s doesn't seem to be a valid vehicle (got script: %s)", pEnt->GetName(), sFile);
		}

		return false;
	}

	// create prototype and set entity on it
	CVehiclePrototype* pProt = (CVehiclePrototype*)GetIEditor()->GetObjectManager()->NewObject("VehiclePrototype", 0, pEnt->GetEntityClass());

	if (!pProt)
	{
		if (!silent)
		{
			CryWarning(VALIDATOR_MODULE_EDITOR, VALIDATOR_WARNING, "Spawn of prototype failed, please inform Code!");
		}

		return false;
	}

	DestroyVehiclePrototype();

	pProt->SetVehicleEntity(pEnt);
	SetVehiclePrototype(pProt);
	EnableEditingLinks(true);

	return true;
}

//////////////////////////////////////////////////////////////////////////
void CVehicleEditorDialog::OnModsEdit()
{
	CVehicleModificationDialog dlg;

	IVariable* pMods = GetOrCreateChildVar(m_pVehicle->GetVariable(), "Modifications");
	dlg.SetVariable(pMods);

	if (dlg.DoModal() == IDOK)
	{
		// store updated mods
		ReplaceChildVars(dlg.GetVariable(), pMods);
	}
}

//////////////////////////////////////////////////////////////////////////
void CVehicleEditorDialog::OnPaintsEdit()
{
	if (m_pVehicle)
		m_pTabs->setCurrentWidget(m_paintsPanel);
}
