#include "PackageLifetimeTracker.h"

namespace Cry::FairyGUI
{
FPackageLifetimeHandle CPackageLifetimeTracker::Register()
{
	const uint32_t index = m_nextIndex++;
	m_entries.emplace(index, FEntry{});
	return { index, 1 };
}

FPackageReference CPackageLifetimeTracker::Acquire(FPackageLifetimeHandle package,
	EPackageReferenceKind kind)
{
	auto entry = m_entries.find(package.index);
	if (!package.IsValid() || entry == m_entries.end() || entry->second.generation != package.generation
		|| entry->second.state != EResourceState::Ready)
	{
		return {};
	}
	++entry->second.references[static_cast<uint8_t>(kind)];
	return { package, kind, true };
}

void CPackageLifetimeTracker::Release(FPackageReference& reference)
{
	if (!reference.valid) return;
	auto entry = m_entries.find(reference.package.index);
	if (entry != m_entries.end() && entry->second.generation == reference.package.generation)
	{
		uint32_t& count = entry->second.references[static_cast<uint8_t>(reference.kind)];
		if (count != 0) --count;
	}
	reference.valid = false;
}

bool CPackageLifetimeTracker::BeginRetire(FPackageLifetimeHandle package)
{
	auto entry = m_entries.find(package.index);
	if (!package.IsValid() || entry == m_entries.end() || entry->second.generation != package.generation
		|| entry->second.state != EResourceState::Ready) return false;
	entry->second.state = EResourceState::Retiring;
	return true;
}

bool CPackageLifetimeTracker::CompleteRetire(FPackageLifetimeHandle package)
{
	auto entry = m_entries.find(package.index);
	if (!package.IsValid() || entry == m_entries.end() || entry->second.generation != package.generation
		|| entry->second.state != EResourceState::Retiring || ReferenceCount(package) != 0) return false;
	entry->second.state = EResourceState::Unloaded;
	++entry->second.generation;
	return true;
}

bool CPackageLifetimeTracker::CanIssueRequests(FPackageLifetimeHandle package) const
{
	return GetState(package) == EResourceState::Ready;
}

EResourceState CPackageLifetimeTracker::GetState(FPackageLifetimeHandle package) const
{
	const auto entry = m_entries.find(package.index);
	return package.IsValid() && entry != m_entries.end() && entry->second.generation == package.generation
		? entry->second.state : EResourceState::Unloaded;
}

size_t CPackageLifetimeTracker::ReferenceCount(FPackageLifetimeHandle package) const
{
	const auto entry = m_entries.find(package.index);
	if (!package.IsValid() || entry == m_entries.end() || entry->second.generation != package.generation)
		return 0;
	return static_cast<size_t>(entry->second.references[0]) + entry->second.references[1]
		+ entry->second.references[2];
}
}
