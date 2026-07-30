// Copyright 2005-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "SmartObjectLibrary.h"

#include "SmartObject.h"
#include "SmartObjectsEditorDialog.h"

#include <Dialogs/CheckOutDialog.h>
#include <GameEngine.h>
#include <Objects/ObjectManager.h>

#include <CrySystem/ConsoleRegistration.h>

#include <QDir>
#include <QFileInfo>

#define CLASS_TEMPLATES_FOLDER "Libs/SmartObjects/ClassTemplates/"


SmartObjectConditions CSOLibrary::m_Conditions;
CSOLibrary::VectorHelperData CSOLibrary::m_vHelpers;
CSOLibrary::VectorEventData CSOLibrary::m_vEvents;
CSOLibrary::VectorStateData CSOLibrary::m_vStates;
CSOLibrary::VectorClassTemplateData CSOLibrary::m_vClassTemplates;
CSOLibrary::VectorClassData CSOLibrary::m_vClasses;
bool CSOLibrary::m_bSaveNeeded      = false;
bool CSOLibrary::m_bLoadNeeded      = true;
int CSOLibrary::m_iNumEditors       = 0;
CSOLibrary* CSOLibrary::m_pInstance = NULL;

// functor used for comparing and ordering data structures by name
template<class T>
struct less_name
{
	bool operator()(const T& _Left, const T& _Right) const
	{
		return _Left.name < _Right.name;
	}
};

// functor used for comparing and ordering data structures by name (case insensitive)
template<class T>
struct less_name_no_case
{
	bool operator()(const T& _Left, const T& _Right) const
	{
		return stricmp(_Left.name, _Right.name) < 0;
	}
};

void ReloadSmartObjects(IConsoleCmdArgs* /* pArgs */)
{
	CSOLibrary::Reload();
}

//////////////////////////////////////////////////////////////////////////
// Called by the editor to notify the listener about the specified event.
void CSOLibrary::OnEditorNotifyEvent(EEditorNotifyEvent event)
{
	switch (event)
	{
	case eNotify_OnBeginGameMode:           // Sent when editor goes to game mode.
	case eNotify_OnBeginSimulationMode:     // Sent when simulation mode is started.
	case eNotify_OnBeginSceneSave:          // Sent when document is about to be saved.
	case eNotify_OnQuit:                    // Sent before editor quits.
	case eNotify_OnBeginNewScene:           // Sent when the document is begin to be cleared.
	case eNotify_OnBeginSceneOpen:          // Sent when document is about to be opened.
	case eNotify_OnClearLevelContents:      // Send when the document is about to close.
		if (m_bSaveNeeded && m_iNumEditors == 0 && Save())
		{
			m_bSaveNeeded = false;
			m_bLoadNeeded = false;
		}
		if (event == eNotify_OnQuit)
		{
			GetIEditor()->UnregisterNotifyListener(this);
			m_pInstance = NULL;
			delete this;
		}
		break;

	case eNotify_OnInit:                    // Sent after editor fully initialized.
		REGISTER_COMMAND("so_reload", ReloadSmartObjects, VF_NULL, "");
		break;
	}
}

void CSOLibrary::Reload()
{
	m_bLoadNeeded = true;
	CSmartObjectsEditorDialog* pView = (CSmartObjectsEditorDialog*) GetIEditor()->FindView("Smart Objects Editor");
	if (pView)
		pView->ReloadEntries(true);
	else
		Load();
	InvalidateSOEntities();
	if (gEnv->pAISystem && !GetIEditor()->IsInGameMode() && !GetIEditor()->GetGameEngine()->GetSimulationMode())
		gEnv->pAISystem->GetSmartObjectManager()->ReloadSmartObjectRules();
}

void CSOLibrary::InvalidateSOEntities()
{
	CObjectClassDesc* pClass = GetIEditor()->GetObjectManager()->FindClass("SmartObject");
	if (!pClass)
		return;

	CBaseObjectsArray objects;
	GetIEditor()->GetObjectManager()->GetObjects(objects);
	CBaseObjectsArray::iterator it, itEnd = objects.end();
	for (it = objects.begin(); it != itEnd; ++it)
	{
		CBaseObject* pBaseObject = *it;
		if (pBaseObject->GetClassDesc() == pClass)
		{
			CSmartObject* pSOEntity = (CSmartObject*) pBaseObject;
			pSOEntity->OnPropertyChange(0);
		}
	}
}

bool CSOLibrary::Load()
{
	if (!m_bLoadNeeded)
		return true;
	m_bLoadNeeded = false;

	if (!m_pInstance)
	{
		m_pInstance = new CSOLibrary;
		GetIEditor()->RegisterNotifyListener(m_pInstance);
	}

	LoadClassTemplates();

	// load the rules from SmartObjects.xml
	if (!LoadFromFile(PathUtil::GetGameFolder() + "/" + SMART_OBJECTS_XML))
	{
		m_bLoadNeeded = true;
		CryWarning(VALIDATOR_MODULE_EDITOR, VALIDATOR_WARNING, "CSOLibrary::Load() failed to load from %s", SMART_OBJECTS_XML);
		return false;
	}

	m_bSaveNeeded = false;
	return true;
}

void CSOLibrary::LoadClassTemplates()
{
	m_vClassTemplates.clear();

	string sLibPath = PathUtil::Make(CLASS_TEMPLATES_FOLDER, "*", "xml");
	ICryPak* pack = gEnv->pCryPak;
	_finddata_t fd;
	intptr_t handle = pack->FindFirst(sLibPath, &fd);

	if (handle < 0)
		return;

	do
	{
		XmlNodeRef root = GetISystem()->LoadXmlFromFile(string(CLASS_TEMPLATES_FOLDER) + fd.name);
		if (!root)
			continue;

		CClassTemplateData* data = AddClassTemplate(PathUtil::GetFileName(fd.name));
		if (!data)
			continue;

		int count = root->getChildCount();
		for (int i = 0; i < count; ++i)
		{
			XmlNodeRef node = root->getChild(i);
			if (node->isTag("object"))
			{
				data->model = node->getAttr("model");
			}
			else if (node->isTag("helper"))
			{
				CClassTemplateData::CTemplateHelper helper;
				helper.name = node->getAttr("name");
				node->getAttr("pos", helper.qt.t);
				node->getAttr("rot", helper.qt.q);
				node->getAttr("radius", helper.radius);
				node->getAttr("projectOnGround", helper.project);
				data->helpers.push_back(helper);
			}
		}
	}
	while (pack->FindNext(handle, &fd) >= 0);

	pack->FindClose(handle);
}

CSOLibrary::CClassTemplateData* CSOLibrary::AddClassTemplate(const char* name)
{
	CClassTemplateData classTemplateData;
	classTemplateData.name = name;
	VectorClassTemplateData::iterator it = std::lower_bound(m_vClassTemplates.begin(), m_vClassTemplates.end(), classTemplateData, less_name_no_case<CClassTemplateData>());

	if (it != m_vClassTemplates.end() && stricmp(it->name, name) == 0)
	{
		return NULL;
	}

	return &*m_vClassTemplates.insert(it, classTemplateData);
}



void CSOLibrary::String2Classes(const string& sClass, SetStrings& classes)
{
	Load();

	int start = 0, end, length = sClass.length();
	string single;

	while (start < length)
	{
		start = sClass.find_first_of("ABCDEFGHIJKLMNOPQRSTUVWXYZ_abcdefghijklmnopqrstuvwxyz", start);
		if (start < 0)
			break;

		end = sClass.find_first_not_of("0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ_abcdefghijklmnopqrstuvwxyz", start);
		if (end == -1)
			end = length;

		single = sClass.substr(start, end - start);
		classes.insert(single);

		start = end + 1;
	}
}



CSOLibrary::VectorHelperData::iterator CSOLibrary::FindHelper(const char* className, const char* helperName)
{
	Load();

	VectorHelperData::iterator it, itEnd = m_vHelpers.end();
	for (it = m_vHelpers.begin(); it != itEnd; ++it)
		if (it->className == className && it->name == helperName)
			return it;
	return itEnd;
}

CSOLibrary::VectorHelperData::iterator CSOLibrary::HelpersLowerBound(const char* className)
{
	Load();

	VectorHelperData::iterator it, itEnd = m_vHelpers.end();
	for (it = m_vHelpers.begin(); it != itEnd; ++it)
		if (it->className >= className)
			return it;
	return itEnd;
}

CSOLibrary::VectorHelperData::iterator CSOLibrary::HelpersUpperBound(const char* className)
{
	Load();

	VectorHelperData::iterator it, itEnd = m_vHelpers.end();
	for (it = m_vHelpers.begin(); it != itEnd; ++it)
		if (it->className > className)
			return it;
	return itEnd;
}

CSOLibrary::VectorEventData::iterator CSOLibrary::FindEvent(const char* name)
{
	Load();

	VectorEventData::iterator it, itEnd = m_vEvents.end();
	for (it = m_vEvents.begin(); it != itEnd; ++it)
		if (it->name == name)
			return it;
	return itEnd;
}

void CSOLibrary::AddEvent(const char* name, const char* description)
{
	Load();

	m_bSaveNeeded = true;
	VectorEventData::iterator it, itEnd = m_vEvents.end();
	for (it = m_vEvents.begin(); it != itEnd; ++it)
		if (it->name > name)
			break;

	CEventData event;
	event.name = name;
	event.description = description;
	m_vEvents.insert(it, event);
}

CSOLibrary::VectorStateData::iterator CSOLibrary::FindState(const char* name)
{
	Load();

	CStateData stateData;
	stateData.name = name;

	VectorStateData::iterator it = std::lower_bound(m_vStates.begin(), m_vStates.end(), stateData, less_name<CStateData>());
	if (it != m_vStates.end() && it->name == name)
		return it;
	else
		return m_vStates.end();
}

void CSOLibrary::AddState(const char* name, const char* description, const char* location)
{
	Load();

	m_bSaveNeeded = true;
	CStateData stateData = { name, description, location };
	VectorStateData::iterator it = std::lower_bound(m_vStates.begin(), m_vStates.end(), stateData, less_name<CStateData>());
	if (it != m_vStates.end() && it->name == name)
	{
		it->description = description;
		it->location = location;
	}
	else
		m_vStates.insert(it, stateData);
}

CSOLibrary::VectorClassData::iterator CSOLibrary::FindClass(const char* name)
{
	Load();

	CClassData classData;
	classData.name = name;

	VectorClassData::iterator it = std::lower_bound(m_vClasses.begin(), m_vClasses.end(), classData, less_name<CClassData>());
	if (it != m_vClasses.end() && it->name == name)
		return it;
	else
		return m_vClasses.end();
}

void CSOLibrary::AddClass(const char* name, const char* description, const char* location, const char* templateName)
{
	Load();

	m_bSaveNeeded = true;
	CClassTemplateData const* pTemplate = FindClassTemplate(templateName);
	CClassData classData = { name, description, location, templateName, pTemplate };
	VectorClassData::iterator it = std::lower_bound(m_vClasses.begin(), m_vClasses.end(), classData, less_name<CClassData>());
	if (it != m_vClasses.end() && it->name == name)
	{
		it->description = description;
		it->location = location;
		it->templateName = templateName;
		it->pClassTemplateData = pTemplate;
	}
	else
		m_vClasses.insert(it, classData);
}

CSOLibrary::CClassTemplateData const* CSOLibrary::FindClassTemplate(const char* name)
{
	if (!name || !*name)
		return NULL;

	Load();

	CClassTemplateData classTemplateData;
	classTemplateData.name = name;

	VectorClassTemplateData::iterator it = std::lower_bound(m_vClassTemplates.begin(), m_vClassTemplates.end(), classTemplateData, less_name_no_case<CClassTemplateData>());
	if (it != m_vClassTemplates.end() && stricmp(it->name, name) == 0)
	{
		it->name = name;
		return &*it;
	}
	else
		return NULL;
}



CSOLibrary::~CSOLibrary()
{
	m_Conditions.clear();
	m_vHelpers.clear();
	m_vEvents.clear();
	m_vStates.clear();
	m_vClassTemplates.clear();
	m_vClasses.clear();
}

bool CSOLibrary::StartEditing()
{
	Load();

	const string savePath = PathUtil::Make(PathUtil::GetGameFolder(), SMART_OBJECTS_XML);
	QDir().mkpath(QFileInfo(QString::fromLocal8Bit(savePath.c_str())).absolutePath());
	if (!PrepareFileForWriting(savePath.c_str()))
		return false;
	m_bSaveNeeded = true;
	return true;
}

bool CSOLibrary::Save()
{
	const string savePath = PathUtil::Make(PathUtil::GetGameFolder(), SMART_OBJECTS_XML);
	QDir().mkpath(QFileInfo(QString::fromLocal8Bit(savePath.c_str())).absolutePath());
	if (!PrepareFileForWriting(savePath.c_str()))
		return false;

	// save to SmartObjects.xml
	if (!SaveToFile(savePath))
	{
		CryWarning(VALIDATOR_MODULE_EDITOR, VALIDATOR_WARNING, "CSOLibrary::Save() failed to save in %s", SMART_OBJECTS_XML);
		return false;
	}
	CryLog("CSOLibrary::Save() saved in %s", SMART_OBJECTS_XML);
	return true;
}

struct less_ptr
{
	bool operator()(const SmartObjectCondition* _Left, const SmartObjectCondition* _Right) const
	{
		return *_Left < *_Right;
	}
};

bool CSOLibrary::SaveToFile(const char* sFileName)
{
	typedef std::vector<const SmartObjectCondition*> RulesList;
	RulesList sorted;

	SmartObjectConditions::iterator itUnsorted, itUnsortedEnd = m_Conditions.end();
	for (itUnsorted = m_Conditions.begin(); itUnsorted != itUnsortedEnd; ++itUnsorted)
	{
		SmartObjectCondition* pCondition = &*itUnsorted;
		sorted.push_back(pCondition);
	}
	std::sort(sorted.begin(), sorted.end(), less_ptr());

	XmlNodeRef root(GetISystem()->CreateXmlNode("SmartObjectsLibrary"));
	RulesList::iterator itRules = sorted.begin();
	for (int i = 0; i < sorted.size(); ++i)
	{
		XmlNodeRef node(root->createNode("SmartObject"));
		const SmartObjectCondition& rule = **itRules;
		++itRules;

		node->setAttr("iTemplateId", rule.iTemplateId);

		node->setAttr("sName", rule.sName);
		node->setAttr("sFolder", rule.sFolder);
		node->setAttr("sDescription", rule.sDescription);
		//node->setAttr( "iOrder",				rule.iOrder );

		node->setAttr("sUserClass", rule.sUserClass);
		node->setAttr("sUserState", rule.sUserState);
		node->setAttr("sUserHelper", rule.sUserHelper);

		node->setAttr("sObjectClass", rule.sObjectClass);
		node->setAttr("sObjectState", rule.sObjectState);
		node->setAttr("sObjectHelper", rule.sObjectHelper);

		node->setAttr("iMaxAlertness", rule.iMaxAlertness);
		node->setAttr("bEnabled", rule.bEnabled);
		node->setAttr("sEvent", rule.sEvent);

		node->setAttr("iRuleType", rule.iRuleType);
		node->setAttr("sEntranceHelper", rule.sEntranceHelper);
		node->setAttr("sExitHelper", rule.sExitHelper);

		node->setAttr("fMinDelay", rule.fMinDelay);
		node->setAttr("fMaxDelay", rule.fMaxDelay);
		node->setAttr("fMemory", rule.fMemory);

		node->setAttr("fDistanceFrom", rule.fDistanceFrom);
		node->setAttr("fDistanceLimit", rule.fDistanceTo);
		node->setAttr("fOrientationLimit", rule.fOrientationLimit);
		node->setAttr("bHorizLimitOnly", rule.bHorizLimitOnly);
		node->setAttr("fOrientToTargetLimit", rule.fOrientationToTargetLimit);

		node->setAttr("fProximityFactor", rule.fProximityFactor);
		node->setAttr("fOrientationFactor", rule.fOrientationFactor);
		node->setAttr("fRandomnessFactor", rule.fRandomnessFactor);
		node->setAttr("fVisibilityFactor", rule.fVisibilityFactor);

		node->setAttr("fLookAtOnPerc", rule.fLookAtOnPerc);
		node->setAttr("sObjectPreActionState", rule.sObjectPreActionState);
		node->setAttr("sUserPreActionState", rule.sUserPreActionState);
		node->setAttr("sAction", rule.sAction);
		node->setAttr("eActionType", rule.eActionType);
		node->setAttr("sObjectPostActionState", rule.sObjectPostActionState);
		node->setAttr("sUserPostActionState", rule.sUserPostActionState);

		node->setAttr("fApproachSpeed", rule.fApproachSpeed);
		node->setAttr("iApproachStance", rule.iApproachStance);
		node->setAttr("sAnimationHelper", rule.sAnimationHelper);
		node->setAttr("sApproachHelper", rule.sApproachHelper);
		node->setAttr("fStartWidth", rule.fStartWidth);
		node->setAttr("fStartDirectionTolerance", rule.fDirectionTolerance);
		node->setAttr("fStartArcAngle", rule.fStartArcAngle);

		root->addChild(node);
	}

	VectorClassData::iterator itClasses, itClassesEnd = m_vClasses.end();
	for (itClasses = m_vClasses.begin(); itClasses != itClassesEnd; ++itClasses)
	{
		XmlNodeRef node(root->createNode("Class"));
		const CClassData& classData = *itClasses;

		node->setAttr("name", classData.name);
		node->setAttr("description", classData.description);
		node->setAttr("location", classData.location);
		node->setAttr("template", classData.templateName);

		root->addChild(node);
	}

	VectorStateData::iterator itStates, itStatesEnd = m_vStates.end();
	for (itStates = m_vStates.begin(); itStates != itStatesEnd; ++itStates)
	{
		XmlNodeRef node(root->createNode("State"));
		const CStateData& stateData = *itStates;

		node->setAttr("name", stateData.name);
		node->setAttr("description", stateData.description);
		node->setAttr("location", stateData.location);

		root->addChild(node);
	}

	VectorHelperData::const_iterator itHelpers, itHelpersEnd = m_vHelpers.end();
	for (itHelpers = m_vHelpers.begin(); itHelpers != itHelpersEnd; ++itHelpers)
	{
		XmlNodeRef node(root->createNode("Helper"));
		const CHelperData& helper = *itHelpers;

		node->setAttr("className", helper.className);
		node->setAttr("name", helper.name);
		node->setAttr("pos", helper.qt.t);
		node->setAttr("rot", helper.qt.q);
		node->setAttr("description", helper.description);

		root->addChild(node);
	}

	VectorEventData::iterator it, itEnd = m_vEvents.end();
	for (it = m_vEvents.begin(); it != itEnd; ++it)
	{
		XmlNodeRef node(root->createNode("Event"));
		const CEventData& event = *it;

		node->setAttr("name", event.name);
		node->setAttr("description", event.description);

		root->addChild(node);
	}

	bool bSucceed = root->saveToFile(sFileName);
	if (bSucceed && gEnv->pAISystem)
		gEnv->pAISystem->GetSmartObjectManager()->ReloadSmartObjectRules();
	return bSucceed;
}

void CSOLibrary::AddAllStates(const string& sStates)
{
	if (!sStates.empty())
	{
		SetStrings setStates;
		String2Classes(sStates, setStates);
		SetStrings::const_iterator it, itEnd = setStates.end();
		for (it = setStates.begin(); it != itEnd; ++it)
			AddState(*it, "", "");
	}
}



bool CSOLibrary::LoadFromFile(const char* sFileName)
{
	XmlNodeRef root = GetISystem()->LoadXmlFromFile(sFileName);
	if (!root)
		return false;

	m_Conditions.clear();
	m_vHelpers.clear();
	m_vEvents.clear();
	m_vStates.clear();
	m_vClasses.clear();

	CHelperData helper;
	SmartObjectCondition rule;
	int count = root->getChildCount();
	for (int i = 0; i < count; ++i)
	{
		XmlNodeRef node = root->getChild(i);
		if (node->isTag("SmartObject"))
		{
			rule.iTemplateId = 0;
			node->getAttr("iTemplateId", rule.iTemplateId);

			rule.sName = node->getAttr("sName");
			rule.sDescription = node->getAttr("sDescription");
			rule.sFolder = node->getAttr("sFolder");
			rule.sEvent = node->getAttr("sEvent");

			node->getAttr("iMaxAlertness", rule.iMaxAlertness);
			node->getAttr("bEnabled", rule.bEnabled);

			rule.iRuleType = 0;
			node->getAttr("iRuleType", rule.iRuleType);

			// this was here to convert older data formats - not needed anymore.
			//float fPassRadius = 0.0f; // default value if not found in XML
			//node->getAttr( "fPassRadius", fPassRadius );
			//if ( fPassRadius > 0 )
			//	rule.iRuleType = 1;

			rule.sEntranceHelper = node->getAttr("sEntranceHelper");
			rule.sExitHelper = node->getAttr("sExitHelper");

			rule.sUserClass = node->getAttr("sUserClass");
			if (!rule.sUserClass.empty())
				AddClass(rule.sUserClass, "", "", "");
			rule.sUserState = node->getAttr("sUserState");
			AddAllStates(rule.sUserState);
			rule.sUserHelper = node->getAttr("sUserHelper");

			rule.sObjectClass = node->getAttr("sObjectClass");
			if (!rule.sObjectClass.empty())
				AddClass(rule.sObjectClass, "", "", "");
			rule.sObjectState = node->getAttr("sObjectState");
			AddAllStates(rule.sObjectState);
			rule.sObjectHelper = node->getAttr("sObjectHelper");

			node->getAttr("fMinDelay", rule.fMinDelay);
			node->getAttr("fMaxDelay", rule.fMaxDelay);
			node->getAttr("fMemory", rule.fMemory);

			rule.fDistanceFrom = 0.0f; // default value if not found in XML
			node->getAttr("fDistanceFrom", rule.fDistanceFrom);
			node->getAttr("fDistanceLimit", rule.fDistanceTo);
			node->getAttr("fOrientationLimit", rule.fOrientationLimit);
			rule.bHorizLimitOnly = false;
			node->getAttr("bHorizLimitOnly", rule.bHorizLimitOnly);
			rule.fOrientationToTargetLimit = 360.0f; // default value if not found in XML
			node->getAttr("fOrientToTargetLimit", rule.fOrientationToTargetLimit);

			node->getAttr("fProximityFactor", rule.fProximityFactor);
			node->getAttr("fOrientationFactor", rule.fOrientationFactor);
			node->getAttr("fVisibilityFactor", rule.fVisibilityFactor);
			node->getAttr("fRandomnessFactor", rule.fRandomnessFactor);

			node->getAttr("fLookAtOnPerc", rule.fLookAtOnPerc);
			rule.sUserPreActionState = node->getAttr("sUserPreActionState");
			AddAllStates(rule.sUserPreActionState);
			rule.sObjectPreActionState = node->getAttr("sObjectPreActionState");
			AddAllStates(rule.sObjectPreActionState);

			rule.sAction = node->getAttr("sAction");
			int iActionType;
			if (node->getAttr("eActionType", iActionType))
			{
				rule.eActionType = (EActionType) iActionType;
			}
			else
			{
				rule.eActionType = eAT_None;

				bool bSignal = !rule.sAction.empty() && rule.sAction[0] == '%';
				bool bAnimationSignal = !rule.sAction.empty() && rule.sAction[0] == '$';
				bool bAnimationAction = !rule.sAction.empty() && rule.sAction[0] == '@';
				bool bAction = !rule.sAction.empty() && !bSignal && !bAnimationSignal && !bAnimationAction;

				bool bHighPriority = rule.iMaxAlertness >= 100;
				node->getAttr("bHighPriority", bHighPriority);

				if (bHighPriority && bAction)
					rule.eActionType = eAT_PriorityAction;
				else if (bAction)
					rule.eActionType = eAT_Action;
				else if (bSignal)
					rule.eActionType = eAT_AISignal;
				else if (bAnimationSignal)
					rule.eActionType = eAT_AnimationSignal;
				else if (bAnimationAction)
					rule.eActionType = eAT_AnimationAction;

				if (bSignal || bAnimationSignal || bAnimationAction)
					rule.sAction.erase(0, 1);
			}
			rule.iMaxAlertness %= 100;

			rule.sUserPostActionState = node->getAttr("sUserPostActionState");
			AddAllStates(rule.sUserPostActionState);
			rule.sObjectPostActionState = node->getAttr("sObjectPostActionState");
			AddAllStates(rule.sObjectPostActionState);

			rule.fApproachSpeed = 1.0f; // default value if not found in XML
			node->getAttr("fApproachSpeed", rule.fApproachSpeed);
			rule.iApproachStance = 4; // default value if not found in XML
			node->getAttr("iApproachStance", rule.iApproachStance);
			rule.sAnimationHelper = ""; // default value if not found in XML
			rule.sAnimationHelper = node->getAttr("sAnimationHelper");
			rule.sApproachHelper = ""; // default value if not found in XML
			rule.sApproachHelper = node->getAttr("sApproachHelper");
			rule.fStartWidth = 0.0f; // default value if not found in XML
			node->getAttr("fStartWidth", rule.fStartWidth);
			rule.fDirectionTolerance = 0.0f; // default value if not found in XML
			node->getAttr("fStartDirectionTolerance", rule.fDirectionTolerance);
			rule.fStartArcAngle = 0.0f; // default value if not found in XML
			node->getAttr("fStartArcAngle", rule.fStartArcAngle);

			if (!node->getAttr("iOrder", rule.iOrder))
				rule.iOrder = i;

			m_Conditions.push_back(rule);
		}
		else if (node->isTag("Helper"))
		{
			helper.className = node->getAttr("className");
			helper.name = node->getAttr("name");
			Vec3 pos;
			node->getAttr("pos", pos);
			Quat rot;
			node->getAttr("rot", rot);
			helper.qt = QuatT(rot, pos);
			helper.description = node->getAttr("description");

			VectorHelperData::iterator it = HelpersUpperBound(helper.className);
			m_vHelpers.insert(it, helper);
		}
		else if (node->isTag("Event"))
		{
			CEventData event;
			event.name = node->getAttr("name");
			event.description = node->getAttr("description");

			VectorEventData::iterator it = std::upper_bound(m_vEvents.begin(), m_vEvents.end(), event, less_name<CEventData>());
			m_vEvents.insert(it, event);
		}
		else if (node->isTag("State"))
		{
			string name = node->getAttr("name");
			string description = node->getAttr("description");
			string location = node->getAttr("location");
			AddState(name, description, location);
		}
		else if (node->isTag("Class"))
		{
			string name = node->getAttr("name");
			string description = node->getAttr("description");
			string location = node->getAttr("location");
			string templateName = node->getAttr("template");
			AddClass(name, description, location, templateName);
		}
	}

	return true;
}


