#include "StdAfx.h"
#include "Bridge.h"

#include "Wrappers/MonoDomain.h"
#include "Wrappers/MonoClass.h"
#include "Wrappers/MonoMethod.h"
#include "Wrappers/MonoString.h"
#include "ManagedBridgeDispatcher.h"

struct SQueuedManagedMessage
{
	uint32 messageId;
	string payload;
};

static CryCriticalSection g_bridgeLock;
static std::vector<SQueuedManagedMessage> g_toManagedMessages;

// C# -> C++
static void SendToNative(uint32 messageId, MonoInternals::MonoString* pPayload)
{
	const char* szPayload = "";

	std::shared_ptr<CMonoString> pPayloadString;
	if (pPayload != nullptr)
	{
		pPayloadString = CMonoDomain::CreateString(pPayload);
		szPayload = pPayloadString->GetString();
	}

	CManagedBridgeDispatcher::Get()->Dispatch(messageId, szPayload);
}

void CManagedBridgeInterface::RegisterFunctions(std::function<void(const void* pMethod, const char* methodName)> func)
{
	func(SendToNative, "SendToNative");
}

namespace ManagedBridge
{
static void DispatchToManagedNow(uint32 messageId, const char* szPayload)
{
	CMonoRuntime* pMonoRuntime = GetMonoRuntime();
	if (pMonoRuntime == nullptr || pMonoRuntime->GetCryCoreLibrary() == nullptr)
	{
		return;
	}

	CMonoClass* pBridgeClass = pMonoRuntime->GetCryCoreLibrary()->GetClass("CryEngine", "ManagedBridge");
	if (pBridgeClass == nullptr)
	{
		gEnv->pLog->LogWarning("[ManagedBridge] Cannot find CryEngine.ManagedBridge");
		return;
	}

	std::shared_ptr<CMonoMethod> pMethod = pBridgeClass->FindMethod("DispatchFromNative", 2).lock();
	if (pMethod == nullptr)
	{
		gEnv->pLog->LogWarning("[ManagedBridge] Cannot find ManagedBridge.DispatchFromNative");
		return;
	}

	std::shared_ptr<CMonoString> pMonoPayload = pMonoRuntime->GetActiveDomain()->CreateString(szPayload != nullptr ? szPayload : "");

	void* args[2];
	args[0] = &messageId;
	args[1] = pMonoPayload->GetManagedObject();

	pMethod->Invoke(nullptr, args);
}

void SendToManaged(uint32 messageId, const char* szPayload)
{
	CryAutoLock<CryCriticalSection> lock(g_bridgeLock);

	SQueuedManagedMessage msg;
	msg.messageId = messageId;
	msg.payload = szPayload != nullptr ? szPayload : "";
	g_toManagedMessages.push_back(msg);
}

void FlushToManaged()
{
	std::vector<SQueuedManagedMessage> messages;

	{
		CryAutoLock<CryCriticalSection> lock(g_bridgeLock);
		messages.swap(g_toManagedMessages);
	}

	for (const SQueuedManagedMessage& msg : messages)
	{
		DispatchToManagedNow(msg.messageId, msg.payload.c_str());
	}
}

}