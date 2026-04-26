#include "StdAfx.h"
#include "ManagedBridgeDispatcher.h"

CManagedBridgeDispatcher* CManagedBridgeDispatcher::Get()
{
	static CManagedBridgeDispatcher instance;
	return &instance;
}

uint32 CManagedBridgeDispatcher::AllocateToken()
{
	uint32 token = m_nextToken++;

	if (m_nextToken == 0)
	{
		m_nextToken = 1;
	}

	return token;
}

uint32 CManagedBridgeDispatcher::RegisterHandler(uint32 messageId, Handler handler, const char* szDebugName)
{
	if (!handler)
	{
		if (gEnv != nullptr && gEnv->pLog != nullptr)
		{
			gEnv->pLog->LogWarning("[ManagedBridge] RegisterHandler failed, empty handler, messageId=%u", messageId);
		}

		return 0;
	}

	CryAutoLock<CryCriticalSection> lock(m_lock);

	SHandlerEntry entry;
	entry.messageId = messageId;
	entry.token = AllocateToken();
	entry.handler = handler;
	entry.debugName = szDebugName != nullptr ? szDebugName : "";

	m_handlers[messageId].push_back(entry);

	if (gEnv != nullptr && gEnv->pLog != nullptr)
	{
		gEnv->pLog->Log("[ManagedBridge] Registered native handler id=%u token=%u name=%s", messageId, entry.token, entry.debugName.c_str());
	}

	return entry.token;
}

void CManagedBridgeDispatcher::UnregisterHandler(uint32 token)
{
	if (token == 0)
	{
		return;
	}

	CryAutoLock<CryCriticalSection> lock(m_lock);

	for (auto it = m_handlers.begin(); it != m_handlers.end(); )
	{
		std::vector<SHandlerEntry>& handlers = it->second;

		handlers.erase(
			std::remove_if(handlers.begin(), handlers.end(), [token](const SHandlerEntry& entry)
				{
					return entry.token == token;
				}),
			handlers.end());

		if (handlers.empty())
		{
			it = m_handlers.erase(it);
		}
		else
		{
			++it;
		}
	}
}

void CManagedBridgeDispatcher::UnregisterHandlersForMessage(uint32 messageId)
{
	CryAutoLock<CryCriticalSection> lock(m_lock);
	m_handlers.erase(messageId);
}

void CManagedBridgeDispatcher::Clear()
{
	CryAutoLock<CryCriticalSection> lock(m_lock);
	m_handlers.clear();
	m_nextToken = 1;
}

bool CManagedBridgeDispatcher::Dispatch(uint32 messageId, const char* szPayload)
{
	std::vector<SHandlerEntry> handlers;

	{
		CryAutoLock<CryCriticalSection> lock(m_lock);

		auto it = m_handlers.find(messageId);
		if (it != m_handlers.end())
		{
			handlers = it->second;
		}
	}

	if (handlers.empty())
	{
		if (gEnv != nullptr && gEnv->pLog != nullptr)
		{
			gEnv->pLog->LogWarning("[ManagedBridge] No native handler for messageId=%u, payload=%s", messageId, szPayload != nullptr ? szPayload : "");
		}

		return false;
	}

	const char* safePayload = szPayload != nullptr ? szPayload : "";

	for (const SHandlerEntry& entry : handlers)
	{
		if (entry.handler)
		{
			entry.handler(safePayload);
		}
	}

	return true;
}