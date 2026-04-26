#pragma once

#include <CryCore/Platform/platform.h>
#include <CryThreading/CryThread.h>
#include <CryMono/IManagedBridgeDispatcher.h>

#include <functional>
#include <map>
#include <vector>
#include <algorithm>

class CManagedBridgeDispatcher : public IManagedBridgeDispatcher
{
public:

	static CManagedBridgeDispatcher* Get();

	virtual uint32 RegisterHandler(uint32 messageId, Handler handler, const char* szDebugName = nullptr) override;

	virtual void UnregisterHandler(uint32 token) override;

	virtual void UnregisterHandlersForMessage(uint32 messageId) override;

	void Clear();

	bool Dispatch(uint32 messageId, const char* szPayload);

private:
	CManagedBridgeDispatcher() = default;
	CManagedBridgeDispatcher(const CManagedBridgeDispatcher&) = delete;
	CManagedBridgeDispatcher& operator=(const CManagedBridgeDispatcher&) = delete;

	struct SHandlerEntry
	{
		uint32 messageId = 0;
		uint32 token = 0;
		Handler handler;
		string debugName;
	};

	uint32 AllocateToken();

private:
	CryCriticalSection m_lock;
	uint32 m_nextToken = 1;
	std::map<uint32, std::vector<SHandlerEntry>> m_handlers;
};