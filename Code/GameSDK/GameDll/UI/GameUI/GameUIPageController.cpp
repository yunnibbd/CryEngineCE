#include "StdAfx.h"
#include "GameUIPageController.h"
#include "GameUIService.h"

#include <CryFairyGUI/Interface/IFairyGuiObject.h>
#include <CryFairyGUI/Interface/IFairyGuiSystem.h>

#include <algorithm>
#include <cstdio>
#include <cstring>

namespace GameUI
{
namespace
{
using TValue = Cry::FairyGUI::SFairyGuiBusinessValue;
using TField = Cry::FairyGUI::SFairyGuiBusinessEventField;

struct SFieldDefinition
{
	const char* token;
	uint64_t id;
};

#define GAME_UI_FIELD(name) { #name, Field::name }
constexpr SFieldDefinition FieldDefinitions[] =
{
	GAME_UI_FIELD(Value), GAME_UI_FIELD(Context), GAME_UI_FIELD(EntityId),
	GAME_UI_FIELD(UserId), GAME_UI_FIELD(Enabled), GAME_UI_FIELD(ActivationMode),
	GAME_UI_FIELD(Amount), GAME_UI_FIELD(RelatedEntityId), GAME_UI_FIELD(Kills),
	GAME_UI_FIELD(Deaths), GAME_UI_FIELD(TeamFaction), GAME_UI_FIELD(DialogId),
	GAME_UI_FIELD(DialogType), GAME_UI_FIELD(Title), GAME_UI_FIELD(Message),
	GAME_UI_FIELD(PrimaryAction), GAME_UI_FIELD(SecondaryAction), GAME_UI_FIELD(Result),
	GAME_UI_FIELD(ResourceName), GAME_UI_FIELD(EntityClass), GAME_UI_FIELD(Material),
	GAME_UI_FIELD(Offset), GAME_UI_FIELD(Index), GAME_UI_FIELD(Speed),
	GAME_UI_FIELD(Scale), GAME_UI_FIELD(AttachedToCamera), GAME_UI_FIELD(LevelName),
	GAME_UI_FIELD(Server), GAME_UI_FIELD(GameRules), GAME_UI_FIELD(Resume),
	GAME_UI_FIELD(ServerId), GAME_UI_FIELD(PlayerName), GAME_UI_FIELD(PlayerId),
	GAME_UI_FIELD(ContainerId), GAME_UI_FIELD(FriendIndex), GAME_UI_FIELD(LeaderboardId),
	GAME_UI_FIELD(Mode), GAME_UI_FIELD(EntryCount), GAME_UI_FIELD(MapPath),
	GAME_UI_FIELD(Lan), GAME_UI_FIELD(Muted), GAME_UI_FIELD(TrophyId),
	GAME_UI_FIELD(Columns), GAME_UI_FIELD(StatName), GAME_UI_FIELD(StatValue),
	GAME_UI_FIELD(ColumnCount), GAME_UI_FIELD(TextureName), GAME_UI_FIELD(TargetPath),
	GAME_UI_FIELD(ResolutionIndex), GAME_UI_FIELD(Width), GAME_UI_FIELD(Height),
	GAME_UI_FIELD(Fullscreen), GAME_UI_FIELD(GraphicsQuality), GAME_UI_FIELD(MusicVolume),
	GAME_UI_FIELD(SfxVolume), GAME_UI_FIELD(VideoVolume), GAME_UI_FIELD(Sensitivity),
	GAME_UI_FIELD(InvertMouse), GAME_UI_FIELD(InvertController), GAME_UI_FIELD(LevelPath),
	GAME_UI_FIELD(Complete)
};
#undef GAME_UI_FIELD

const SFieldDefinition* FindFieldByToken(const std::string& token)
{
	for (const SFieldDefinition& definition : FieldDefinitions)
	{
		if (token == definition.token)
			return &definition;
	}
	return nullptr;
}

const TValue* FindValue(const Cry::FairyGUI::SFairyGuiBusinessEvent& event,
	uint64_t id)
{
	for (uint32_t i = 0; i < event.fieldCount; ++i)
	{
		if (event.pFields[i].id == id)
			return &event.pFields[i].value;
	}
	return nullptr;
}

std::string ReadText(const TValue* pValue)
{
	if (pValue == nullptr || pValue->type != Cry::FairyGUI::EFairyGuiBusinessValueType::Utf8
		|| pValue->pUtf8Value == nullptr)
		return {};
	return std::string(pValue->pUtf8Value, pValue->utf8Length);
}

double ReadNumber(const TValue& value)
{
	switch (value.type)
	{
	case Cry::FairyGUI::EFairyGuiBusinessValueType::Boolean:
		return value.booleanValue ? 1.0 : 0.0;
	case Cry::FairyGUI::EFairyGuiBusinessValueType::SignedInteger:
		return static_cast<double>(value.signedIntegerValue);
	case Cry::FairyGUI::EFairyGuiBusinessValueType::UnsignedInteger:
		return static_cast<double>(value.unsignedIntegerValue);
	case Cry::FairyGUI::EFairyGuiBusinessValueType::Number:
		return value.numberValue;
	default:
		return 0.0;
	}
}

bool ReadBoolean(const TValue& value)
{
	return value.type == Cry::FairyGUI::EFairyGuiBusinessValueType::Boolean
		? value.booleanValue : ReadNumber(value) != 0.0;
}

std::string CommandFromObjectName(const char* pName)
{
	if (pName == nullptr || strncmp(pName, "cmd_", 4) != 0)
		return {};
	std::string result(pName + 4);
	std::replace(result.begin(), result.end(), '_', '.');
	return result;
}

bool ParseBindingName(const char* pName, std::string& outMode,
	std::string& outEventName, std::string& outFieldToken)
{
	if (pName == nullptr)
		return false;
	const char* prefixes[] = { "bindtext_", "bindnumber_", "bindbool_", "bindvisible_", "bindicon_" };
	const char* modes[] = { "text", "number", "bool", "visible", "icon" };
	const char* pBody = nullptr;
	for (size_t i = 0; i < CRY_ARRAY_COUNT(prefixes); ++i)
	{
		const size_t length = strlen(prefixes[i]);
		if (strncmp(pName, prefixes[i], length) == 0)
		{
			outMode = modes[i];
			pBody = pName + length;
			break;
		}
	}
	if (pBody == nullptr)
		return false;

	const std::string body(pBody);
	const size_t split = body.find_last_of('_');
	if (split == std::string::npos || split == 0 || split + 1 >= body.length())
		return false;
	outEventName = body.substr(0, split);
	std::replace(outEventName.begin(), outEventName.end(), '_', '.');
	outFieldToken = body.substr(split + 1);
	return FindFieldByToken(outFieldToken) != nullptr;
}

std::string FormatValue(const TValue& value)
{
	if (value.type == Cry::FairyGUI::EFairyGuiBusinessValueType::Utf8)
		return ReadText(&value);
	char buffer[64] = {};
	if (value.type == Cry::FairyGUI::EFairyGuiBusinessValueType::Boolean)
		return value.booleanValue ? "true" : "false";
	if (value.type == Cry::FairyGUI::EFairyGuiBusinessValueType::SignedInteger)
		cry_sprintf(buffer, "%lld", static_cast<long long>(value.signedIntegerValue));
	else if (value.type == Cry::FairyGUI::EFairyGuiBusinessValueType::UnsignedInteger)
		cry_sprintf(buffer, "%llu", static_cast<unsigned long long>(value.unsignedIntegerValue));
	else
		cry_sprintf(buffer, "%.3f", ReadNumber(value));
	return buffer;
}

struct SOwnedArgument
{
	uint64_t id = 0;
	TValue value;
	std::string text;
};

void CollectArguments(Cry::FairyGUI::IFairyGuiSystem& runtime,
	Cry::FairyGUI::SFairyGuiObjectHandle object,
	std::vector<SOwnedArgument>& output)
{
	Cry::FairyGUI::IFairyGuiObject* const pObject = runtime.ResolveObject(object);
	if (pObject == nullptr)
		return;
	for (uint32_t i = 0; i < pObject->GetChildCount(); ++i)
	{
		const Cry::FairyGUI::SFairyGuiObjectHandle child = pObject->GetChildAt(i);
		Cry::FairyGUI::IFairyGuiObject* const pChild = runtime.ResolveObject(child);
		if (pChild == nullptr)
			continue;
		const char* const pName = pChild->GetName();
		const char* pToken = nullptr;
		enum class EKind { None, Text, Number, Boolean } kind = EKind::None;
		if (pName != nullptr && strncmp(pName, "argtext_", 8) == 0)
		{
			pToken = pName + 8;
			kind = EKind::Text;
		}
		else if (pName != nullptr && strncmp(pName, "argnumber_", 10) == 0)
		{
			pToken = pName + 10;
			kind = EKind::Number;
		}
		else if (pName != nullptr && strncmp(pName, "argbool_", 8) == 0)
		{
			pToken = pName + 8;
			kind = EKind::Boolean;
		}

		const SFieldDefinition* const pField = pToken != nullptr
			? FindFieldByToken(pToken) : nullptr;
		if (pField != nullptr)
		{
			SOwnedArgument argument;
			argument.id = pField->id;
			if (kind == EKind::Text)
			{
				argument.text = pChild->GetTextValue() != nullptr ? pChild->GetTextValue() : "";
			}
			else if (kind == EKind::Boolean)
			{
				argument.value = TValue::Boolean(pChild->GetNumericValue() != 0.0);
			}
			else
			{
				argument.value = TValue::Number(pChild->GetNumericValue());
			}
			output.push_back(argument);
		}
		CollectArguments(runtime, child, output);
	}
}
}

CGameUIPageController::CGameUIPageController(CGameUIService& service,
	Cry::FairyGUI::SFairyGuiObjectHandle screen, const char* screenName)
	: m_service(service)
	, m_screen(screen)
	, m_screenName(screenName != nullptr ? screenName : "")
{
}

CGameUIPageController::~CGameUIPageController()
{
	for (Cry::FairyGUI::SFairyGuiEventSubscriptionHandle subscription : m_subscriptions)
		m_service.Unsubscribe(subscription);
	if (Cry::FairyGUI::IFairyGuiSystem* const pRuntime = m_service.GetRuntime())
	{
		for (const std::unique_ptr<SClickBinding>& binding : m_clickBindings)
		{
			if (Cry::FairyGUI::IFairyGuiObject* const pObject =
				pRuntime->ResolveObject(binding->object))
			{
				pObject->RemoveEventListener(binding->listener);
			}
		}
	}
}

bool CGameUIPageController::Initialize()
{
	Cry::FairyGUI::IFairyGuiSystem* const pRuntime = m_service.GetRuntime();
	if (pRuntime == nullptr || pRuntime->ResolveObject(m_screen) == nullptr)
		return false;

	Discover(m_screen);
	const Cry::FairyGUI::SFairyGuiBusinessEventType eventTypes[] =
	{
		Event::GameStateChanged, Event::SettingsChanged, Event::LobbyChanged,
		Event::HudChanged, Event::InputChanged
	};
	const Cry::FairyGUI::SFairyGuiBusinessEventSchema schemas[] =
	{
		Schema::State, Schema::State, Schema::State, Schema::Property, Schema::Command
	};
	for (size_t i = 0; i < CRY_ARRAY_COUNT(eventTypes); ++i)
	{
		const Cry::FairyGUI::SFairyGuiEventSubscriptionHandle subscription =
			m_service.Subscribe(eventTypes[i], schemas[i], &CGameUIPageController::OnState, this);
		if (subscription.IsValid())
			m_subscriptions.push_back(subscription);
	}
	RequestInitialState();
	return true;
}

void CGameUIPageController::Discover(Cry::FairyGUI::SFairyGuiObjectHandle object)
{
	Cry::FairyGUI::IFairyGuiSystem* const pRuntime = m_service.GetRuntime();
	Cry::FairyGUI::IFairyGuiObject* const pObject = pRuntime != nullptr
		? pRuntime->ResolveObject(object) : nullptr;
	if (pObject == nullptr)
		return;

	const std::string command = CommandFromObjectName(pObject->GetName());
	if (!command.empty())
	{
		std::unique_ptr<SClickBinding> binding(new SClickBinding());
		binding->pOwner = this;
		binding->object = object;
		binding->command = command;
		binding->listener = pObject->AddEventListener(
			Cry::FairyGUI::EFairyGuiEventId::Click,
			&CGameUIPageController::OnClick, binding.get());
		if (binding->listener.IsValid())
			m_clickBindings.push_back(std::move(binding));
	}
	for (uint32_t i = 0; i < pObject->GetChildCount(); ++i)
		Discover(pObject->GetChildAt(i));
}

void CGameUIPageController::Execute(const SClickBinding& binding)
{
	Cry::FairyGUI::IFairyGuiSystem* const pRuntime = m_service.GetRuntime();
	if (pRuntime == nullptr)
		return;

	std::vector<SOwnedArgument> arguments;
	CollectArguments(*pRuntime, binding.object, arguments);
	std::vector<TField> fields;
	fields.reserve(arguments.size() + 1);
	fields.push_back({ Field::Name,
		TValue::Utf8(binding.command.c_str(), static_cast<uint32_t>(binding.command.length())) });
	for (SOwnedArgument& argument : arguments)
	{
		if (!argument.text.empty())
		{
			argument.value = TValue::Utf8(argument.text.c_str(),
				static_cast<uint32_t>(argument.text.length()));
		}
		fields.push_back({ argument.id, argument.value });
	}
	m_service.Publish(Event::ExecuteCommand, Schema::Command,
		fields.data(), static_cast<uint32_t>(fields.size()), binding.object);
}

void CGameUIPageController::ApplyState(
	const Cry::FairyGUI::SFairyGuiBusinessEvent& event)
{
	const std::string eventName = ReadText(FindValue(event, Field::Name));
	if (eventName.empty())
		return;
	Cry::FairyGUI::IFairyGuiSystem* const pRuntime = m_service.GetRuntime();
	if (pRuntime == nullptr)
		return;

	std::vector<Cry::FairyGUI::SFairyGuiObjectHandle> pending;
	pending.push_back(m_screen);
	while (!pending.empty())
	{
		const Cry::FairyGUI::SFairyGuiObjectHandle handle = pending.back();
		pending.pop_back();
		Cry::FairyGUI::IFairyGuiObject* const pObject = pRuntime->ResolveObject(handle);
		if (pObject == nullptr)
			continue;

		std::string mode;
		std::string boundEvent;
		std::string fieldToken;
		if (ParseBindingName(pObject->GetName(), mode, boundEvent, fieldToken)
			&& boundEvent == eventName)
		{
			const SFieldDefinition* const pField = FindFieldByToken(fieldToken);
			const TValue* const pValue = pField != nullptr ? FindValue(event, pField->id) : nullptr;
			if (pValue != nullptr)
			{
				if (mode == "text") pObject->SetText(FormatValue(*pValue).c_str());
				else if (mode == "number") pObject->SetNumericValue(ReadNumber(*pValue));
				else if (mode == "bool") pObject->SetSelected(ReadBoolean(*pValue));
				else if (mode == "visible") pObject->SetVisible(ReadBoolean(*pValue));
				else if (mode == "icon") pObject->SetIcon(ReadText(pValue).c_str());
			}
		}

		for (uint32_t i = 0; i < pObject->GetChildCount(); ++i)
			pending.push_back(pObject->GetChildAt(i));
	}
}

void CGameUIPageController::RequestInitialState()
{
	if (m_screenName != "FrontEnd" && m_screenName != "InGameMenu")
		return;
	const char* commands[] =
	{
		"Settings.GetGraphics", "Settings.GetSound", "Settings.GetGame"
	};
	for (const char* command : commands)
	{
		const TField field = { Field::Name,
			TValue::Utf8(command, static_cast<uint32_t>(strlen(command))) };
		m_service.Publish(Event::ExecuteCommand, Schema::Command, &field, 1, m_screen);
	}
}

void CGameUIPageController::OnClick(Cry::FairyGUI::SFairyGuiEvent& event,
	void* pUserData)
{
	(void)event;
	SClickBinding* const pBinding = static_cast<SClickBinding*>(pUserData);
	if (pBinding != nullptr && pBinding->pOwner != nullptr)
		pBinding->pOwner->Execute(*pBinding);
}

void CGameUIPageController::OnState(
	const Cry::FairyGUI::SFairyGuiBusinessEvent& event, void* pUserData)
{
	CGameUIPageController* const pThis = static_cast<CGameUIPageController*>(pUserData);
	if (pThis != nullptr)
		pThis->ApplyState(event);
}
}
