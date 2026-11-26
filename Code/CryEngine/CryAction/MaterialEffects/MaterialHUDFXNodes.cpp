// Copyright 2006-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "MaterialEffects.h"

#include <CryFlowGraph/IFlowBaseNode.h>

// Special node that lets a Material Effect start a Flow Graph HUD effect.
class CHUDStartFXNode : public CFlowBaseNode<eNCT_Singleton>
{
public:
	explicit CHUDStartFXNode(SActivationInfo* pActInfo) {}

	enum EInputPorts
	{
		EIP_Trigger = 0,
	};

	enum EOutputPorts
	{
		EOP_Started = 0,
		EOP_Distance,
		EOP_Param1,
		EOP_Param2,
		EOP_Intensity,
		EOP_BlendOutTime,
	};

	void GetMemoryUsage(ICrySizer* pSizer) const override
	{
		pSizer->Add(*this);
	}

	void GetConfiguration(SFlowNodeConfig& config) override
	{
		static const SInputPortConfig inputPorts[] =
		{
			InputPortConfig_Void("Start", _HELP("Triggered automatically by MaterialEffects")),
			{ 0 }
		};
		static const SOutputPortConfig outputPorts[] =
		{
			OutputPortConfig_Void("Started",        _HELP("Triggered when Effect is started.")),
			OutputPortConfig<float>("Distance",     _HELP("Distance to player")),
			OutputPortConfig<float>("Param1",       _HELP("MFX Custom Param 1")),
			OutputPortConfig<float>("Param2",       _HELP("MFX Custom Param 2")),
			OutputPortConfig<float>("Intensity",    _HELP("Dynamic value set from game code (0.0 - 1.0)")),
			OutputPortConfig<float>("BlendOutTime", _HELP("Outputs time value in seconds; request to blend out FX in that time")),
			{ 0 }
		};

		config.sDescription = _HELP("MaterialFX StartNode");
		config.pInputPorts = inputPorts;
		config.pOutputPorts = outputPorts;
		config.SetCategory(EFLN_APPROVED);
	}

	void ProcessEvent(EFlowEvent event, SActivationInfo* pActInfo) override
	{
		if (event == eFE_Activate && IsPortActive(pActInfo, EIP_Trigger))
		{
			ActivateOutput(pActInfo, EOP_Started, true);
		}
	}
};

// Special node that notifies the Material Effect manager that a HUD effect ended.
class CHUDEndFXNode : public CFlowBaseNode<eNCT_Singleton>
{
public:
	explicit CHUDEndFXNode(SActivationInfo* pActInfo) {}

	enum EInputPorts
	{
		EIP_Trigger = 0,
	};

	void GetMemoryUsage(ICrySizer* pSizer) const override
	{
		pSizer->Add(*this);
	}

	void GetConfiguration(SFlowNodeConfig& config) override
	{
		static const SInputPortConfig inputPorts[] =
		{
			InputPortConfig_Void("Trigger", _HELP("Trigger to mark end of effect.")),
			{ 0 }
		};

		config.sDescription = _HELP("MaterialFX EndNode");
		config.pInputPorts = inputPorts;
		config.pOutputPorts = nullptr;
		config.SetCategory(EFLN_APPROVED);
	}

	void ProcessEvent(EFlowEvent event, SActivationInfo* pActInfo) override
	{
		if (event != eFE_Activate || !IsPortActive(pActInfo, EIP_Trigger))
		{
			return;
		}

		CMaterialEffects* pMaterialEffects = static_cast<CMaterialEffects*>(gEnv->pGameFramework->GetIMaterialEffects());
		if (pMaterialEffects)
		{
			pMaterialEffects->NotifyFGHudEffectEnd(pActInfo->pGraph);
		}
	}
};

REGISTER_FLOW_NODE("MaterialFX:HUDStartFX", CHUDStartFXNode);
REGISTER_FLOW_NODE("MaterialFX:HUDEndFX", CHUDEndFXNode);
