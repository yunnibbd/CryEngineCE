// Copyright 2005-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "SmartObjectsEditorDialog.h"

#include "ItemDescriptionDlg.h"
#include "SmartObjectClassDialog.h"
#include "SmartObjectEditorBridge.h"
#include "SmartObjectEventDialog.h"
#include "SmartObjectHelperDialog.h"
#include "SmartObjectStateDialog.h"
#include "SmartObjectTemplateDialog.h"

#include <AI/AIManager.h>
#include <Controls/QuestionDialog.h>
#include <QT/Widgets/QVarBlockPropertyTree.h>

#include <CryAISystem/IAgent.h>

#include <QAbstractItemView>
#include <QDialog>
#include <QDialogButtonBox>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QItemSelectionModel>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSettings>
#include <QSignalBlocker>
#include <QSplitter>
#include <QTableWidget>
#include <QTextEdit>
#include <QTimer>
#include <QTreeWidget>
#include <QTreeWidgetItemIterator>
#include <QVBoxLayout>

#include <algorithm>
#include <climits>
#include <vector>

//////////////////////////////////////////////////////////////////////////
// Smart Objects UI structures.
//////////////////////////////////////////////////////////////////////////

/** User Interface definition of Smart Objects
 */
namespace
{
string TrimSmartObjectClass(const string& value)
{
	const size_t first = value.find_first_not_of(" :");
	if (first == string::npos)
		return string();

	const size_t last = value.find_last_not_of(" :");
	return value.substr(first, last - first + 1);
}

string StripSmartObjectHelperClass(const string& value)
{
	const size_t separator = value.rfind(':');
	return separator == string::npos ? value : value.substr(separator + 1);
}

string NormalizeSmartObjectFolder(const string& value)
{
	string normalized;
	size_t token = value.find_first_not_of("/\\");
	while (token != string::npos)
	{
		const size_t end = value.find_first_of("/\\", token);
		normalized += '/';
		normalized.append(value, token, end == string::npos ? string::npos : end - token);
		token = end == string::npos ? string::npos : value.find_first_not_of("/\\", end);
	}
	return normalized;
}
}

class CSmartObjectsUIDefinition
{
public:
	CVariable<string>  sName;
	CVariable<string>  sFolder;
	CVariable<string>  sDescription;
	CVariable<bool>    bEnabled;
	CVariable<string>  sTemplate;

	CVariable<bool>    bNavigationRule;
	CVariable<string>  sEvent;
	CVariable<string>  sChainedUserEvent;
	CVariable<string>  sChainedObjectEvent;

	CVariableArray     objectTable;
	CVariableArray     userTable;
	CVariableArray     navigationTable;
	CVariableArray     limitsTable;
	CVariableArray     delayTable;
	CVariableArray     multipliersTable;
	CVariableArray     actionTable;

	//////////////////////////////////////////////////////////////////////////
	// Object variables
	CVariable<string> objectClass;
	CVariable<string> objectState;
	CVariable<string> objectHelper;

	//////////////////////////////////////////////////////////////////////////
	// User variables
	CVariable<string> userClass;
	CVariable<string> userState;
	CVariable<string> userHelper;
	CVariable<int>     iMaxAlertness;

	//////////////////////////////////////////////////////////////////////////
	// Navigation variables
	CVariable<string> entranceHelper;
	CVariable<string> exitHelper;

	//////////////////////////////////////////////////////////////////////////
	// Limits variables
	CVariable<float> limitsDistanceFrom;
	CVariable<float> limitsDistanceTo;
	CVariable<float> limitsOrientation;
	CVariable<bool>  horizLimitOnly;
	CVariable<float> limitsOrientationToTarget;

	//////////////////////////////////////////////////////////////////////////
	// Delay variables
	CVariable<float> delayMinimum;
	CVariable<float> delayMaximum;
	CVariable<float> delayMemory;

	//////////////////////////////////////////////////////////////////////////
	// Multipliers variables
	CVariable<float> multipliersProximity;
	CVariable<float> multipliersOrientation;
	CVariable<float> multipliersVisibility;
	CVariable<float> multipliersRandomness;

	//////////////////////////////////////////////////////////////////////////
	// Action variables
	CVariable<float>  fLookAtOnPerc;
	CVariable<string> userPreActionState;
	CVariable<string> objectPreActionState;
	CVariableEnum<int> actionType;
	CVariable<string> actionName;
	CVariable<string> userPostActionState;
	CVariable<string> objectPostActionState;

	//////////////////////////////////////////////////////////////////////////
	// Exact positioning
	CVariableEnum<int> approachSpeed;
	CVariableEnum<int> approachStance;
	CVariable<string>  animationHelper;
	CVariable<string>  approachHelper;
	CVariable<float>   fStartWidth;
	CVariable<float>   fStartDirectionTolerance;
	CVariable<float>   fStartArcAngle;

	//	CVarEnumList<int> enumType;
	//	CVarEnumList<int> enumBlendType;

	CVarBlockPtr             m_vars;
	IVariable::OnSetCallback m_onSetCallback;

	CVarBlock* CreateVars()
	{
		m_vars = new CVarBlock;

		/*
		    //////////////////////////////////////////////////////////////////////////
		    // Init enums.
		    //////////////////////////////////////////////////////////////////////////
		    enumBlendType.AddRef(); // We not using pointer.
		    enumBlendType.AddItem( "AlphaBlend",ParticleBlendType_AlphaBased );
		    enumBlendType.AddItem( "ColorBased",ParticleBlendType_ColorBased );
		    enumBlendType.AddItem( "Additive",ParticleBlendType_Additive );
		    enumBlendType.AddItem( "None",ParticleBlendType_None );

		    enumType.AddRef(); // We not using pointer.
		    enumType.AddItem( "Billboard",PART_FLAG_BILLBOARD );
		    enumType.AddItem( "Horizontal",PART_FLAG_HORIZONTAL );
		    enumType.AddItem( "Underwater",PART_FLAG_UNDERWATER );
		    enumType.AddItem( "Align To Direction",PART_FLAG_ALIGN_TO_DIR );
		    enumType.AddItem( "Line",PART_FLAG_LINEPARTICLE );
		 */

		AddVariable(m_vars, sName, "Name", IVariable::DT_SIMPLE, "The name for this smart object rule");
		AddVariable(m_vars, sDescription, "Description", IVariable::DT_SIMPLE, "A description for this smart object rule");
		AddVariable(m_vars, sFolder, "Location", IVariable::DT_SIMPLE, "The path to folder where this smart object rule is located");
		AddVariable(m_vars, bEnabled, "Enabled", IVariable::DT_SIMPLE, "Is this smart object rule active?");
		AddVariable(m_vars, sTemplate, "Template", IVariable::DT_SOTEMPLATE, "Template used on this smart object rule");

		AddVariable(m_vars, bNavigationRule, "Navigation Rule", IVariable::DT_SIMPLE, "Is this a navigation smart object rule?");
		AddVariable(m_vars, sEvent, "Event", IVariable::DT_SOEVENT, "Event on which this rule is triggered");
		AddVariable(m_vars, sChainedUserEvent, "Chained User Event", IVariable::DT_SOEVENT, "Event chained with the user");
		AddVariable(m_vars, sChainedObjectEvent, "Chained Object Event", IVariable::DT_SOEVENT, "Event chained with the object");
		//		AddVariable( m_vars, bRelativeToTarget, "Relative to Target" );

		// setup the limits
		iMaxAlertness.SetLimits(0.0f, 2.0f);

		//passRadius.SetLimits( 0.0f, 1000.0f );

		limitsDistanceFrom.SetLimits(0.0f, 1000.0f);
		limitsDistanceTo.SetLimits(0.0f, 1000.0f);
		limitsOrientation.SetLimits(-360.0f, 360.0f);
		limitsOrientationToTarget.SetLimits(-360.0f, 360.0f);

		delayMinimum.SetLimits(0.0f, 1000.0f);
		delayMaximum.SetLimits(0.0f, 1000.0f);
		delayMemory.SetLimits(0.0f, 1000.0f);

		multipliersRandomness.SetLimits(0.0f, 100.0f);
		fLookAtOnPerc.SetLimits(0.0f, 100.0f);

		fStartWidth.SetLimits(0.0f, 10.0f);
		fStartDirectionTolerance.SetLimits(0.0f, 180.0f);
		fStartArcAngle.SetLimits(-360.0f, 360.0f);

		// setup the enumeration lists
		actionType.AddEnumItem("None", 0);                 // eAT_None
		actionType.AddEnumItem("AI Action", 1);            // eAT_Action
		actionType.AddEnumItem("High Priority Action", 2); // eAT_PriorityAction
		//		actionType.AddEnumItem( "Go To Object", 3 );			// eAT_Approach
		//		actionType.AddEnumItem( "High Priority Go To", 4 );		// eAT_PriorityApproach
		//		actionType.AddEnumItem( "Go To + Action", 5 );			// eAT_ApproachAction
		//		actionType.AddEnumItem( "H.P. Go To + Action", 6 );		// eAT_PriorityApproachAction
		actionType.AddEnumItem("AI Signal", 7);              // eAT_AISignal
		actionType.AddEnumItem("One Shot Animation", 8);     // eAT_AnimationSignal
		actionType.AddEnumItem("Looping Animation", 9);      // eAT_AnimationAction
		actionType.AddEnumItem("HP One Shot Animation", 10); // eAT_PriorityAnimationSignal
		actionType.AddEnumItem("HP Looping Animation", 11);  // eAT_PriorityAnimationAction

		approachSpeed.AddEnumItem("<ignore>", -1);
		approachSpeed.AddEnumItem("Normal/Walk", 0);
		approachSpeed.AddEnumItem("Fast/Run", 1);
		approachSpeed.AddEnumItem("Very Fast/Sprint", 2);

		approachStance.AddEnumItem("<ignore>", -1);
		approachStance.AddEnumItem("Combat", STANCE_STAND);
		approachStance.AddEnumItem("Crouch", STANCE_CROUCH);
		approachStance.AddEnumItem("Prone", STANCE_PRONE);
		approachStance.AddEnumItem("Relaxed", STANCE_RELAXED);
		approachStance.AddEnumItem("Stealth", STANCE_STEALTH);
		approachStance.AddEnumItem("Alerted", STANCE_ALERTED);
		approachStance.AddEnumItem("LowCover", STANCE_LOW_COVER);
		approachStance.AddEnumItem("HighCover", STANCE_HIGH_COVER);

		//////////////////////////////////////////////////////////////////////////
		// Init tables.
		//////////////////////////////////////////////////////////////////////////

		objectTable.DeleteAllVariables();
		userTable.DeleteAllVariables();
		navigationTable.DeleteAllVariables();
		limitsTable.DeleteAllVariables();
		delayTable.DeleteAllVariables();
		multipliersTable.DeleteAllVariables();
		actionTable.DeleteAllVariables();

		AddVariable(m_vars, userTable, "User", IVariable::DT_SIMPLE, "Define the smart object user");
		AddVariable(m_vars, objectTable, "Object", IVariable::DT_SIMPLE, "Define the smart object to be used\nIf empty the user will use himself");
		AddVariable(m_vars, navigationTable, "Navigation", IVariable::DT_SIMPLE, "An AI navigation link will be created between these two helpers");
		AddVariable(m_vars, limitsTable, "Limits", IVariable::DT_SIMPLE, "Only objects within this range will be considered");
		AddVariable(m_vars, delayTable, "Delay", IVariable::DT_SIMPLE, "");
		AddVariable(m_vars, multipliersTable, "Multipliers", IVariable::DT_SIMPLE, "");
		AddVariable(m_vars, actionTable, "Action", IVariable::DT_SIMPLE, "");

		userTable.SetFlags(IVariable::UI_BOLD);
		objectTable.SetFlags(IVariable::UI_BOLD);
		navigationTable.SetFlags(IVariable::UI_BOLD);
		limitsTable.SetFlags(IVariable::UI_BOLD);
		delayTable.SetFlags(IVariable::UI_BOLD);
		multipliersTable.SetFlags(IVariable::UI_BOLD);
		actionTable.SetFlags(IVariable::UI_BOLD);

		AddVariable(userTable, userClass, "Class", IVariable::DT_SOCLASS, "Only users of this class will be considered");
		AddVariable(userTable, userState, "State Pattern", IVariable::DT_SOSTATEPATTERN, "Only users which state matches this pattern will be considered");
		AddVariable(userTable, userHelper, "Helper", IVariable::DT_SOHELPER, "User's helper point used in calculations");
		AddVariable(userTable, iMaxAlertness, "Max. Alertness", IVariable::DT_SIMPLE, "Consider only users which alertness state is not higher");

		AddVariable(objectTable, objectClass, "Class", IVariable::DT_SOCLASS, "Only objects of this class will be considered");
		AddVariable(objectTable, objectState, "State Pattern", IVariable::DT_SOSTATEPATTERN, "Only objects which state matches this pattern will be considered");
		AddVariable(objectTable, objectHelper, "Helper", IVariable::DT_SOHELPER, "Object's helper point used in calculations");

		//		AddVariable( navigationTable, passRadius, "Pass Radius", IVariable::DT_SIMPLE, "Defines a navigational smart object if higher than zero" );
		AddVariable(navigationTable, entranceHelper, "Entrance", IVariable::DT_SONAVHELPER, "Entrance point of navigational smart object");
		AddVariable(navigationTable, exitHelper, "Exit", IVariable::DT_SONAVHELPER, "Exit point of navigational smart object");

		AddVariable(limitsTable, limitsDistanceFrom, "Distance from", IVariable::DT_SIMPLE, "Range at which objects could be used");
		AddVariable(limitsTable, limitsDistanceTo, "Distance to", IVariable::DT_SIMPLE, "Range at which objects could be used");
		AddVariable(limitsTable, limitsOrientation, "Orientation", IVariable::DT_SIMPLE, "Orientation limit at which objects could be used");
		AddVariable(limitsTable, horizLimitOnly, "Horizontal Limit Only", IVariable::DT_SIMPLE, "When checked, the limit only applies to horizontal orientation (vertical orientation is excluded)");
		AddVariable(limitsTable, limitsOrientationToTarget, "Orient. to Target", IVariable::DT_SIMPLE, "Object's orientation limit towards the user's attention target");

		AddVariable(delayTable, delayMinimum, "Minimum", IVariable::DT_SIMPLE, "Shortest time needed for interaction to happen");
		AddVariable(delayTable, delayMaximum, "Maximum", IVariable::DT_SIMPLE, "Longest time needed for interaction to happen");
		AddVariable(delayTable, delayMemory, "Memory", IVariable::DT_SIMPLE, "Time needed to forget");

		AddVariable(multipliersTable, multipliersProximity, "Proximity", IVariable::DT_SIMPLE, "How important is the proximity");
		AddVariable(multipliersTable, multipliersOrientation, "Orientation", IVariable::DT_SIMPLE, "How important is the orientation of the user towards the object");
		AddVariable(multipliersTable, multipliersVisibility, "Visibility", IVariable::DT_SIMPLE, "How important is the visibility between user and object");
		AddVariable(multipliersTable, multipliersRandomness, "Randomness", IVariable::DT_PERCENT, "How much randomness will be added");

		AddVariable(actionTable, fLookAtOnPerc, "LookAt On %", IVariable::DT_PERCENT, "Look at the object before using it (only when the user is an AI agent)");
		AddVariable(actionTable, userPreActionState, "User: Pre-Action State", IVariable::DT_SOSTATES, "How user's states will change before executing the action");
		AddVariable(actionTable, objectPreActionState, "Object: Pre-Action State", IVariable::DT_SOSTATES, "How object's states will change before executing the action");
		AddVariable(actionTable, actionType, "Action Type", IVariable::DT_SIMPLE, "What type of action to execute");
		AddVariable(actionTable, actionName, "Action Name", IVariable::DT_SOACTION, "The action to be executed on interaction");
		AddVariable(actionTable, userPostActionState, "User: Post-Action State", IVariable::DT_SOSTATES, "How user's states will change after executing the action");
		AddVariable(actionTable, objectPostActionState, "Object: Post-Action State", IVariable::DT_SOSTATES, "How object's states will change after executing the action");

		AddVariable(actionTable, approachSpeed, "Speed", IVariable::DT_SIMPLE, "Movement speed while approaching the helper point");
		AddVariable(actionTable, approachStance, "Stance", IVariable::DT_SIMPLE, "Body stance while approaching the helper point");
		AddVariable(objectTable, animationHelper, "Animation Helper", IVariable::DT_SOANIMHELPER, "Object's helper point at which the animation will be played");
		AddVariable(objectTable, approachHelper, "Approach Helper", IVariable::DT_SOHELPER, "Object's helper point to approach before the animation play (if empty Animation Helper is used)");
		AddVariable(actionTable, fStartWidth, "Start Line Width", IVariable::DT_SIMPLE, "Width of the starting line for playing animation");
		AddVariable(actionTable, fStartArcAngle, "Arc Angle", IVariable::DT_SIMPLE, "Arc angle if the start line need to be bended");
		AddVariable(actionTable, fStartDirectionTolerance, "Direction Tolerance", IVariable::DT_SIMPLE, "Start direction tolerance for playing animation");

		return m_vars;
	}

	//////////////////////////////////////////////////////////////////////////
	// returns true if folder was edited
	bool GetConditionFromUI(SmartObjectCondition& condition) const
	{
		string temp;
		bool result = false;

		condition.sName = static_cast<const string&>(sName);
		condition.sDescription = static_cast<const string&>(sDescription);

		const string newLocation = NormalizeSmartObjectFolder(static_cast<const string&>(sFolder));
		if (newLocation != condition.sFolder.c_str())
		{
			result = true;
			condition.sFolder = newLocation;
		}

		condition.bEnabled = bEnabled;
		condition.iRuleType = bNavigationRule ? 1 : 0;
		condition.sEvent = static_cast<const string&>(sEvent);
		condition.sChainedUserEvent = static_cast<const string&>(sChainedUserEvent);
		condition.sChainedObjectEvent = static_cast<const string&>(sChainedObjectEvent);

		userClass.Get(temp);
		condition.sUserClass = TrimSmartObjectClass(temp);
		userState.Get(temp);
		condition.sUserState = temp;
		userHelper.Get(temp);
		condition.sUserHelper = StripSmartObjectHelperClass(temp);
		condition.iMaxAlertness = iMaxAlertness;

		objectClass.Get(temp);
		condition.sObjectClass = TrimSmartObjectClass(temp);
		objectState.Get(temp);
		condition.sObjectState = temp;
		objectHelper.Get(temp);
		condition.sObjectHelper = StripSmartObjectHelperClass(temp);

		entranceHelper.Get(temp);
		condition.sEntranceHelper = StripSmartObjectHelperClass(temp);
		exitHelper.Get(temp);
		condition.sExitHelper = StripSmartObjectHelperClass(temp);

		condition.fDistanceFrom = limitsDistanceFrom;
		condition.fDistanceTo = limitsDistanceTo;
		condition.fOrientationLimit = limitsOrientation;
		condition.bHorizLimitOnly = horizLimitOnly;
		condition.fOrientationToTargetLimit = limitsOrientationToTarget;

		condition.fMinDelay = delayMinimum;
		condition.fMaxDelay = delayMaximum;
		condition.fMemory = delayMemory;

		condition.fProximityFactor = multipliersProximity;
		condition.fOrientationFactor = multipliersOrientation;
		condition.fVisibilityFactor = multipliersVisibility;
		condition.fRandomnessFactor = multipliersRandomness;

		condition.fLookAtOnPerc = fLookAtOnPerc;
		objectPreActionState.Get(temp);
		condition.sObjectPreActionState = temp;
		userPreActionState.Get(temp);
		condition.sUserPreActionState = temp;
		condition.eActionType = (EActionType) (int) actionType;
		actionName.Get(temp);
		condition.sAction = temp;
		objectPostActionState.Get(temp);
		condition.sObjectPostActionState = temp;
		userPostActionState.Get(temp);
		condition.sUserPostActionState = temp;

		condition.fApproachSpeed = approachSpeed;
		condition.iApproachStance = approachStance;
		animationHelper.Get(temp);
		condition.sAnimationHelper = StripSmartObjectHelperClass(temp);
		approachHelper.Get(temp);
		condition.sApproachHelper = StripSmartObjectHelperClass(temp);
		condition.fStartWidth = fStartWidth;
		condition.fDirectionTolerance = fStartDirectionTolerance;
		condition.fStartArcAngle = fStartArcAngle;

		return result;
	}

	void SetConditionToUI(const SmartObjectCondition& condition, QVarBlockPropertyTree* pPropertyTree)
	{
		const MapTemplates& mapTemplates = GetIEditor()->GetAIManager()->GetMapTemplates();
		MapTemplates::const_iterator find = mapTemplates.find(condition.iTemplateId);
		if (find == mapTemplates.end())
			find = mapTemplates.find(0);

		// template id 0 must always exist!
		// if doesn't then probably templates aren't loaded...
		assert(find != mapTemplates.end());

		CSOTemplate* pTemplate = find->second;
		sTemplate = pTemplate->name.GetString();

		sName = condition.sName.c_str();
		sFolder = condition.sFolder.c_str();
		sDescription = condition.sDescription.c_str();

		bEnabled = condition.bEnabled;
		bNavigationRule = condition.iRuleType == 1;
		sEvent = condition.sEvent.c_str();
		sChainedUserEvent = condition.sChainedUserEvent.c_str();
		sChainedObjectEvent = condition.sChainedObjectEvent.c_str();

		string temp = TrimSmartObjectClass(condition.sUserClass);
		userClass = temp;
		userState = condition.sUserState.c_str();
		userHelper = temp.empty() ? "" : temp + ':' + condition.sUserHelper;
		iMaxAlertness = condition.iMaxAlertness;

		temp = TrimSmartObjectClass(condition.sObjectClass);
		objectClass = temp;
		objectState = condition.sObjectState.c_str();
		objectHelper = temp.empty() ? "" : temp + ':' + condition.sObjectHelper;

		entranceHelper = temp + ':' + condition.sEntranceHelper;
		exitHelper = temp + ':' + condition.sExitHelper;

		limitsDistanceFrom = condition.fDistanceFrom;
		limitsDistanceTo = condition.fDistanceTo;
		limitsOrientation = condition.fOrientationLimit;
		horizLimitOnly = condition.bHorizLimitOnly;
		limitsOrientationToTarget = condition.fOrientationToTargetLimit;

		delayMinimum = condition.fMinDelay;
		delayMaximum = condition.fMaxDelay;
		delayMemory = condition.fMemory;

		multipliersProximity = condition.fProximityFactor;
		multipliersOrientation = condition.fOrientationFactor;
		multipliersVisibility = condition.fVisibilityFactor;
		multipliersRandomness = condition.fRandomnessFactor;

		fLookAtOnPerc = condition.fLookAtOnPerc;
		userPreActionState = condition.sUserPreActionState.c_str();
		objectPreActionState = condition.sObjectPreActionState.c_str();
		actionType = condition.eActionType;
		actionName = condition.sAction.c_str();
		userPostActionState = condition.sUserPostActionState.c_str();
		objectPostActionState = condition.sObjectPostActionState.c_str();

		approachSpeed = condition.fApproachSpeed;
		approachStance = condition.iApproachStance;
		animationHelper = temp.empty() ? "" : temp + ':' + condition.sAnimationHelper;
		approachHelper = temp.empty() ? "" : temp + ':' + condition.sApproachHelper;
		fStartWidth = condition.fStartWidth;
		fStartDirectionTolerance = condition.fDirectionTolerance;
		fStartArcAngle = condition.fStartArcAngle;

		// remove all variables from UI
		m_vars->DeleteAllVariables();

		// add standard variables
		m_vars->AddVariable(&sName);
		m_vars->AddVariable(&sDescription);
		m_vars->AddVariable(&sFolder);
		m_vars->AddVariable(&bEnabled);
		m_vars->AddVariable(&sTemplate);

		// add template variables
		AddVariablesFromTemplate(m_vars, pTemplate->params);

		pPropertyTree->SetVarBlock(m_vars);
		pPropertyTree->expandAll();
		for (int i = 0; i < m_collapsedItems.size(); ++i)
			pPropertyTree->SetVariableExpanded(m_collapsedItems[i], false);

		m_collapsedItems.clear();
	}

	IVariable* ResolveVariable(const CSOParam* pParam)
	{
		if (pParam->sName == "bNavigationRule")
			return &bNavigationRule;
		else if (pParam->sName == "sEvent")
			return &sEvent;
		else if (pParam->sName == "sChainedUserEvent")
			return &sChainedUserEvent;
		else if (pParam->sName == "sChainedObjectEvent")
			return &sChainedObjectEvent;
		else if (pParam->sName == "userClass")
			return &userClass;
		else if (pParam->sName == "userState")
			return &userState;
		else if (pParam->sName == "userHelper")
			return &userHelper;
		else if (pParam->sName == "iMaxAlertness")
			return &iMaxAlertness;
		else if (pParam->sName == "objectClass")
			return &objectClass;
		else if (pParam->sName == "objectState")
			return &objectState;
		else if (pParam->sName == "objectHelper")
			return &objectHelper;
		else if (pParam->sName == "entranceHelper")
			return &entranceHelper;
		else if (pParam->sName == "exitHelper")
			return &exitHelper;
		else if (pParam->sName == "limitsDistanceFrom")
			return &limitsDistanceFrom;
		else if (pParam->sName == "limitsDistanceTo")
			return &limitsDistanceTo;
		else if (pParam->sName == "limitsOrientation")
			return &limitsOrientation;
		else if (pParam->sName == "horizLimitOnly")
			return &horizLimitOnly;
		else if (pParam->sName == "limitsOrientationToTarget")
			return &limitsOrientationToTarget;
		else if (pParam->sName == "delayMinimum")
			return &delayMinimum;
		else if (pParam->sName == "delayMaximum")
			return &delayMaximum;
		else if (pParam->sName == "delayMemory")
			return &delayMemory;
		else if (pParam->sName == "multipliersProximity")
			return &multipliersProximity;
		else if (pParam->sName == "multipliersOrientation")
			return &multipliersOrientation;
		else if (pParam->sName == "multipliersVisibility")
			return &multipliersVisibility;
		else if (pParam->sName == "multipliersRandomness")
			return &multipliersRandomness;
		else if (pParam->sName == "fLookAtOnPerc")
			return &fLookAtOnPerc;
		else if (pParam->sName == "userPreActionState")
			return &userPreActionState;
		else if (pParam->sName == "objectPreActionState")
			return &objectPreActionState;
		else if (pParam->sName == "actionType")
			return &actionType;
		else if (pParam->sName == "actionName")
			return &actionName;
		else if (pParam->sName == "userPostActionState")
			return &userPostActionState;
		else if (pParam->sName == "objectPostActionState")
			return &objectPostActionState;
		else if (pParam->sName == "approachSpeed")
			return &approachSpeed;
		else if (pParam->sName == "approachStance")
			return &approachStance;
		else if (pParam->sName == "animationHelper")
			return &animationHelper;
		else if (pParam->sName == "approachHelper")
			return &approachHelper;
		else if (pParam->sName == "fStartRadiusTolerance")   // backward compatibility
			return &fStartWidth;
		else if (pParam->sName == "fStartWidth")
			return &fStartWidth;
		else if (pParam->sName == "fStartDirectionTolerance")
			return &fStartDirectionTolerance;
		else if (pParam->sName == "fTargetRadiusTolerance")   // backward compatibility
			return &fStartArcAngle;
		else if (pParam->sName == "fStartArcAngle")
			return &fStartArcAngle;

		CQuestionDialog::SWarning(QObject::tr(""), QObject::tr(string("WARNING:\nSmart object template has a Param tag named ") + pParam->sName + " which is not recognized as valid name!\nThe Param will be ignored..."));
		return NULL;
	}

private:
	std::vector<IVariable*> m_collapsedItems;

	void AddVariablesFromTemplate(CVarBlock* var, CSOParamBase* param)
	{
		while (param)
		{
			if (!param->bIsGroup)
			{
				CSOParam* pParam = static_cast<CSOParam*>(param);
				if (pParam->bVisible)
				{
					if (!pParam->pVariable)
						pParam->pVariable = ResolveVariable(pParam);

					if (pParam->pVariable)
					{
						pParam->pVariable->SetHumanName(pParam->sCaption);
						pParam->pVariable->SetDescription(pParam->sHelp);
						pParam->pVariable->SetFlags(pParam->bEditable ? 0 : IVariable::UI_DISABLED);
						var->AddVariable(param->pVariable);
					}
				}
			}
			else
			{
				CSOParamGroup* pParam = static_cast<CSOParamGroup*>(param);
				pParam->pVariable->DeleteAllVariables();

				pParam->pVariable->SetName(pParam->sName);
				pParam->pVariable->SetDescription(pParam->sHelp);
				var->AddVariable(pParam->pVariable);
				AddVariablesFromTemplate(pParam->pVariable, pParam->pChildren);

				if (!pParam->bExpand)
					m_collapsedItems.push_back(pParam->pVariable);
			}
			param = param->pNext;
		}
	}
	
	void AddVariablesFromTemplate(IVariable* var, CSOParamBase* param)
	{
		while (param)
		{
			if (!param->bIsGroup)
			{
				CSOParam* pParam = static_cast<CSOParam*>(param);
				if (pParam->bVisible)
				{
					if (!pParam->pVariable)
						pParam->pVariable = ResolveVariable(pParam);

					if (pParam->pVariable)
					{
						pParam->pVariable->SetHumanName(pParam->sCaption);
						pParam->pVariable->SetDescription(pParam->sHelp);
						pParam->pVariable->SetFlags(pParam->bEditable ? 0 : IVariable::UI_DISABLED);
						var->AddVariable(param->pVariable);
					}
				}
			}
			else
			{
				CSOParamGroup* pParam = static_cast<CSOParamGroup*>(param);
				pParam->pVariable->DeleteAllVariables();

				pParam->pVariable->SetName(pParam->sName);
				pParam->pVariable->SetDescription(pParam->sHelp);
				var->AddVariable(pParam->pVariable);
				AddVariablesFromTemplate(pParam->pVariable, pParam->pChildren);

				if (!pParam->bExpand)
					m_collapsedItems.push_back(pParam->pVariable);
			}
			param = param->pNext;
		}
	}
	
	void AddVariable(CVariableArray& varArray, CVariableBase& var, const char* varName, unsigned char dataType = IVariable::DT_SIMPLE, const char* description = NULL)
	{
		var.AddRef(); // Variables are local and must not be released by CVarBlock.
		if (varName)
			var.SetName(varName);
		var.SetDataType(dataType);
		if (description)
			var.SetDescription(description);
		if (m_onSetCallback)
			var.AddOnSetCallback(m_onSetCallback);
		varArray.AddVariable(&var);
	}
	
	void AddVariable(CVarBlock* vars, CVariableBase& var, const char* varName, unsigned char dataType = IVariable::DT_SIMPLE, const char* description = NULL)
	{
		var.AddRef(); // Variables are local and must not be released by CVarBlock.
		if (varName)
			var.SetName(varName);
		var.SetDataType(dataType);
		if (description)
			var.SetDescription(description);
		if (m_onSetCallback)
			var.AddOnSetCallback(m_onSetCallback);
		vars->AddVariable(&var);
	}
};

static CSmartObjectsUIDefinition gSmartObjectsUI;

REGISTER_VIEWPANE_FACTORY_AND_MENU(CSmartObjectsEditorDialog, "Smart Objects Editor", "Game", false, "Deprecated")

namespace
{
QString ToQString(const string& value)
{
	return QString::fromLocal8Bit(value.c_str());
}

string ToString(const QString& value)
{
	const QByteArray bytes = value.toLocal8Bit();
	return string(bytes.constData(), bytes.length());
}

SmartObjectCondition* ConditionFromRow(const QTableWidget* pTable, int row)
{
	const QTableWidgetItem* pItem = row >= 0 ? pTable->item(row, 0) : nullptr;
	return pItem
		? reinterpret_cast<SmartObjectCondition*>(pItem->data(Qt::UserRole).value<quintptr>())
		: nullptr;
}
}

CSmartObjectsEditorDialog::CSmartObjectsEditorDialog(QWidget* pParent)
	: CDockableWidget(pParent)
	, m_pFolders(new QTreeWidget(this))
	, m_pRules(new QTableWidget(this))
	, m_pProperties(new QVarBlockPropertyTree(this))
	, m_pDescription(new QTextEdit(this))
	, m_pFilter(new QLineEdit(this))
	, m_pDuplicateButton(new QPushButton(tr("Duplicate"), this))
	, m_pRemoveButton(new QPushButton(tr("Delete"), this))
	, m_pMoveUpButton(new QPushButton(tr("Move Up"), this))
	, m_pMoveDownButton(new QPushButton(tr("Move Down"), this))
	, m_pMainSplitter(nullptr)
	, m_pEditedCondition(nullptr)
	, m_ignoreUiChanges(false)
{
	setWindowTitle(tr("Smart Objects Editor"));

	auto* pAddButton = new QPushButton(tr("New Rule"), this);
	auto* pSaveButton = new QPushButton(tr("Save"), this);
	auto* pReloadButton = new QPushButton(tr("Reload"), this);
	auto* pClassesButton = new QPushButton(tr("Classes..."), this);
	auto* pStatesButton = new QPushButton(tr("States..."), this);
	auto* pEventsButton = new QPushButton(tr("Events..."), this);
	auto* pHelpersButton = new QPushButton(tr("Helpers..."), this);

	auto* pCommands = new QHBoxLayout;
	pCommands->addWidget(pAddButton);
	pCommands->addWidget(m_pDuplicateButton);
	pCommands->addWidget(m_pRemoveButton);
	pCommands->addWidget(m_pMoveUpButton);
	pCommands->addWidget(m_pMoveDownButton);
	pCommands->addSpacing(12);
	pCommands->addWidget(pSaveButton);
	pCommands->addWidget(pReloadButton);
	pCommands->addSpacing(12);
	pCommands->addWidget(pClassesButton);
	pCommands->addWidget(pStatesButton);
	pCommands->addWidget(pEventsButton);
	pCommands->addWidget(pHelpersButton);
	pCommands->addStretch();

	m_pFilter->setClearButtonEnabled(true);
	m_pFilter->setPlaceholderText(tr("Filter rules..."));

	m_pFolders->setHeaderHidden(true);
	m_pFolders->setSelectionMode(QAbstractItemView::SingleSelection);
	m_pFolders->setMinimumWidth(170);

	const QStringList headers = {
		tr("Enabled"), tr("Name"), tr("Description"), tr("User Class"), tr("User State"),
		tr("Object Class"), tr("Object State"), tr("Action"), tr("Order")
	};
	m_pRules->setColumnCount(eColumn_Count);
	m_pRules->setHorizontalHeaderLabels(headers);
	m_pRules->setSelectionBehavior(QAbstractItemView::SelectRows);
	m_pRules->setSelectionMode(QAbstractItemView::ExtendedSelection);
	m_pRules->setAlternatingRowColors(true);
	m_pRules->setSortingEnabled(false);
	m_pRules->verticalHeader()->setVisible(false);
	m_pRules->horizontalHeader()->setStretchLastSection(false);
	m_pRules->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
	m_pRules->horizontalHeader()->setSectionResizeMode(eColumn_Description, QHeaderView::Stretch);

	m_pProperties->SetVarBlock(gSmartObjectsUI.CreateVars());
	m_pProperties->expandAll();
	m_pProperties->setEnabled(false);
	m_pProperties->SetUpdateCallback([this](IVariable* pVariable) { OnUpdateProperties(pVariable); });

	m_pDescription->setReadOnly(true);
	m_pDescription->setMaximumHeight(90);
	m_pDescription->setPlaceholderText(tr("Select a rule to view its description."));

	auto* pCenter = new QWidget(this);
	auto* pCenterLayout = new QVBoxLayout(pCenter);
	pCenterLayout->setContentsMargins(0, 0, 0, 0);
	pCenterLayout->addWidget(m_pFilter);
	pCenterLayout->addWidget(m_pRules, 1);
	pCenterLayout->addWidget(new QLabel(tr("Description:"), pCenter));
	pCenterLayout->addWidget(m_pDescription);

	m_pMainSplitter = new QSplitter(Qt::Horizontal, this);
	m_pMainSplitter->addWidget(m_pFolders);
	m_pMainSplitter->addWidget(pCenter);
	m_pMainSplitter->addWidget(m_pProperties);
	m_pMainSplitter->setStretchFactor(0, 0);
	m_pMainSplitter->setStretchFactor(1, 1);
	m_pMainSplitter->setStretchFactor(2, 0);
	m_pMainSplitter->setSizes({ 190, 760, 330 });

	auto* pLayout = new QVBoxLayout(this);
	pLayout->setContentsMargins(4, 4, 4, 4);
	pLayout->addLayout(pCommands);
	pLayout->addWidget(m_pMainSplitter, 1);
	QTimer::singleShot(0, this, [this]()
	{
		const QByteArray state = QSettings().value(QStringLiteral("SmartObjectsEditor/QtLayout2/MainSplitter")).toByteArray();
		if (!state.isEmpty())
			m_pMainSplitter->restoreState(state);
	});

	connect(pAddButton, &QPushButton::clicked, this, [this]() { AddEntry(); });
	connect(m_pDuplicateButton, &QPushButton::clicked, this, [this]() { DuplicateEntry(); });
	connect(m_pRemoveButton, &QPushButton::clicked, this, [this]() { RemoveEntries(); });
	connect(m_pMoveUpButton, &QPushButton::clicked, this, [this]() { MoveSelectedRule(-1); });
	connect(m_pMoveDownButton, &QPushButton::clicked, this, [this]() { MoveSelectedRule(1); });
	connect(pSaveButton, &QPushButton::clicked, this, [this]() { SaveLibrary(); });
	connect(pReloadButton, &QPushButton::clicked, this, [this]() { ReloadLibrary(); });
	connect(pClassesButton, &QPushButton::clicked, this, [this]() { ManageClasses(); });
	connect(pStatesButton, &QPushButton::clicked, this, [this]() { ManageStates(); });
	connect(pEventsButton, &QPushButton::clicked, this, [this]() { ManageEvents(); });
	connect(pHelpersButton, &QPushButton::clicked, this, [this]() { ManageHelpers(); });
	connect(m_pFilter, &QLineEdit::textChanged, this, [this]() { PopulateRules(m_pEditedCondition); });
	connect(m_pFolders, &QTreeWidget::currentItemChanged, this,
		[this](QTreeWidgetItem*, QTreeWidgetItem*) { OnFolderChanged(); });
	connect(m_pFolders, &QTreeWidget::itemChanged, this, &CSmartObjectsEditorDialog::OnFolderItemChanged);
	connect(m_pRules, &QTableWidget::itemSelectionChanged, this, &CSmartObjectsEditorDialog::OnCurrentRuleChanged);
	connect(m_pRules, &QTableWidget::itemChanged, this, &CSmartObjectsEditorDialog::OnRuleItemChanged);
	connect(m_pRules, &QTableWidget::itemDoubleClicked, this, &CSmartObjectsEditorDialog::OnRuleActivated);

	GetIEditor()->RegisterNotifyListener(this);
	++CSOLibrary::m_iNumEditors;
	ReloadEntries(true);
	UpdateActions();
}

CSmartObjectsEditorDialog::~CSmartObjectsEditorDialog()
{
	if (m_pMainSplitter)
		QSettings().setValue(QStringLiteral("SmartObjectsEditor/QtLayout2/MainSplitter"), m_pMainSplitter->saveState());

	if (m_pEditedCondition)
		m_pProperties->Flush();

	if (CSOLibrary::m_bSaveNeeded && CSOLibrary::Save())
	{
		CSOLibrary::m_bSaveNeeded = false;
		CSOLibrary::m_bLoadNeeded = false;
	}

	--CSOLibrary::m_iNumEditors;
	GetIEditor()->UnregisterNotifyListener(this);
}

void CSmartObjectsEditorDialog::OnEditorNotifyEvent(EEditorNotifyEvent event)
{
	switch (event)
	{
	case eNotify_OnBeginGameMode:
	case eNotify_OnBeginSimulationMode:
	case eNotify_OnBeginSceneSave:
	case eNotify_OnQuit:
	case eNotify_OnBeginNewScene:
	case eNotify_OnBeginSceneOpen:
	case eNotify_OnClearLevelContents:
		if (m_pEditedCondition)
			m_pProperties->Flush();
		if (CSOLibrary::m_bSaveNeeded)
			SaveLibrary();
		break;
	default:
		break;
	}
}

void CSmartObjectsEditorDialog::ReloadEntries(bool fromFile)
{
	SmartObjectCondition selectedCopy;
	bool hadSelection = false;
	QString folder = CurrentFolder();
	if (m_pEditedCondition)
	{
		m_pProperties->Flush();
		selectedCopy = *m_pEditedCondition;
		hadSelection = true;
	}

	if (fromFile && !CSOLibrary::Load())
	{
		CQuestionDialog::SWarning(tr("Smart Objects"), tr("Unable to load %1.").arg(SMART_OBJECTS_XML));
		return;
	}

	m_pEditedCondition = nullptr;
	SmartObjectCondition* pPreferred = nullptr;
	if (hadSelection)
	{
		for (SmartObjectCondition& condition : CSOLibrary::m_Conditions)
		{
			if (condition.sName == selectedCopy.sName
				&& condition.sFolder == selectedCopy.sFolder
				&& condition.iOrder == selectedCopy.iOrder)
			{
				pPreferred = &condition;
				break;
			}
		}
	}

	if (folder.isEmpty() && pPreferred)
		folder = ToQString(pPreferred->sFolder);
	PopulateFolders(folder);
	PopulateRules(pPreferred);
	OnCurrentRuleChanged();
}

void CSmartObjectsEditorDialog::PopulateFolders(const QString& preferredFolder)
{
	const QSignalBlocker blocker(m_pFolders);
	m_pFolders->clear();

	auto* pRoot = new QTreeWidgetItem(m_pFolders, { tr("/") });
	pRoot->setData(0, Qt::UserRole, QString());
	pRoot->setFlags(pRoot->flags() & ~Qt::ItemIsEditable);

	for (const SmartObjectCondition& condition : CSOLibrary::m_Conditions)
		EnsureFolder(ToQString(condition.sFolder));

	m_pFolders->sortItems(0, Qt::AscendingOrder);
	m_pFolders->expandAll();

	QTreeWidgetItem* pPreferred = pRoot;
	for (QTreeWidgetItemIterator it(m_pFolders); *it; ++it)
	{
		if ((*it)->data(0, Qt::UserRole).toString().compare(preferredFolder, Qt::CaseInsensitive) == 0)
		{
			pPreferred = *it;
			break;
		}
	}
	m_pFolders->setCurrentItem(pPreferred);
}

QTreeWidgetItem* CSmartObjectsEditorDialog::EnsureFolder(const QString& sourceFolder)
{
	QString normalized = sourceFolder;
	normalized.replace('\\', '/');
	const QStringList parts = normalized.split('/', QString::SkipEmptyParts);

	QTreeWidgetItem* pParent = m_pFolders->topLevelItem(0);
	QString path;
	for (const QString& part : parts)
	{
		QTreeWidgetItem* pChild = nullptr;
		for (int i = 0; i < pParent->childCount(); ++i)
		{
			if (pParent->child(i)->text(0).compare(part, Qt::CaseInsensitive) == 0)
			{
				pChild = pParent->child(i);
				break;
			}
		}

		path += '/' + part;
		if (!pChild)
		{
			pChild = new QTreeWidgetItem(pParent, { part });
			pChild->setFlags(pChild->flags() | Qt::ItemIsEditable);
		}
		pChild->setData(0, Qt::UserRole, path);
		pParent = pChild;
	}
	return pParent;
}

QString CSmartObjectsEditorDialog::CurrentFolder() const
{
	const QTreeWidgetItem* pItem = m_pFolders->currentItem();
	return pItem ? pItem->data(0, Qt::UserRole).toString() : QString();
}

void CSmartObjectsEditorDialog::PopulateRules(SmartObjectCondition* pPreferredCondition)
{
	const QSignalBlocker blocker(m_pRules);
	const QString folder = CurrentFolder();
	const QString filter = m_pFilter->text().trimmed();

	std::vector<SmartObjectCondition*> conditions;
	for (SmartObjectCondition& condition : CSOLibrary::m_Conditions)
	{
		if (ToQString(condition.sFolder).compare(folder, Qt::CaseInsensitive) != 0)
			continue;

		const QString searchable = QStringLiteral("%1 %2 %3 %4 %5 %6 %7")
			.arg(ToQString(condition.sName), ToQString(condition.sDescription),
				ToQString(condition.sUserClass), ToQString(condition.sUserState),
				ToQString(condition.sObjectClass), ToQString(condition.sObjectState),
				ToQString(condition.sAction));
		if (!filter.isEmpty() && !searchable.contains(filter, Qt::CaseInsensitive))
			continue;
		conditions.push_back(&condition);
	}
	std::sort(conditions.begin(), conditions.end(),
		[](const SmartObjectCondition* pLeft, const SmartObjectCondition* pRight)
		{
			return pLeft->iOrder < pRight->iOrder;
		});

	m_pRules->clearContents();
	m_pRules->setRowCount(static_cast<int>(conditions.size()));
	for (int row = 0; row < static_cast<int>(conditions.size()); ++row)
		UpdateRuleRow(row, *conditions[row]);

	if (pPreferredCondition)
		SelectCondition(pPreferredCondition);
	else
		m_pRules->clearSelection();
}

void CSmartObjectsEditorDialog::UpdateRuleRow(int row, const SmartObjectCondition& condition)
{
	const QSignalBlocker blocker(m_pRules);
	auto setItem = [this, row](int column, const QString& text, bool editable)
	{
		QTableWidgetItem* pItem = m_pRules->item(row, column);
		if (!pItem)
		{
			pItem = new QTableWidgetItem;
			m_pRules->setItem(row, column, pItem);
		}
		pItem->setText(text);
		Qt::ItemFlags flags = Qt::ItemIsEnabled | Qt::ItemIsSelectable;
		if (editable)
			flags |= Qt::ItemIsEditable;
		pItem->setFlags(flags);
		return pItem;
	};

	QTableWidgetItem* pEnabled = setItem(eColumn_Enabled, QString(), false);
	pEnabled->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable | Qt::ItemIsUserCheckable);
	pEnabled->setCheckState(condition.bEnabled ? Qt::Checked : Qt::Unchecked);
	pEnabled->setData(Qt::UserRole, QVariant::fromValue(reinterpret_cast<quintptr>(const_cast<SmartObjectCondition*>(&condition))));

	setItem(eColumn_Name, ToQString(condition.sName), true);
	setItem(eColumn_Description, ToQString(condition.sDescription), true);
	setItem(eColumn_UserClass, ToQString(condition.sUserClass), false);
	setItem(eColumn_UserState, ToQString(condition.sUserState), false);
	setItem(eColumn_ObjectClass, ToQString(condition.sObjectClass), false);
	setItem(eColumn_ObjectState, ToQString(condition.sObjectState), false);
	setItem(eColumn_Action, ToQString(condition.sAction), false);
	QTableWidgetItem* pOrder = setItem(eColumn_Order, QString::number(condition.iOrder), true);
	pOrder->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);

	const QBrush foreground = condition.bEnabled ? palette().brush(QPalette::Text) : palette().brush(QPalette::Disabled, QPalette::Text);
	for (int column = 0; column < eColumn_Count; ++column)
		m_pRules->item(row, column)->setForeground(foreground);
}

SmartObjectCondition* CSmartObjectsEditorDialog::SelectedCondition() const
{
	const QModelIndexList rows = m_pRules->selectionModel()->selectedRows();
	return rows.size() == 1 ? ConditionFromRow(m_pRules, rows.front().row()) : nullptr;
}

SmartObjectConditions::iterator CSmartObjectsEditorDialog::FindRuleByPtr(const SmartObjectCondition* pCondition)
{
	return std::find_if(CSOLibrary::m_Conditions.begin(), CSOLibrary::m_Conditions.end(),
		[pCondition](const SmartObjectCondition& condition) { return &condition == pCondition; });
}

void CSmartObjectsEditorDialog::SelectCondition(SmartObjectCondition* pCondition)
{
	for (int row = 0; row < m_pRules->rowCount(); ++row)
	{
		if (ConditionFromRow(m_pRules, row) == pCondition)
		{
			m_pRules->selectRow(row);
			m_pRules->scrollToItem(m_pRules->item(row, eColumn_Name));
			return;
		}
	}
}

void CSmartObjectsEditorDialog::OnCurrentRuleChanged()
{
	if (m_ignoreUiChanges)
		return;

	if (m_pEditedCondition)
		m_pProperties->Flush();

	m_pEditedCondition = SelectedCondition();
	if (!m_pEditedCondition)
	{
		m_pProperties->setEnabled(false);
		m_pDescription->clear();
		UpdateActions();
		return;
	}

	m_ignoreUiChanges = true;
	m_pProperties->SetUpdatesEnabled(false);
	gSmartObjectsUI.SetConditionToUI(*m_pEditedCondition, m_pProperties);
	m_pProperties->SetUpdatesEnabled(true);
	m_pProperties->setEnabled(true);
	m_pDescription->setPlainText(ToQString(m_pEditedCondition->sDescription));
	m_ignoreUiChanges = false;
	UpdateActions();
}

void CSmartObjectsEditorDialog::OnRuleItemChanged(QTableWidgetItem* pItem)
{
	if (m_ignoreUiChanges || !pItem)
		return;

	SmartObjectCondition* pCondition = ConditionFromRow(m_pRules, pItem->row());
	if (!pCondition || !CSOLibrary::StartEditing())
	{
		if (pCondition)
			UpdateRuleRow(pItem->row(), *pCondition);
		return;
	}

	switch (pItem->column())
	{
	case eColumn_Enabled:
		pCondition->bEnabled = pItem->checkState() == Qt::Checked;
		break;
	case eColumn_Name:
		pCondition->sName = ToString(pItem->text());
		break;
	case eColumn_Description:
		pCondition->sDescription = ToString(pItem->text());
		break;
	case eColumn_Order:
	{
		bool ok = false;
		const int order = pItem->text().toInt(&ok);
		if (ok)
			ModifyRuleOrder(pCondition->iOrder, order);
		break;
	}
	default:
		break;
	}

	if (pCondition == m_pEditedCondition)
	{
		m_ignoreUiChanges = true;
		m_pProperties->SetUpdatesEnabled(false);
		gSmartObjectsUI.SetConditionToUI(*pCondition, m_pProperties);
		m_pProperties->SetUpdatesEnabled(true);
		m_pDescription->setPlainText(ToQString(pCondition->sDescription));
		m_ignoreUiChanges = false;
	}
	PopulateRules(pCondition);
	UpdateActions();
}

void CSmartObjectsEditorDialog::OnRuleActivated(QTableWidgetItem* pItem)
{
	if (!pItem || pItem->column() != eColumn_Action)
		return;
	if (SmartObjectCondition* pCondition = ConditionFromRow(m_pRules, pItem->row()))
		OpenSmartObjectAction(pCondition->sAction.c_str());
}

void CSmartObjectsEditorDialog::OnFolderChanged()
{
	if (m_ignoreUiChanges)
		return;
	if (m_pEditedCondition)
		m_pProperties->Flush();
	m_pEditedCondition = nullptr;
	PopulateRules();
	m_pProperties->setEnabled(false);
	m_pDescription->clear();
	UpdateActions();
}

void CSmartObjectsEditorDialog::OnFolderItemChanged(QTreeWidgetItem* pItem, int column)
{
	if (m_ignoreUiChanges || !pItem || column != 0 || !pItem->parent())
		return;

	const QString oldPath = pItem->data(0, Qt::UserRole).toString();
	const QString name = pItem->text(0).trimmed();
	if (name.isEmpty() || name.contains('/') || name.contains('\\'))
	{
		const QSignalBlocker blocker(m_pFolders);
		pItem->setText(0, oldPath.section('/', -1));
		return;
	}

	for (int i = 0; i < pItem->parent()->childCount(); ++i)
	{
		QTreeWidgetItem* pSibling = pItem->parent()->child(i);
		if (pSibling != pItem && pSibling->text(0).compare(name, Qt::CaseInsensitive) == 0)
		{
			CQuestionDialog::SWarning(tr("Smart Objects"), tr("A sibling folder with this name already exists."));
			const QSignalBlocker blocker(m_pFolders);
			pItem->setText(0, oldPath.section('/', -1));
			return;
		}
	}

	if (!CSOLibrary::StartEditing())
		return;

	const QString parentPath = pItem->parent()->data(0, Qt::UserRole).toString();
	const QString newPath = parentPath + '/' + name;
	MoveAllRules(ToString(oldPath), ToString(newPath));
	SmartObjectCondition* pSelected = m_pEditedCondition;
	PopulateFolders(newPath);
	PopulateRules(pSelected);
}

void CSmartObjectsEditorDialog::OnUpdateProperties(IVariable* pVariable)
{
	if (m_ignoreUiChanges || !m_pEditedCondition || !pVariable)
		return;

	if (!CSOLibrary::StartEditing())
	{
		m_ignoreUiChanges = true;
		gSmartObjectsUI.SetConditionToUI(*m_pEditedCondition, m_pProperties);
		m_ignoreUiChanges = false;
		return;
	}

	if (pVariable->GetDataType() == IVariable::DT_SOTEMPLATE)
	{
		string templateName;
		pVariable->Get(templateName);
		const MapTemplates& templates = GetIEditor()->GetAIManager()->GetMapTemplates();
		auto it = std::find_if(templates.begin(), templates.end(),
			[&templateName](const MapTemplates::value_type& entry) { return entry.second && entry.second->name == templateName; });
		if (it == templates.end())
		{
			CQuestionDialog::SWarning(tr("Smart Objects"), tr("The selected template is not defined."));
		}
		else if (m_pEditedCondition->iTemplateId != it->first && ChangeTemplate(m_pEditedCondition, it->second->params))
		{
			m_pEditedCondition->iTemplateId = it->first;
		}

		m_ignoreUiChanges = true;
		gSmartObjectsUI.SetConditionToUI(*m_pEditedCondition, m_pProperties);
		m_ignoreUiChanges = false;
		PopulateRules(m_pEditedCondition);
		return;
	}

	const bool folderChanged = gSmartObjectsUI.GetConditionFromUI(*m_pEditedCondition);

	struct Local
	{
		static void CopyClassToHelper(const string& className, CVariable<string>& variable)
		{
			string helper;
			variable.Get(helper);
			variable.Set(className.empty() ? string() : className + ':' + StripSmartObjectHelperClass(helper));
		}
	};

	if (pVariable->GetDataType() == IVariable::DT_SOCLASS)
	{
		string className;
		pVariable->Get(className);
		if (pVariable == &gSmartObjectsUI.userClass)
		{
			Local::CopyClassToHelper(className, gSmartObjectsUI.userHelper);
		}
		else if (pVariable == &gSmartObjectsUI.objectClass)
		{
			Local::CopyClassToHelper(className, gSmartObjectsUI.objectHelper);
			Local::CopyClassToHelper(className, gSmartObjectsUI.entranceHelper);
			Local::CopyClassToHelper(className, gSmartObjectsUI.exitHelper);
			Local::CopyClassToHelper(className, gSmartObjectsUI.animationHelper);
			Local::CopyClassToHelper(className, gSmartObjectsUI.approachHelper);
		}
	}

	m_pDescription->setPlainText(ToQString(m_pEditedCondition->sDescription));
	if (folderChanged)
	{
		const QString folder = ToQString(m_pEditedCondition->sFolder);
		PopulateFolders(folder);
	}
	PopulateRules(m_pEditedCondition);
	UpdateActions();
}

void CSmartObjectsEditorDialog::AddEntry()
{
	if (!GetISystem()->GetIFlowSystem() || !CSOLibrary::StartEditing())
		return;

	CSmartObjectTemplateDialog templateDialog(this);
	templateDialog.SetSOTemplate("");
	if (templateDialog.DoModal() != QDialog::Accepted)
		return;

	CItemDescriptionDlg descriptionDialog(this, true, true);
	descriptionDialog.m_sCaption = "New Smart Object Rule";
	descriptionDialog.m_sItemCaption = "Rule &name:";
	if (descriptionDialog.DoModal() != QDialog::Accepted)
		return;

	SmartObjectCondition condition =
	{
		"Actor", "", "",
		"", "", "",
		0.0f, 10.0f, 360.0f, false, 360.0f,
		0.5f, 5.0f, 2.0f,
		1.0f, 0.0f, 0.0f, 0.0f,
		0, "", "", eAT_Action, "", "", "",
		2, true, "", "", "", 0,
		0, "", "", "", "", "",
		templateDialog.GetSOTemplateId(),
		0.0f, 3, "", "", 0.0f, 0.0f, 0.0f
	};
	condition.sName = descriptionDialog.m_sItemEdit;
	condition.sDescription = descriptionDialog.m_sDescription;
	condition.sFolder = ToString(CurrentFolder());
	condition.iOrder = INT_MAX;

	const MapTemplates& templates = GetIEditor()->GetAIManager()->GetMapTemplates();
	const auto itTemplate = templates.find(condition.iTemplateId);
	if (itTemplate != templates.end() && itTemplate->second)
		SetTemplateDefaults(condition, itTemplate->second->params);

	CSOLibrary::m_Conditions.push_back(condition);
	SmartObjectCondition* pAdded = &CSOLibrary::m_Conditions.back();
	ModifyRuleOrder(INT_MAX, 0);
	m_pEditedCondition = nullptr;
	PopulateFolders(ToQString(pAdded->sFolder));
	PopulateRules(pAdded);
	OnCurrentRuleChanged();
}

void CSmartObjectsEditorDialog::DuplicateEntry()
{
	SmartObjectCondition* pSource = SelectedCondition();
	if (!pSource || !CSOLibrary::StartEditing())
		return;

	CItemDescriptionDlg dialog(this, true, true);
	dialog.m_sCaption = "Duplicate Smart Object Rule";
	dialog.m_sItemCaption = "Rule &name:";
	dialog.m_sItemEdit = "Copy of " + pSource->sName;
	dialog.m_sDescription = pSource->sDescription;
	if (dialog.DoModal() != QDialog::Accepted)
		return;

	SmartObjectCondition copy = *pSource;
	const int order = copy.iOrder + 1;
	copy.sName = dialog.m_sItemEdit;
	copy.sDescription = dialog.m_sDescription;
	copy.iOrder = INT_MAX;
	CSOLibrary::m_Conditions.push_back(copy);
	SmartObjectCondition* pAdded = &CSOLibrary::m_Conditions.back();
	ModifyRuleOrder(INT_MAX, order);
	m_pEditedCondition = nullptr;
	PopulateRules(pAdded);
	OnCurrentRuleChanged();
}

void CSmartObjectsEditorDialog::RemoveEntries()
{
	const QModelIndexList selectedRows = m_pRules->selectionModel()->selectedRows();
	if (selectedRows.empty())
		return;
	if (CQuestionDialog::SQuestion(tr("Smart Objects"),
			tr("Delete the selected rule(s)?")) != QDialogButtonBox::Yes)
		return;
	if (!CSOLibrary::StartEditing())
		return;

	std::vector<SmartObjectCondition*> conditions;
	conditions.reserve(selectedRows.size());
	for (const QModelIndex& index : selectedRows)
	{
		if (SmartObjectCondition* pCondition = ConditionFromRow(m_pRules, index.row()))
			conditions.push_back(pCondition);
	}
	std::sort(conditions.begin(), conditions.end(),
		[](const SmartObjectCondition* pLeft, const SmartObjectCondition* pRight)
		{
			return pLeft->iOrder > pRight->iOrder;
		});

	m_pEditedCondition = nullptr;
	for (SmartObjectCondition* pCondition : conditions)
	{
		const int order = pCondition->iOrder;
		auto it = FindRuleByPtr(pCondition);
		if (it != CSOLibrary::m_Conditions.end())
		{
			CSOLibrary::m_Conditions.erase(it);
			for (SmartObjectCondition& remaining : CSOLibrary::m_Conditions)
			{
				if (remaining.iOrder > order)
					--remaining.iOrder;
			}
		}
	}
	PopulateRules();
	m_pProperties->setEnabled(false);
	m_pDescription->clear();
	UpdateActions();
}

void CSmartObjectsEditorDialog::MoveSelectedRule(int direction)
{
	SmartObjectCondition* pCondition = SelectedCondition();
	if (!pCondition || !CSOLibrary::StartEditing())
		return;

	SmartObjectCondition* pTarget = nullptr;
	for (SmartObjectCondition& candidate : CSOLibrary::m_Conditions)
	{
		if (direction < 0 && candidate.iOrder < pCondition->iOrder
			&& (!pTarget || candidate.iOrder > pTarget->iOrder))
			pTarget = &candidate;
		else if (direction > 0 && candidate.iOrder > pCondition->iOrder
			&& (!pTarget || candidate.iOrder < pTarget->iOrder))
			pTarget = &candidate;
	}
	if (!pTarget)
		return;

	const int targetOrder = pTarget->iOrder;
	ModifyRuleOrder(pCondition->iOrder, targetOrder);
	PopulateRules(pCondition);
	UpdateActions();
}

void CSmartObjectsEditorDialog::ModifyRuleOrder(int from, int to)
{
	for (SmartObjectCondition& condition : CSOLibrary::m_Conditions)
	{
		if (condition.iOrder == from)
			condition.iOrder = to;
		else if (from < to && from < condition.iOrder && condition.iOrder <= to)
			--condition.iOrder;
		else if (to < from && to <= condition.iOrder && condition.iOrder < from)
			++condition.iOrder;
	}
}

void CSmartObjectsEditorDialog::MoveAllRules(const string& from, const string& to)
{
	const string sourcePrefix = from + '/';
	for (SmartObjectCondition& condition : CSOLibrary::m_Conditions)
	{
		if (stricmp(from.c_str(), condition.sFolder.c_str()) == 0)
			condition.sFolder = to;
		else if (condition.sFolder.length() > sourcePrefix.length()
			&& strnicmp(sourcePrefix.c_str(), condition.sFolder.c_str(), sourcePrefix.length()) == 0)
			condition.sFolder = to + condition.sFolder.substr(from.length());
	}
}

void CSmartObjectsEditorDialog::SaveLibrary()
{
	if (m_pEditedCondition)
		m_pProperties->Flush();
	if (CSOLibrary::Save())
	{
		CSOLibrary::m_bSaveNeeded = false;
		CSOLibrary::m_bLoadNeeded = false;
	}
}

void CSmartObjectsEditorDialog::ReloadLibrary()
{
	if (CSOLibrary::m_bSaveNeeded
		&& CQuestionDialog::SQuestion(tr("Smart Objects"),
			tr("Discard unsaved Smart Object changes and reload from disk?")) != QDialogButtonBox::Yes)
		return;
	CSOLibrary::Reload();
}

void CSmartObjectsEditorDialog::ManageClasses()
{
	CSmartObjectClassDialog dialog(this);
	dialog.EnableOK();
	dialog.DoModal();
	PopulateRules(m_pEditedCondition);
}

void CSmartObjectsEditorDialog::ManageStates()
{
	CSmartObjectStateDialog dialog(this, true);
	dialog.DoModal();
	PopulateRules(m_pEditedCondition);
}

void CSmartObjectsEditorDialog::ManageEvents()
{
	CSmartObjectEventDialog dialog(this);
	dialog.DoModal();
	PopulateRules(m_pEditedCondition);
}

void CSmartObjectsEditorDialog::ManageHelpers()
{
	CSmartObjectClassDialog classDialog(this);
	classDialog.EnableOK();
	if (classDialog.DoModal() != QDialog::Accepted || classDialog.GetSOClass().empty())
		return;

	CSmartObjectHelperDialog helperDialog(this, false, false, false);
	helperDialog.SetSOHelper(classDialog.GetSOClass(), "");
	helperDialog.DoModal();
}

void CSmartObjectsEditorDialog::UpdateActions()
{
	const QModelIndexList selectedRows = m_pRules->selectionModel()->selectedRows();
	const bool oneSelected = selectedRows.size() == 1;
	m_pDuplicateButton->setEnabled(oneSelected);
	m_pRemoveButton->setEnabled(!selectedRows.empty());
	m_pMoveUpButton->setEnabled(oneSelected);
	m_pMoveDownButton->setEnabled(oneSelected);
}

bool CSmartObjectsEditorDialog::ChangeTemplate(SmartObjectCondition* pRule, const CSOParamBase* pParam) const
{
	string message;
	SetTemplateDefaults(*pRule, pParam, &message);
	if (message.empty())
	{
		SetTemplateDefaults(*pRule, pParam);
		return true;
	}

	message.insert(0, "Changing the template will alter these fields:\n\n");
	message += "\nContinue?";
	if (CQuestionDialog::SQuestion(tr("Smart Objects"), ToQString(message)) != QDialogButtonBox::Yes)
		return false;

	SetTemplateDefaults(*pRule, pParam);
	return true;
}

void CSmartObjectsEditorDialog::SetTemplateDefaults(SmartObjectCondition& condition, const CSOParamBase* param, string* message) const
{
	if (!param)
		return;

	if (param->bIsGroup)
	{
		const CSOParamGroup* pGroup = static_cast<const CSOParamGroup*>(param);
		SetTemplateDefaults(condition, pGroup->pChildren, message);
	}
	else
	{
		const CSOParam* pParam = static_cast<const CSOParam*>(param);

		if (!message || !pParam->bEditable)
		{
			if (message)
			{
				IVariable* pVar = pParam->pVariable ? pParam->pVariable : gSmartObjectsUI.ResolveVariable(pParam);

				// Report altering on visible properties only
				if (gSmartObjectsUI.m_vars->IsContainsVariable(pVar))
				{
					string temp;
					if (pParam->sName == "bNavigationRule")
						temp = condition.iRuleType == 1 ? "1" : "0";
					else if (pParam->sName == "sEvent")
						temp = condition.sEvent;
					else if (pParam->sName == "sChainedUserEvent")
						temp = condition.sChainedUserEvent;
					else if (pParam->sName == "sChainedObjectEvent")
						temp = condition.sChainedObjectEvent;
					else if (pParam->sName == "userClass")
						temp = condition.sUserClass;
					else if (pParam->sName == "userState")
						temp = condition.sUserState;
					else if (pParam->sName == "userHelper")
						temp = condition.sUserHelper;
					else if (pParam->sName == "iMaxAlertness")
						temp.Format("%d", condition.iMaxAlertness);
					else if (pParam->sName == "objectClass")
						temp = condition.sObjectClass;
					else if (pParam->sName == "objectState")
						temp = condition.sObjectState;
					else if (pParam->sName == "objectHelper")
						temp = condition.sObjectHelper;
					else if (pParam->sName == "entranceHelper")
						temp = condition.sEntranceHelper;
					else if (pParam->sName == "exitHelper")
						temp = condition.sExitHelper;
					else if (pParam->sName == "limitsDistanceFrom")
						temp.Format("%g", condition.fDistanceFrom);
					else if (pParam->sName == "limitsDistanceTo")
						temp.Format("%g", condition.fDistanceTo);
					else if (pParam->sName == "limitsOrientation")
						temp.Format("%g", condition.fOrientationLimit);
					else if (pParam->sName == "horizLimitOnly")
						temp = condition.bHorizLimitOnly ? "1" : "0";
					else if (pParam->sName == "limitsOrientationToTarget")
						temp.Format("%g", condition.fOrientationToTargetLimit);
					else if (pParam->sName == "delayMinimum")
						temp.Format("%g", condition.fMinDelay);
					else if (pParam->sName == "delayMaximum")
						temp.Format("%g", condition.fMaxDelay);
					else if (pParam->sName == "delayMemory")
						temp.Format("%g", condition.fMemory);
					else if (pParam->sName == "multipliersProximity")
						temp.Format("%g", condition.fProximityFactor);
					else if (pParam->sName == "multipliersOrientation")
						temp.Format("%g", condition.fOrientationFactor);
					else if (pParam->sName == "multipliersVisibility")
						temp.Format("%g", condition.fVisibilityFactor);
					else if (pParam->sName == "multipliersRandomness")
						temp.Format("%g", condition.fRandomnessFactor);
					else if (pParam->sName == "fLookAtOnPerc")
						temp.Format("%g", condition.fLookAtOnPerc);
					else if (pParam->sName == "userPreActionState")
						temp = condition.sUserPreActionState;
					else if (pParam->sName == "objectPreActionState")
						temp = condition.sObjectPreActionState;
					else if (pParam->sName == "actionType")
						temp.Format("%d", condition.eActionType);
					else if (pParam->sName == "actionName")
						temp = condition.sAction;
					else if (pParam->sName == "userPostActionState")
						temp = condition.sUserPostActionState;
					else if (pParam->sName == "objectPostActionState")
						temp = condition.sObjectPostActionState;
					else if (pParam->sName == "approachSpeed")
						temp.Format("%g", condition.fApproachSpeed);
					else if (pParam->sName == "approachStance")
						temp.Format("%d", condition.iApproachStance);
					else if (pParam->sName == "animationHelper")
						temp = condition.sAnimationHelper;
					else if (pParam->sName == "approachHelper")
						temp = condition.sApproachHelper;
					else if (pParam->sName == "fStartRadiusTolerance")   // backward compatibility
						temp.Format("%g", condition.fStartWidth);
					else if (pParam->sName == "fStartWidth")
						temp.Format("%g", condition.fStartWidth);
					else if (pParam->sName == "fStartDirectionTolerance")
						temp.Format("%g", condition.fDirectionTolerance);
					else if (pParam->sName == "fTargetRadiusTolerance")   // backward compatibility
						temp.Format("%g", condition.fStartArcAngle);
					else if (pParam->sName == "fStartArcAngle")
						temp.Format("%g", condition.fStartArcAngle);

					if (temp != pParam->sValue)
					{
						*message += "  - ";
						*message += pVar->GetHumanName();
						*message += ";\n";
					}
				}
			}
			else
			{
				if (pParam->sName == "bNavigationRule")
					condition.iRuleType = pParam->sValue == "1";
				else if (pParam->sName == "sEvent")
					condition.sEvent = pParam->sValue;
				else if (pParam->sName == "sChainedUserEvent")
					condition.sChainedUserEvent = pParam->sValue;
				else if (pParam->sName == "sChainedObjectEvent")
					condition.sChainedObjectEvent = pParam->sValue;
				else if (pParam->sName == "userClass")
					condition.sUserClass = pParam->sValue;
				else if (pParam->sName == "userState")
					condition.sUserState = pParam->sValue;
				else if (pParam->sName == "userHelper")
					condition.sUserHelper = pParam->sValue;
				else if (pParam->sName == "iMaxAlertness")
					condition.iMaxAlertness = atoi(pParam->sValue);
				else if (pParam->sName == "objectClass")
					condition.sObjectClass = pParam->sValue;
				else if (pParam->sName == "objectState")
					condition.sObjectState = pParam->sValue;
				else if (pParam->sName == "objectHelper")
					condition.sObjectHelper = pParam->sValue;
				else if (pParam->sName == "entranceHelper")
					condition.sEntranceHelper = pParam->sValue;
				else if (pParam->sName == "exitHelper")
					condition.sExitHelper = pParam->sValue;
				else if (pParam->sName == "limitsDistanceFrom")
					condition.fDistanceFrom = atof(pParam->sValue);
				else if (pParam->sName == "limitsDistanceTo")
					condition.fDistanceTo = atof(pParam->sValue);
				else if (pParam->sName == "limitsOrientation")
					condition.fOrientationLimit = atof(pParam->sValue);
				else if (pParam->sName == "horizLimitOnly")
					condition.bHorizLimitOnly = pParam->sValue == "1";
				else if (pParam->sName == "limitsOrientationToTarget")
					condition.fOrientationToTargetLimit = atof(pParam->sValue);
				else if (pParam->sName == "delayMinimum")
					condition.fMinDelay = atof(pParam->sValue);
				else if (pParam->sName == "delayMaximum")
					condition.fMaxDelay = atof(pParam->sValue);
				else if (pParam->sName == "delayMemory")
					condition.fMemory = atof(pParam->sValue);
				else if (pParam->sName == "multipliersProximity")
					condition.fProximityFactor = atof(pParam->sValue);
				else if (pParam->sName == "multipliersOrientation")
					condition.fOrientationFactor = atof(pParam->sValue);
				else if (pParam->sName == "multipliersVisibility")
					condition.fVisibilityFactor = atof(pParam->sValue);
				else if (pParam->sName == "multipliersRandomness")
					condition.fRandomnessFactor = atof(pParam->sValue);
				else if (pParam->sName == "fLookAtOnPerc")
					condition.fLookAtOnPerc = atof(pParam->sValue);
				else if (pParam->sName == "userPreActionState")
					condition.sUserPreActionState = pParam->sValue;
				else if (pParam->sName == "objectPreActionState")
					condition.sObjectPreActionState = pParam->sValue;
				else if (pParam->sName == "actionType")
					condition.eActionType = (EActionType) atoi(pParam->sValue);
				else if (pParam->sName == "actionName")
					condition.sAction = pParam->sValue;
				else if (pParam->sName == "userPostActionState")
					condition.sUserPostActionState = pParam->sValue;
				else if (pParam->sName == "objectPostActionState")
					condition.sObjectPostActionState = pParam->sValue;
				else if (pParam->sName == "approachSpeed")
					condition.fApproachSpeed = atof(pParam->sValue);
				else if (pParam->sName == "approachStance")
					condition.iApproachStance = atoi(pParam->sValue);
				else if (pParam->sName == "animationHelper")
					condition.sAnimationHelper = pParam->sValue;
				else if (pParam->sName == "approachHelper")
					condition.sApproachHelper = pParam->sValue;
				else if (pParam->sName == "fStartRadiusTolerance")   // backward compatibility
					condition.fStartArcAngle = atof(pParam->sValue);
				else if (pParam->sName == "fStartArcAngle")
					condition.fStartArcAngle = atof(pParam->sValue);
				else if (pParam->sName == "fStartDirectionTolerance")
					condition.fDirectionTolerance = atof(pParam->sValue);
				else if (pParam->sName == "fTargetRadiusTolerance")   // backward compatibility
					condition.fStartArcAngle = atof(pParam->sValue);
				else if (pParam->sName == "fStartArcAngle")
					condition.fStartArcAngle = atof(pParam->sValue);
			}
		}
	}

	SetTemplateDefaults(condition, param->pNext, message);
}
