#pragma once

#include "../CryCore/BaseTypes.h"

#include <functional>
#include <map>
#include <vector>
#include <algorithm>

class IManagedBridgeDispatcher
{
public:
	using Handler = std::function<void(const char* szPayload)>;

	virtual uint32 RegisterHandler(uint32 messageId, Handler handler, const char* szDebugName = nullptr) = 0;

	virtual void UnregisterHandler(uint32 token) = 0;

	virtual void UnregisterHandlersForMessage(uint32 messageId) = 0;
};