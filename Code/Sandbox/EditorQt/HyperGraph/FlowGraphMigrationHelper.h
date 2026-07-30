// Copyright 2006-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include "IHyperGraph.h"

#include <CryScriptSystem/IScriptSystem.h>
#include <map>

class CFlowGraphMigrationHelper
{
public:
	struct NodeEntry;
	// Condition interface
	struct ICondition : public _i_reference_target_t
	{
		// is the Condition fulfilled?
		virtual bool Fulfilled(XmlNodeRef node, NodeEntry& entry) = 0;
	};
	typedef _smart_ptr<ICondition>     IConditionPtr;
	typedef std::vector<IConditionPtr> ConditionVector;

	struct PortEntry
	{
		PortEntry() : transformFunc(0), bRemapValue(false), bIsOutput(false) {}
		string          newName;
		HSCRIPTFUNCTION transformFunc;
		bool            bRemapValue;
		bool            bIsOutput;
	};
	typedef std::map<string, PortEntry, stl::less_stricmp<string>> PortMappings;
	typedef std::map<string, string, stl::less_stricmp<string>>    InputValues;

	struct NodeEntry
	{
		string          newName;
		ConditionVector conditions;
		PortMappings    inputPortMappings;
		PortMappings    outputPortMappings;
		InputValues     inputValues;
	};
	typedef std::map<string, NodeEntry, stl::less_stricmp<string>> NodeMappings;

	struct ReportEntry
	{
		HyperNodeID nodeId;
		string      description;
	};

public:
	CFlowGraphMigrationHelper();
	~CFlowGraphMigrationHelper();

	// Substitute (and alter) the node
	// node must be a Graph XML node
	// returns true if something changed, false otherwise
	bool Substitute(XmlNodeRef node);

	// Get the substitution report
	const std::vector<ReportEntry>& GetReport() const;

protected:
	bool LoadSubstitutions();
	void AddEntry(XmlNodeRef node);
	bool EvalConditions(XmlNodeRef node, NodeEntry& entry);
	void ReleaseLUAFuncs();

protected:
	bool                         m_bLoaded;
	bool                         m_bInitialized;
	NodeMappings                 m_nodeMappings;
	std::vector<ReportEntry>     m_report;
	std::vector<HSCRIPTFUNCTION> m_transformFuncs;
};
