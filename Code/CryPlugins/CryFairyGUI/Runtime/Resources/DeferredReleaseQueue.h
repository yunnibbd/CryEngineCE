#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <vector>

namespace Cry::FairyGUI
{
class CDeferredReleaseQueue
{
public:
	void Enqueue(uint64_t fenceValue, std::function<void()> release);
	size_t ReleaseCompleted(uint64_t completedFenceValue);
	void Flush();
	size_t PendingCount() const { return m_entries.size(); }

private:
	struct FEntry
	{
		uint64_t fenceValue = 0;
		std::function<void()> release;
	};
	std::vector<FEntry> m_entries;
};
}
