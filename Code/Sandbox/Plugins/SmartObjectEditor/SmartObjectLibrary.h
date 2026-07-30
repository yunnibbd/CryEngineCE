// Copyright 2005-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include <list>
#include <set>
#include <vector>

#include <CryAISystem/IAISystem.h>
#include <CryString/CryString.h>
#include <IEditor.h>

using SetStrings = std::set<string>;
using SmartObjectConditions = std::list<SmartObjectCondition>;

class CSmartObjectsEditorDialog;

class CSOLibrary final : public IEditorNotifyListener
{
private:
	friend class CSmartObjectsEditorDialog;

	static bool SaveToFile(const char* sFileName);
	static bool LoadFromFile(const char* sFileName);

protected:
	~CSOLibrary();

public:
	static void Reload();
	static void InvalidateSOEntities();

	static void String2Classes(const string& sClass, SetStrings& classes);

	struct CHelperData
	{
		string className;
		QuatT  qt;
		string name;
		string description;
	};
	using VectorHelperData = std::vector<CHelperData>;

	struct CEventData
	{
		string name;
		string description;
	};
	using VectorEventData = std::vector<CEventData>;

	struct CStateData
	{
		string name;
		string description;
		string location;
	};
	using VectorStateData = std::vector<CStateData>;

	struct CClassTemplateData
	{
		string name;

		struct CTemplateHelper
		{
			string name;
			QuatT  qt;
			float  radius;
			bool   project;
		};
		using TTemplateHelpers = std::vector<CTemplateHelper>;

		string           model;
		TTemplateHelpers helpers;
	};
	using VectorClassTemplateData = std::vector<CClassTemplateData>;

	struct CClassData
	{
		string                    name;
		string                    description;
		string                    location;
		string                    templateName;
		const CClassTemplateData* pClassTemplateData;
	};
	using VectorClassData = std::vector<CClassData>;

protected:
	void OnEditorNotifyEvent(EEditorNotifyEvent event) override;

	static CClassTemplateData* AddClassTemplate(const char* name);
	static void                LoadClassTemplates();

	static SmartObjectConditions   m_Conditions;
	static VectorHelperData        m_vHelpers;
	static VectorEventData         m_vEvents;
	static VectorStateData         m_vStates;
	static VectorClassTemplateData m_vClassTemplates;
	static VectorClassData         m_vClasses;

	static int         m_iNumEditors;
	static CSOLibrary* m_pInstance;

	static bool m_bSaveNeeded;
	static bool m_bLoadNeeded;

public:
	static bool StartEditing();

	static SmartObjectConditions&   GetConditions()     { if (m_bLoadNeeded) Load(); return m_Conditions; }
	static VectorHelperData&        GetHelpers()        { if (m_bLoadNeeded) Load(); return m_vHelpers; }
	static VectorEventData&         GetEvents()         { if (m_bLoadNeeded) Load(); return m_vEvents; }
	static VectorStateData&         GetStates()         { if (m_bLoadNeeded) Load(); return m_vStates; }
	static VectorClassTemplateData& GetClassTemplates() { if (m_bLoadNeeded) Load(); return m_vClassTemplates; }
	static VectorClassData&         GetClasses()        { if (m_bLoadNeeded) Load(); return m_vClasses; }

	static bool Load();
	static bool Save();

	static VectorHelperData::iterator FindHelper(const char* className, const char* helperName);
	static VectorHelperData::iterator HelpersUpperBound(const char* className);
	static VectorHelperData::iterator HelpersLowerBound(const char* className);

	static void                      AddEvent(const char* name, const char* description);
	static VectorEventData::iterator FindEvent(const char* name);

	static void                      AddState(const char* name, const char* description, const char* location);
	static void                      AddAllStates(const string& sStates);
	static VectorStateData::iterator FindState(const char* name);

	static const CClassTemplateData* FindClassTemplate(const char* name);

	static void                      AddClass(const char* name, const char* description, const char* location, const char* templateName);
	static VectorClassData::iterator FindClass(const char* name);
};
