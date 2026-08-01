#pragma once

#include "ResourceHandle.h"
#include "ResourceState.h"
#include "../Foundation/PlatformServices.h"

#include <functional>
#include <memory>
#include <string>

namespace Cry::FairyGUI
{
class CAsyncLoadQueue
{
public:
	using FWork = std::function<bool(std::string& outError)>;
	using FCompletion = std::function<void(EResourceState state, const std::string& error)>;

	explicit CAsyncLoadQueue(IJobDispatcher* pDispatcher = nullptr);
	~CAsyncLoadQueue();

	FResourceOwnerHandle RegisterOwner();
	void InvalidateOwner(FResourceOwnerHandle owner);
	FResourceRequestHandle Queue(FResourceOwnerHandle owner, FWork work, FCompletion completion);
	void Cancel(FResourceRequestHandle request);
	void ReleaseRequest(FResourceRequestHandle request);
	EResourceState GetState(FResourceRequestHandle request) const;
	size_t PendingCount() const;
	void Shutdown();

private:
	struct FSharedState;
	std::shared_ptr<FSharedState> m_state;
};
}
