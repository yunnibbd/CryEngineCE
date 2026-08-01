#pragma once

#include "ResourceHandle.h"
#include "ResourceState.h"

#include <cstddef>
#include <cstdint>
#include <unordered_map>

namespace Cry::FairyGUI
{
enum class EPackageReferenceKind : uint8_t
{
	Instance,
	AsyncRequest,
	RenderFrame
};

struct FPackageReference
{
	FPackageLifetimeHandle package;
	EPackageReferenceKind kind = EPackageReferenceKind::Instance;
	bool valid = false;
};

class CPackageLifetimeTracker
{
public:
	FPackageLifetimeHandle Register();
	FPackageReference Acquire(FPackageLifetimeHandle package, EPackageReferenceKind kind);
	void Release(FPackageReference& reference);
	bool BeginRetire(FPackageLifetimeHandle package);
	bool CompleteRetire(FPackageLifetimeHandle package);
	bool CanIssueRequests(FPackageLifetimeHandle package) const;
	EResourceState GetState(FPackageLifetimeHandle package) const;
	size_t ReferenceCount(FPackageLifetimeHandle package) const;

private:
	struct FEntry
	{
		uint32_t generation = 1;
		uint32_t references[3] = {};
		EResourceState state = EResourceState::Ready;
	};
	uint32_t m_nextIndex = 1;
	std::unordered_map<uint32_t, FEntry> m_entries;
};
}
