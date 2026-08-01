#include "DeferredReleaseQueue.h"

#include <utility>

namespace Cry::FairyGUI
{
void CDeferredReleaseQueue::Enqueue(uint64_t fenceValue, std::function<void()> release)
{
	if (release) m_entries.push_back({ fenceValue, std::move(release) });
}

size_t CDeferredReleaseQueue::ReleaseCompleted(uint64_t completedFenceValue)
{
	size_t released = 0;
	for (size_t index = 0; index < m_entries.size();)
	{
		if (m_entries[index].fenceValue <= completedFenceValue)
		{
			auto release = std::move(m_entries[index].release);
			m_entries.erase(m_entries.begin() + index);
			if (release) release();
			++released;
		}
		else
		{
			++index;
		}
	}
	return released;
}

void CDeferredReleaseQueue::Flush()
{
	for (FEntry& entry : m_entries)
	{
		if (entry.release) entry.release();
	}
	m_entries.clear();
}
}
