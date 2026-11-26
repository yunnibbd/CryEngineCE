// Copyright 2012-2021 Crytek GmbH / Crytek Group. All rights reserved.

// -------------------------------------------------------------------------
//  File name:   FlowWeaponCustomizationNodes.h
//  Version:     v1.00
//  Created:     03/05/2012 by Michiel Meesters.
//  Description:
// -------------------------------------------------------------------------
//  History:
//
////////////////////////////////////////////////////////////////////////////

#pragma once

#include "Nodes/FlowGameSDKBaseNode.h"

//--------------------------------------------------------------------------------------------
class CUIInventoryNode : public CFlowGameSDKBaseNode<eNCT_Instanced>
{
public:
	CUIInventoryNode(SActivationInfo* pActInfo);
	~CUIInventoryNode();

	virtual void GetConfiguration(SFlowNodeConfig& config);
	virtual void ProcessEvent(EFlowEvent event, SActivationInfo* pActInfo);
	virtual void GetMemoryUsage(ICrySizer* s) const { s->Add(*this); }

	IFlowNodePtr Clone(SActivationInfo* pActInfo)
	{
		return new CUIInventoryNode(pActInfo);
	}

private:
	enum EInputs
	{
		eI_Call = 0,
	};

	enum EOutputs
	{
		eO_OnCall = 0,
		eO_Args,
	};
};

//--------------------------------------------------------------------------------------------
class CUIGetEquippedAccessoriesNode : public CFlowGameSDKBaseNode<eNCT_Instanced>
{
public:
	CUIGetEquippedAccessoriesNode(SActivationInfo* pActInfo) {};
	~CUIGetEquippedAccessoriesNode();

	virtual void GetConfiguration(SFlowNodeConfig& config);
	virtual void ProcessEvent(EFlowEvent event, SActivationInfo* pActInfo);
	virtual void GetMemoryUsage(ICrySizer* s) const { s->Add(*this); }

	IFlowNodePtr Clone(SActivationInfo* pActInfo)
	{
		return new CUIGetEquippedAccessoriesNode(pActInfo);
	}

private:
	enum EInputs
	{
		eI_Call = 0,
		eI_Weapon,
	};

	enum EOutputs
	{
		eO_OnCall = 0,
		eO_Args,
	};
};

//--------------------------------------------------------------------------------------------
class CUIGetCompatibleAccessoriesNode : public CFlowGameSDKBaseNode<eNCT_Instanced>
{
public:
	CUIGetCompatibleAccessoriesNode(SActivationInfo* pActInfo) {};
	~CUIGetCompatibleAccessoriesNode();

	virtual void GetConfiguration(SFlowNodeConfig& config);
	virtual void ProcessEvent(EFlowEvent event, SActivationInfo* pActInfo);
	virtual void GetMemoryUsage(ICrySizer* s) const { s->Add(*this); }

	IFlowNodePtr Clone(SActivationInfo* pActInfo)
	{
		return new CUIGetCompatibleAccessoriesNode(pActInfo);
	}
private:
	enum EInputs
	{
		eI_Call = 0,
		eI_Weapon,
	};

	enum EOutputs
	{
		eO_OnCall = 0,
		eO_Args,
	};
};

//--------------------------------------------------------------------------------------------
class CUICheckAccessoryState : public CFlowGameSDKBaseNode<eNCT_Instanced>
{
public:
	CUICheckAccessoryState(SActivationInfo* pActInfo) {};
	~CUICheckAccessoryState();

	virtual void GetConfiguration(SFlowNodeConfig& config);
	virtual void ProcessEvent(EFlowEvent event, SActivationInfo* pActInfo);
	virtual void GetMemoryUsage(ICrySizer* s) const { s->Add(*this); }

	IFlowNodePtr Clone(SActivationInfo* pActInfo)
	{
		return new CUICheckAccessoryState(pActInfo);
	}
private:
	enum EInputs
	{
		eI_Call = 0,
		eI_Accessory,
		eI_Weapon,
	};

	enum EOutputs
	{
		eO_Equipped = 0,
		eO_InInventory,
		eO_DontHave,
	};
};

//--------------------------------------------------------------------------------------------
class CSetEquipmentLoadoutNode : public CFlowGameSDKBaseNode<eNCT_Instanced>
{
public:
	CSetEquipmentLoadoutNode(SActivationInfo* pActInfo) {};
	~CSetEquipmentLoadoutNode() {};

	virtual void GetConfiguration(SFlowNodeConfig& config);
	virtual void ProcessEvent(EFlowEvent event, SActivationInfo* pActInfo);
	virtual void GetMemoryUsage(ICrySizer* s) const { s->Add(*this); }

	IFlowNodePtr Clone(SActivationInfo* pActInfo)
	{
		return new CSetEquipmentLoadoutNode(pActInfo);
	}
private:
	enum EInputs
	{
		eI_Set = 0,
		eI_EquipLoadout,
	};

	enum EOutputs
	{
	};
};
