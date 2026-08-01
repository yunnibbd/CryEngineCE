#include "AsyncLoadQueue.h"

#include <mutex>
#include <unordered_map>
#include <utility>

namespace Cry::FairyGUI
{
namespace
{
uint64_t Key(uint32_t index, uint32_t generation)
{
	return (static_cast<uint64_t>(generation) << 32) | index;
}
}

struct CAsyncLoadQueue::FSharedState
{
	struct FRequest
	{
		FResourceOwnerHandle owner;
		EResourceState state = EResourceState::Queued;
		std::string error;
		FCompletion completion;
	};

	mutable std::mutex mutex;
	IJobDispatcher* pDispatcher = nullptr;
	std::unordered_map<uint32_t, uint32_t> owners;
	std::unordered_map<uint64_t, FRequest> requests;
	uint32_t nextOwner = 1;
	uint32_t nextRequest = 1;
	bool accepting = true;
};

CAsyncLoadQueue::CAsyncLoadQueue(IJobDispatcher* pDispatcher)
	: m_state(std::make_shared<FSharedState>())
{
	m_state->pDispatcher = pDispatcher;
}

CAsyncLoadQueue::~CAsyncLoadQueue()
{
	Shutdown();
}

FResourceOwnerHandle CAsyncLoadQueue::RegisterOwner()
{
	std::lock_guard<std::mutex> lock(m_state->mutex);
	if (!m_state->accepting) return {};
	const uint32_t index = m_state->nextOwner++;
	m_state->owners[index] = 1;
	return { index, 1 };
}

void CAsyncLoadQueue::InvalidateOwner(FResourceOwnerHandle owner)
{
	if (!owner.IsValid()) return;
	std::lock_guard<std::mutex> lock(m_state->mutex);
	auto current = m_state->owners.find(owner.index);
	if (current == m_state->owners.end() || current->second != owner.generation) return;
	++current->second;
	for (auto& request : m_state->requests)
	{
		if (request.second.owner == owner)
		{
			request.second.state = EResourceState::Cancelled;
			request.second.completion = {};
		}
	}
}

FResourceRequestHandle CAsyncLoadQueue::Queue(FResourceOwnerHandle owner, FWork work,
	FCompletion completion)
{
	if (!owner.IsValid() || !work || m_state->pDispatcher == nullptr) return {};
	FResourceRequestHandle handle;
	{
		std::lock_guard<std::mutex> lock(m_state->mutex);
		const auto current = m_state->owners.find(owner.index);
		if (!m_state->accepting || current == m_state->owners.end()
			|| current->second != owner.generation) return {};
		handle = { m_state->nextRequest++, 1 };
		FSharedState::FRequest request;
		request.owner = owner;
		request.completion = std::move(completion);
		m_state->requests.emplace(Key(handle.index, handle.generation), std::move(request));
	}

	const std::shared_ptr<FSharedState> shared = m_state;
	const uint64_t requestKey = Key(handle.index, handle.generation);
	m_state->pDispatcher->Dispatch(
		[shared, requestKey, work = std::move(work)]() mutable
		{
			{
				std::lock_guard<std::mutex> lock(shared->mutex);
				auto request = shared->requests.find(requestKey);
				if (request == shared->requests.end() || request->second.state != EResourceState::Queued)
					return;
				request->second.state = EResourceState::Loading;
			}
			std::string error;
			const bool succeeded = work(error);
			std::lock_guard<std::mutex> lock(shared->mutex);
			auto request = shared->requests.find(requestKey);
			if (request == shared->requests.end() || request->second.state == EResourceState::Cancelled)
				return;
			const auto owner = shared->owners.find(request->second.owner.index);
			if (!shared->accepting || owner == shared->owners.end()
				|| owner->second != request->second.owner.generation)
			{
				request->second.state = EResourceState::Cancelled;
				request->second.completion = {};
				return;
			}
			request->second.state = succeeded ? EResourceState::Ready : EResourceState::Failed;
			request->second.error = std::move(error);
		},
		[shared, requestKey]()
		{
			FCompletion completion;
			EResourceState state = EResourceState::Cancelled;
			std::string error;
			{
				std::lock_guard<std::mutex> lock(shared->mutex);
				auto request = shared->requests.find(requestKey);
				if (request == shared->requests.end()) return;
				const auto owner = shared->owners.find(request->second.owner.index);
				if (!shared->accepting || owner == shared->owners.end()
					|| owner->second != request->second.owner.generation
					|| (request->second.state != EResourceState::Ready
						&& request->second.state != EResourceState::Failed))
				{
					shared->requests.erase(request);
					return;
				}
				state = request->second.state;
				error = request->second.error;
				completion = std::move(request->second.completion);
			}
			if (completion) completion(state, error);
		});
	return handle;
}

void CAsyncLoadQueue::Cancel(FResourceRequestHandle request)
{
	if (!request.IsValid()) return;
	std::lock_guard<std::mutex> lock(m_state->mutex);
	auto found = m_state->requests.find(Key(request.index, request.generation));
	if (found != m_state->requests.end())
	{
		found->second.state = EResourceState::Cancelled;
		found->second.completion = {};
	}
}

void CAsyncLoadQueue::ReleaseRequest(FResourceRequestHandle request)
{
	if (!request.IsValid()) return;
	std::lock_guard<std::mutex> lock(m_state->mutex);
	auto found = m_state->requests.find(Key(request.index, request.generation));
	if (found != m_state->requests.end() && found->second.state != EResourceState::Queued
		&& found->second.state != EResourceState::Loading)
	{
		m_state->requests.erase(found);
	}
}

EResourceState CAsyncLoadQueue::GetState(FResourceRequestHandle request) const
{
	if (!request.IsValid()) return EResourceState::Unloaded;
	std::lock_guard<std::mutex> lock(m_state->mutex);
	const auto found = m_state->requests.find(Key(request.index, request.generation));
	return found != m_state->requests.end() ? found->second.state : EResourceState::Unloaded;
}

size_t CAsyncLoadQueue::PendingCount() const
{
	std::lock_guard<std::mutex> lock(m_state->mutex);
	size_t count = 0;
	for (const auto& request : m_state->requests)
	{
		if (request.second.state == EResourceState::Queued || request.second.state == EResourceState::Loading)
			++count;
	}
	return count;
}

void CAsyncLoadQueue::Shutdown()
{
	if (!m_state) return;
	std::lock_guard<std::mutex> lock(m_state->mutex);
	m_state->accepting = false;
	for (auto& request : m_state->requests)
	{
		if (request.second.state == EResourceState::Queued || request.second.state == EResourceState::Loading)
			request.second.state = EResourceState::Cancelled;
		request.second.completion = {};
	}
	m_state->owners.clear();
}
}
