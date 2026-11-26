#if defined(_MSC_VER) && !defined(_CRT_SECURE_NO_WARNINGS)
#define _CRT_SECURE_NO_WARNINGS
#endif

#include "TestHarness.h"

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <new>
#include <string>
#include <vector>

namespace
{
std::atomic<bool> g_trackAllocations{ false };
std::atomic<size_t> g_allocationCount{ 0 };
std::atomic<size_t> g_totalAllocatedBytes{ 0 };
std::atomic<size_t> g_peakAllocatedBytes{ 0 };
std::atomic<size_t> g_currentAllocatedBytes{ 0 };
std::atomic<size_t> g_liveAllocationCount{ 0 };
std::atomic<uint64_t> g_trackingEpoch{ 0 };
std::atomic<uint64_t> g_activeTrackingEpoch{ 0 };

constexpr uint64_t AllocationCookie = UINT64_C(0x46475549414C4C4F); // "FGUIALLO"

struct alignas(std::max_align_t) FAllocationHeader
{
	void* pBase = nullptr;
	size_t size = 0;
	uint64_t trackingEpoch = 0;
	uint64_t cookie = AllocationCookie;
};

void TrackAllocation(size_t size, uint64_t trackingEpoch)
{
	if (trackingEpoch == 0)
		return;

	g_allocationCount.fetch_add(1, std::memory_order_relaxed);
	g_totalAllocatedBytes.fetch_add(size, std::memory_order_relaxed);
	g_liveAllocationCount.fetch_add(1, std::memory_order_relaxed);
	const size_t current = g_currentAllocatedBytes.fetch_add(size, std::memory_order_relaxed) + size;
	size_t peak = g_peakAllocatedBytes.load(std::memory_order_relaxed);
	while (peak < current
		&& !g_peakAllocatedBytes.compare_exchange_weak(peak, current,
			std::memory_order_relaxed, std::memory_order_relaxed))
	{
	}
}

void TrackDeallocation(const FAllocationHeader& header)
{
	if (header.trackingEpoch == 0
		|| header.trackingEpoch != g_activeTrackingEpoch.load(std::memory_order_relaxed))
	{
		return;
	}

	g_currentAllocatedBytes.fetch_sub(header.size, std::memory_order_relaxed);
	g_liveAllocationCount.fetch_sub(1, std::memory_order_relaxed);
}

void* AllocateWithHeader(size_t requestedSize, size_t requestedAlignment, bool abortOnFailure)
{
	const size_t size = requestedSize != 0 ? requestedSize : 1;
	const size_t alignment = requestedAlignment < alignof(std::max_align_t)
		? alignof(std::max_align_t) : requestedAlignment;
	if ((alignment & (alignment - 1)) != 0
		|| size > SIZE_MAX - sizeof(FAllocationHeader) - (alignment - 1))
	{
		if (abortOnFailure)
			std::abort();
		return nullptr;
	}

	void* pBase = std::malloc(size + sizeof(FAllocationHeader) + alignment - 1);
	if (pBase == nullptr)
	{
		if (abortOnFailure)
			std::abort();
		return nullptr;
	}

	const uintptr_t firstPayload = reinterpret_cast<uintptr_t>(pBase) + sizeof(FAllocationHeader);
	const uintptr_t alignedPayload = (firstPayload + alignment - 1) & ~(static_cast<uintptr_t>(alignment) - 1);
	auto* pHeader = reinterpret_cast<FAllocationHeader*>(alignedPayload) - 1;
	pHeader->pBase = pBase;
	pHeader->size = size;
	pHeader->trackingEpoch = g_trackAllocations.load(std::memory_order_acquire)
		? g_activeTrackingEpoch.load(std::memory_order_relaxed) : 0;
	pHeader->cookie = AllocationCookie;
	TrackAllocation(size, pHeader->trackingEpoch);
	return reinterpret_cast<void*>(alignedPayload);
}

void FreeWithHeader(void* pMemory) noexcept
{
	if (pMemory == nullptr)
		return;
	auto* pHeader = reinterpret_cast<FAllocationHeader*>(pMemory) - 1;
	if (pHeader->cookie != AllocationCookie)
		std::abort();
	TrackDeallocation(*pHeader);
	pHeader->cookie = 0;
	std::free(pHeader->pBase);
}
}

#if !defined(FAIRYGUI_TEST_DISABLE_GLOBAL_ALLOCATION_TRACKER)
void* operator new(size_t size)
{
	return AllocateWithHeader(size, alignof(std::max_align_t), true);
}

void* operator new[](size_t size)
{
	return ::operator new(size);
}

void* operator new(size_t size, const std::nothrow_t&) noexcept
{
	return AllocateWithHeader(size, alignof(std::max_align_t), false);
}

void* operator new[](size_t size, const std::nothrow_t& tag) noexcept
{
	return ::operator new(size, tag);
}

void* operator new(size_t size, std::align_val_t alignment)
{
	return AllocateWithHeader(size, static_cast<size_t>(alignment), true);
}

void* operator new[](size_t size, std::align_val_t alignment)
{
	return ::operator new(size, alignment);
}

void operator delete(void* pMemory) noexcept { FreeWithHeader(pMemory); }
void operator delete[](void* pMemory) noexcept { FreeWithHeader(pMemory); }
void operator delete(void* pMemory, size_t) noexcept { FreeWithHeader(pMemory); }
void operator delete[](void* pMemory, size_t) noexcept { FreeWithHeader(pMemory); }
void operator delete(void* pMemory, const std::nothrow_t&) noexcept { FreeWithHeader(pMemory); }
void operator delete[](void* pMemory, const std::nothrow_t&) noexcept { FreeWithHeader(pMemory); }
void operator delete(void* pMemory, std::align_val_t) noexcept { FreeWithHeader(pMemory); }
void operator delete[](void* pMemory, std::align_val_t) noexcept { FreeWithHeader(pMemory); }
void operator delete(void* pMemory, size_t, std::align_val_t) noexcept { FreeWithHeader(pMemory); }
void operator delete[](void* pMemory, size_t, std::align_val_t) noexcept { FreeWithHeader(pMemory); }
#endif

namespace Cry::FairyGUI::Tests
{
namespace
{
int g_failureCount = 0;

struct FPerformanceMetric
{
	std::string name;
	double value = 0.0;
};

std::vector<FPerformanceMetric>& PerformanceMetrics()
{
	static std::vector<FPerformanceMetric> metrics;
	return metrics;
}

bool WritePerformanceMetrics(const char* path)
{
	if (path == nullptr || path[0] == '\0')
		return true;
	FILE* pFile = std::fopen(path, "wb");
	if (pFile == nullptr)
		return false;
	std::fputs("{\n  \"schema\": \"cry-fairygui-performance-candidate-v1\",\n  \"metrics\": {\n", pFile);
	const std::vector<FPerformanceMetric>& metrics = PerformanceMetrics();
	for (size_t index = 0; index < metrics.size(); ++index)
	{
		std::fprintf(pFile, "    \"%s\": %.9f%s\n", metrics[index].name.c_str(),
			metrics[index].value, index + 1u == metrics.size() ? "" : ",");
	}
	std::fputs("  }\n}\n", pFile);
	return std::fclose(pFile) == 0;
}
}

std::vector<FTestCase>& TestCases()
{
	static std::vector<FTestCase> tests;
	return tests;
}

FTestRegistration::FTestRegistration(const char* name, void (*function)())
{
	TestCases().push_back({ name, function });
}

void ReportFailure(const char* expression, const char* file, int line, const std::string& detail)
{
	++g_failureCount;
	std::fprintf(stderr, "FAILED: %s (%s:%d)%s%s\n", expression, file, line,
		detail.empty() ? "" : " - ", detail.c_str());
}

int FailureCount()
{
	return g_failureCount;
}

void BeginAllocationTracking()
{
	g_allocationCount.store(0, std::memory_order_relaxed);
	g_totalAllocatedBytes.store(0, std::memory_order_relaxed);
	g_peakAllocatedBytes.store(0, std::memory_order_relaxed);
	g_currentAllocatedBytes.store(0, std::memory_order_relaxed);
	g_liveAllocationCount.store(0, std::memory_order_relaxed);
	const uint64_t epoch = g_trackingEpoch.fetch_add(1, std::memory_order_relaxed) + 1;
	g_activeTrackingEpoch.store(epoch, std::memory_order_relaxed);
	g_trackAllocations.store(true, std::memory_order_release);
}

size_t EndAllocationTracking()
{
	return EndAllocationTrackingStats().allocationCount;
}

FAllocationStats EndAllocationTrackingStats()
{
	g_trackAllocations.store(false, std::memory_order_release);
	FAllocationStats stats;
	stats.allocationCount = g_allocationCount.load(std::memory_order_relaxed);
	stats.totalAllocatedBytes = g_totalAllocatedBytes.load(std::memory_order_relaxed);
	stats.peakAllocatedBytes = g_peakAllocatedBytes.load(std::memory_order_relaxed);
	stats.currentAllocatedBytes = g_currentAllocatedBytes.load(std::memory_order_relaxed);
	stats.liveAllocationCount = g_liveAllocationCount.load(std::memory_order_relaxed);
	return stats;
}

bool AllocationTrackingAvailable()
{
#if defined(FAIRYGUI_TEST_DISABLE_GLOBAL_ALLOCATION_TRACKER)
	return false;
#else
	return true;
#endif
}

void RecordPerformanceMetric(const char* name, double value)
{
	if (name == nullptr || name[0] == '\0')
		return;
	std::vector<FPerformanceMetric>& metrics = PerformanceMetrics();
	for (FPerformanceMetric& metric : metrics)
	{
		if (metric.name == name)
		{
			metric.value = value;
			return;
		}
	}
	metrics.push_back({ name, value });
}
}

int main()
{
	using namespace Cry::FairyGUI::Tests;
	const char* const pFilter = std::getenv("FAIRYGUI_TEST_FILTER");
	size_t selectedCount = 0;
	for (const FTestCase& test : TestCases())
	{
		if (pFilter == nullptr || pFilter[0] == '\0'
			|| std::string(test.name).find(pFilter) != std::string::npos)
		{
			++selectedCount;
		}
	}
	std::printf("Running %zu FairyGUI tests%s%s%s\n", selectedCount,
		pFilter != nullptr && pFilter[0] != '\0' ? " matching '" : "",
		pFilter != nullptr && pFilter[0] != '\0' ? pFilter : "",
		pFilter != nullptr && pFilter[0] != '\0' ? "'" : "");
	for (const FTestCase& test : TestCases())
	{
		if (pFilter != nullptr && pFilter[0] != '\0'
			&& std::string(test.name).find(pFilter) == std::string::npos)
		{
			continue;
		}
		const int failuresBefore = FailureCount();
		test.function();
		std::printf("[%s] %s\n", FailureCount() == failuresBefore ? "PASS" : "FAIL", test.name);
	}
	const char* pPerformanceOutput = std::getenv("FAIRYGUI_PERFORMANCE_OUTPUT");
	if (!WritePerformanceMetrics(pPerformanceOutput))
	{
		std::fprintf(stderr, "FAILED: could not write FairyGUI performance metrics to %s\n",
			pPerformanceOutput != nullptr ? pPerformanceOutput : "<null>");
		return 1;
	}
	std::printf("FairyGUI tests completed: %d failure(s)\n", FailureCount());
	return FailureCount() == 0 ? 0 : 1;
}
