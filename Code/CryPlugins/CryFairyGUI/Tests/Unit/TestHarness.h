#pragma once

#include <functional>
#include <string>
#include <vector>

namespace Cry::FairyGUI::Tests
{
struct FTestCase
{
	const char* name = nullptr;
	void (*function)() = nullptr;
};

std::vector<FTestCase>& TestCases();
void ReportFailure(const char* expression, const char* file, int line, const std::string& detail = {});
int FailureCount();

struct FAllocationStats
{
	size_t allocationCount = 0;
	size_t totalAllocatedBytes = 0;
	size_t peakAllocatedBytes = 0;
	size_t currentAllocatedBytes = 0;
	size_t liveAllocationCount = 0;
};

void BeginAllocationTracking();
size_t EndAllocationTracking();
FAllocationStats EndAllocationTrackingStats();
bool AllocationTrackingAvailable();
void RecordPerformanceMetric(const char* name, double value);

class FTestRegistration
{
public:
	FTestRegistration(const char* name, void (*function)());
};
}

#define FGUI_TEST_JOIN_IMPL(a, b) a##b
#define FGUI_TEST_JOIN(a, b) FGUI_TEST_JOIN_IMPL(a, b)
#define FGUI_TEST(name) \
	static void name(); \
	static ::Cry::FairyGUI::Tests::FTestRegistration FGUI_TEST_JOIN(g_registration_, name)(#name, &name); \
	static void name()

#define FGUI_REQUIRE(expression) \
	do \
	{ \
		if (!(expression)) \
		{ \
			::Cry::FairyGUI::Tests::ReportFailure(#expression, __FILE__, __LINE__); \
			return; \
		} \
	} while (false)

#define FGUI_CHECK(expression) \
	do \
	{ \
		if (!(expression)) \
		{ \
			::Cry::FairyGUI::Tests::ReportFailure(#expression, __FILE__, __LINE__); \
		} \
	} while (false)
