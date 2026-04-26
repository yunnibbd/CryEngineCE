#pragma once

#include <functional>
#include "MonoRuntime.h"
#include "NativeToManagedInterfaces/IMonoNativeToManagedInterface.h"

class CManagedBridgeInterface final : public IMonoNativeToManagedInterface
{
public:
	virtual const char* GetClassName() const override { return "NativeBridge"; }
	virtual void RegisterFunctions(std::function<void(const void* pMethod, const char* methodName)> func) override;
};

namespace ManagedBridge
{
	// C++ -> C#，可以在任意地方调用，实际派发放到 MonoRuntime::Update 里
	void SendToManaged(uint messageId, const char* szPayload);

	// 在主线程 MonoRuntime::Update 里调用
	void FlushToManaged();
}