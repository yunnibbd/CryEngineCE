// Copyright 2012-2021 Crytek GmbH / Crytek Group. All rights reserved.

// -------------------------------------------------------------------------
//  File name:   UIDialogs.cpp
//  Version:     v1.00
//  Created:     22/6/2012 by Paul Reindell.
//  Description:
// -------------------------------------------------------------------------
//  History:
//
////////////////////////////////////////////////////////////////////////////
#include "StdAfx.h"
#include "UIDialogs.h"
#include "UIManager.h"
#include "GameUI/IGameUIService.h"

#include <CryFlowGraph/IFlowBaseNode.h>

////////////////////////////////////////////////////////////////////////////
CUIDialogs::CUIDialogs() = default;

namespace
{
using TBusinessField = Cry::FairyGUI::SFairyGuiBusinessEventField;
using TBusinessValue = Cry::FairyGUI::SFairyGuiBusinessValue;

GameUI::IGameUIService* GetGameUIService()
{
	return g_pGame && g_pGame->GetUI() ? g_pGame->GetUI()->GetGameUIService() : nullptr;
}

TBusinessField TextField(uint64_t id, const char* value)
{
	const char* const safeValue = value ? value : "";
	return { id, TBusinessValue::Utf8(safeValue, static_cast<uint32_t>(strlen(safeValue))) };
}

const TBusinessValue* FindField(const Cry::FairyGUI::SFairyGuiBusinessEvent& event, uint64_t id)
{
	for (uint32_t i = 0; i < event.fieldCount; ++i)
	{
		if (event.pFields[i].id == id)
			return &event.pFields[i].value;
	}
	return nullptr;
}

int64_t ReadInteger(const Cry::FairyGUI::SFairyGuiBusinessEvent& event, uint64_t id, int64_t fallback = 0)
{
	const TBusinessValue* const pValue = FindField(event, id);
	if (!pValue)
		return fallback;
	if (pValue->type == Cry::FairyGUI::EFairyGuiBusinessValueType::SignedInteger)
		return pValue->signedIntegerValue;
	if (pValue->type == Cry::FairyGUI::EFairyGuiBusinessValueType::UnsignedInteger)
		return static_cast<int64_t>(pValue->unsignedIntegerValue);
	return fallback;
}

string ReadText(const Cry::FairyGUI::SFairyGuiBusinessEvent& event, uint64_t id)
{
	const TBusinessValue* const pValue = FindField(event, id);
	if (!pValue || pValue->type != Cry::FairyGUI::EFairyGuiBusinessValueType::Utf8 || !pValue->pUtf8Value)
		return string();
	return string(pValue->pUtf8Value, pValue->utf8Length);
}

void SplitActions(const char* value, string& primary, string& secondary)
{
	primary.clear();
	secondary.clear();
	if (!value)
		return;
	const char* const separator = strchr(value, '|');
	if (!separator)
	{
		primary = value;
		return;
	}
	primary.assign(value, separator);
	secondary = separator + 1;
}
}

////////////////////////////////////////////////////////////////////////////
void CUIDialogs::InitEventSystem()
{
	if (GameUI::IGameUIService* const pService = GetGameUIService())
		m_commandSubscription = pService->Subscribe(GameUI::Event::ExecuteCommand,
			GameUI::Schema::Command, &CUIDialogs::OnBusinessEvent, this);
}

////////////////////////////////////////////////////////////////////////////
void CUIDialogs::UnloadEventSystem()
{
	if (GameUI::IGameUIService* const pService = GetGameUIService())
		pService->Unsubscribe(m_commandSubscription);
	m_commandSubscription.Reset();
	CancelDialogs();
}

////////////////////////////////////////////////////////////////////////////
uint32 CUIDialogs::DisplayDialog(EDialogType type, const char* title, const char* message, const char* paramMessage, IDialogCallback* pListener)
{
	uint32 id = GetNextFreeId();
	m_dialogs[id] = pListener;
	string param1;
	string param2;
	SplitActions(paramMessage, param1, param2);

	const TBusinessField fields[] =
	{
		TextField(GameUI::Field::Name, "Dialog"),
		{ GameUI::Field::DialogId, TBusinessValue::UnsignedInteger(id) },
		{ GameUI::Field::DialogType, TBusinessValue::SignedInteger(type) },
		TextField(GameUI::Field::Title, title),
		TextField(GameUI::Field::Message, message),
		TextField(GameUI::Field::PrimaryAction, type == eDT_Input ? paramMessage : param1.c_str()),
		TextField(GameUI::Field::SecondaryAction, param2.c_str())
	};
	if (GameUI::IGameUIService* const pService = GetGameUIService())
		pService->Publish(GameUI::Event::OpenScreen, GameUI::Schema::Screen,
			fields, CRY_ARRAY_COUNT(fields));
	return id;
}

////////////////////////////////////////////////////////////////////////////
void CUIDialogs::CancelDialog(uint32 dialogId)
{
	OnDialogResult(dialogId, eDR_Canceled, "");
}

////////////////////////////////////////////////////////////////////////////
void CUIDialogs::CancelDialogs()
{
	while (!m_dialogs.empty())
		OnDialogResult(m_dialogs.begin()->first, eDR_Canceled, "");
}

////////////////////////////////////////////////////////////////////////////
// ui events
////////////////////////////////////////////////////////////////////////////
void CUIDialogs::OnDialogResult(int dialogid, int result, const char* message)
{
	TDialogs::iterator it = m_dialogs.find(dialogid);
	assert(it != m_dialogs.end());
	if (it != m_dialogs.end())
	{
		if (it->second)
			it->second->DialogCallback(it->first, EDialogResponse(result), message);

		const TBusinessField fields[] =
		{
			TextField(GameUI::Field::Name, "Dialog"),
			{ GameUI::Field::DialogId, TBusinessValue::UnsignedInteger(it->first) }
		};
		if (GameUI::IGameUIService* const pService = GetGameUIService())
			pService->Publish(GameUI::Event::CloseScreen, GameUI::Schema::Screen,
				fields, CRY_ARRAY_COUNT(fields));
		m_dialogs.erase(it);
	}
}

////////////////////////////////////////////////////////////////////////////
void CUIDialogs::OnBusinessEvent(
	const Cry::FairyGUI::SFairyGuiBusinessEvent& event, void* pUserData)
{
	CUIDialogs* const pThis = static_cast<CUIDialogs*>(pUserData);
	if (!pThis || ReadText(event, GameUI::Field::Name) != "Dialogs.Result")
		return;
	const int dialogId = static_cast<int>(ReadInteger(event, GameUI::Field::DialogId, -1));
	const int result = static_cast<int>(ReadInteger(event, GameUI::Field::Result, eDR_Canceled));
	const string message = ReadText(event, GameUI::Field::Message);
	pThis->OnDialogResult(dialogId, result, message.c_str());
}

////////////////////////////////////////////////////////////////////////////
REGISTER_UI_EVENTSYSTEM(CUIDialogs);

////////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////

class CDialogDisplayNode
	: public CFlowBaseNode<eNCT_Instanced>
	  , public IDialogCallback
{
public:
	CDialogDisplayNode(SActivationInfo* pActInfo)
		: m_bDisplayed(false)
		, m_id(~0)
	{
		m_pDialogMan = UIEvents::Get<CUIDialogs>();
	};

	virtual void GetConfiguration(SFlowNodeConfig& config)
	{
		static const SInputPortConfig inputs[] = {
			InputPortConfig_AnyType("DisplayDialog", _HELP("Displays a dialog")),
			InputPortConfig_AnyType("CancelDialog",  _HELP("Cancels the current dialog")),
			InputPortConfig<int>("Type",             0,                                              _HELP("Dialog Type"),0, _UICONFIG("enum_int:WaitDialog=0,WarningDialog=1,ErrorDialog=2,AcceptDeclineDialog=3,ConfirmDialog=4,OkayDialog=5,InputDialog=5")),
			InputPortConfig<string>("Title",         _HELP("Dialog title")),
			InputPortConfig<string>("Message",       _HELP("Dialog message")),
			InputPortConfig<string>("Param",         _HELP("Special param (e.g. for input dialog)")),
			{ 0 }
		};

		static const SOutputPortConfig outputs[] = {
			OutputPortConfig_AnyType("OnShow", _HELP("Triggers on Show")),
			OutputPortConfig<int>("OnResult",  _HELP("Returns once the dialog returns: 0=Yes/Ok/Confirm, 1=No/Cancel/Decline, 2=Canceled by system")),
			OutputPortConfig<string>("Param",  _HELP("Special param (e.g. for input dialog)")),
			{ 0 }
		};

		config.sDescription = _HELP("This node displays a dialog");
		config.pInputPorts = inputs;
		config.pOutputPorts = outputs;
		config.SetCategory(EFLN_APPROVED);
	}

	virtual void ProcessEvent(EFlowEvent event, SActivationInfo* pActInfo)
	{
		if (!m_pDialogMan)
			return;

		switch (event)
		{
		case eFE_Initialize:
			if (m_bDisplayed)
				m_pDialogMan->CancelDialog(m_id);
			m_ActInfo = *pActInfo;
			break;
		case eFE_Activate:
			if (IsPortActive(pActInfo, eI_Display))
			{
				if (m_bDisplayed)
				{
					gEnv->pLog->LogWarning("FG: Dialog is already displayed!");
					ActivateOutput(pActInfo, eO_OnShow, true);
					return;
				}
				EDialogType type = (EDialogType) GetPortInt(pActInfo, eI_Type);
				const string title = GetPortString(pActInfo, eI_Title);
				const string message = GetPortString(pActInfo, eI_Message);
				const string param = GetPortString(pActInfo, eI_Param);
				m_id = m_pDialogMan->DisplayDialog(type, title.c_str(), message.c_str(), param.c_str(), this);
				m_bDisplayed = true;
				ActivateOutput(pActInfo, eO_OnShow, true);
			}
			if (IsPortActive(pActInfo, eI_Cancel))
			{
				if (!m_bDisplayed)
				{
					gEnv->pLog->LogWarning("FG: Dialog is not displayed!");
					ActivateOutput(&m_ActInfo, eO_Param, string(""));
					ActivateOutput(&m_ActInfo, eO_Result, 2);
					return;
				}
				m_pDialogMan->CancelDialog(m_id);
			}
			break;
		}
	}

	virtual void DialogCallback(uint32 dialogId, EDialogResponse response, const char* input)
	{
		assert(m_id == dialogId && m_bDisplayed);
		ActivateOutput(&m_ActInfo, eO_Param, string(input));
		ActivateOutput(&m_ActInfo, eO_Result, (int)response);
		m_bDisplayed = false;
	}

	virtual void         GetMemoryUsage(ICrySizer* s) const { s->Add(*this); }
	virtual IFlowNodePtr Clone(SActivationInfo* pActInfo)   { return new CDialogDisplayNode(pActInfo); }

private:
	enum EInputs
	{
		eI_Display = 0,
		eI_Cancel,
		eI_Type,
		eI_Title,
		eI_Message,
		eI_Param
	};
	enum EOutputs
	{
		eO_OnShow = 0,
		eO_Result,
		eO_Param,
	};

	CUIDialogs*     m_pDialogMan;
	SActivationInfo m_ActInfo;
	bool            m_bDisplayed;
	uint32          m_id;
};
////////////////////////////////////////////////////////////////////////////
REGISTER_FLOW_NODE("UI:Functions:Dialogs:DisplayDialog", CDialogDisplayNode);
