#include "TestHarness.h"
#include "TestAssets.h"

#include "Format/PackageParser.h"
#include "Runtime/Controls/GComponent.h"
#include "Runtime/Rendering/GeometryBuilder.h"
#include "Runtime/Display/ShapeNode.h"
#include "Runtime/Display/Stage.h"
#include "Runtime/Display/TextNode.h"
#include "Runtime/Foundation/UIContext.h"
#include "Runtime/Package/ObjectFactory.h"
#include "Runtime/Package/PackageRegistry.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <vector>

namespace Cry::FairyGUI::Tests
{
namespace
{
class FStableFontBackend final : public IFontBackend
{
public:
	bool HasGlyph(const char*, uint32_t) const override { return true; }
	bool GetGlyph(const char*, float, uint32_t, FGlyph& outGlyph) override
	{
		outGlyph.texture = 77;
		outGlyph.uv = { 0.0f, 0.0f, 0.1f, 0.1f };
		outGlyph.size = { 8.0f, 10.0f };
		outGlyph.bearing = { 0.0f, 9.0f };
		outGlyph.advance = 9.0f;
		return true;
	}
	float GetLineHeight(const char*, float) override { return 12.0f; }
};

class CPerformanceFileSystem final : public IFileSystem
{
public:
	bool ReadAllBytes(const char*, std::vector<uint8_t>&, std::string& outError) override
	{
		outError = "not used by performance fixtures";
		return false;
	}
};

class CPerformanceRenderer final : public IRuntimeRenderer
{
public:
	void BeginFrame(uint64_t, uint32_t, uint32_t, float) override {}
	void SubmitFrame(const FRenderFrame&, const CDrawList&) override {}
	void EndFrame() override {}
};

class CPerformanceClock final : public IClock
{
public:
	double GetUiTimeSeconds() const override { return 0.0; }
};

class CPerformanceTextureProvider final : public ITextureProvider
{
public:
	FTextureHandle RequestTexture(const FTextureRequest&) override { return ++m_nextHandle; }
	void ReleaseTexture(FTextureHandle) override {}

private:
	FTextureHandle m_nextHandle = 2000;
};

double MedianMilliseconds(std::vector<double>& samples)
{
	std::sort(samples.begin(), samples.end());
	return samples[samples.size() / 2u];
}
}

FGUI_TEST(OfficialPackageParserPublishesStableMedianAndPeakMemoryMetrics)
{
	using FClock = std::chrono::steady_clock;
	const std::vector<uint8_t> fixture = LoadBase64Fixture("joystick.fui.b64");
	FGUI_REQUIRE(!fixture.empty());

	// One unmeasured pass removes file/cache startup effects from the timing sample.
	auto warmup = Format::CPackageParser::Parse(Format::FOwnedBuffer(fixture),
		{ {}, Format::EUtf8Policy::Strict, "fixture://joystick.fui" });
	FGUI_REQUIRE(warmup);
	warmup = {};

	constexpr uint32_t kBatchIterations = 100;
	std::vector<double> samples;
	samples.reserve(11u);
	size_t parsedItems = 0;
	for (uint32_t sample = 0; sample < 11u; ++sample)
	{
		const auto start = FClock::now();
		for (uint32_t iteration = 0; iteration < kBatchIterations; ++iteration)
		{
			auto parsed = Format::CPackageParser::Parse(Format::FOwnedBuffer(fixture),
				{ {}, Format::EUtf8Policy::Strict, "fixture://joystick.fui" });
			FGUI_REQUIRE(parsed);
			parsedItems += parsed.Value().items.size();
		}
		const auto end = FClock::now();
		samples.push_back(std::chrono::duration<double, std::milli>(end - start).count()
			/ static_cast<double>(kBatchIterations));
	}
	const double median = MedianMilliseconds(samples);
	RecordPerformanceMetric("parserMedianMilliseconds", median);
	std::printf("FairyGUI official-package parser median: %.3f ms (%zu parsed items)\n", median, parsedItems);
	// Historical 10%% comparison is performed by the reference-runner baseline.
	// This portable ceiling catches catastrophic regressions on shared/debug workers.
	FGUI_CHECK(median <= 100.0);

	bool parsedSuccessfully = false;
	const bool allocationTrackingAvailable = AllocationTrackingAvailable();
	if (allocationTrackingAvailable)
		BeginAllocationTracking();
	{
		auto parsed = Format::CPackageParser::Parse(Format::FOwnedBuffer(fixture),
			{ {}, Format::EUtf8Policy::Strict, "fixture://joystick.fui" });
		parsedSuccessfully = static_cast<bool>(parsed);
	}
	const FAllocationStats allocations = allocationTrackingAvailable
		? EndAllocationTrackingStats() : FAllocationStats{};
	FGUI_REQUIRE(parsedSuccessfully);
	if (allocationTrackingAvailable)
	{
		std::printf("FairyGUI official-package parser C++ heap peak: %zu bytes, total: %zu bytes\n",
			allocations.peakAllocatedBytes, allocations.totalAllocatedBytes);
		RecordPerformanceMetric("parserPeakAllocatedBytes",
			static_cast<double>(allocations.peakAllocatedBytes));
		FGUI_CHECK(allocations.currentAllocatedBytes == 0u);
		FGUI_CHECK(allocations.liveAllocationCount == 0u);
		FGUI_CHECK(allocations.peakAllocatedBytes <= 8u * 1024u * 1024u);
	}
	else
	{
		std::printf("FairyGUI allocation metrics skipped: sanitizer owns global new/delete\n");
	}
}

FGUI_TEST(OfficialComponentConstructionPublishesStableMedianAndRetainedMemoryMetrics)
{
	using FClock = std::chrono::steady_clock;
	const std::vector<uint8_t> fixture = LoadBase64Fixture("joystick.fui.b64");
	FGUI_REQUIRE(!fixture.empty());
	auto parsed = Format::CPackageParser::Parse(Format::FOwnedBuffer(fixture),
		{ {}, Format::EUtf8Policy::Strict, "fixture://joystick.fui" });
	FGUI_REQUIRE(parsed);

	CPerformanceFileSystem fileSystem;
	CPerformanceRenderer renderer;
	CPerformanceClock clock;
	CPerformanceTextureProvider textures;
	CUIContext context({ &fileSystem, &textures, &renderer, nullptr, nullptr, nullptr, &clock, nullptr });
	FGUI_REQUIRE(context.IsValid());
	CPackageRegistry packages;
	const SFairyGuiPackageHandle packageHandle = packages.Add("ui/joystick.fui", parsed.TakeValue());
	FGUI_REQUIRE(packageHandle.IsValid());
	std::shared_ptr<CUIPackage> package = packages.Acquire(packageHandle);
	FGUI_REQUIRE(package != nullptr);
	CObjectFactory factory(context, packages);

	// Warm object registries and container capacities before measuring retained memory.
	auto warmup = factory.Create(*package, "Main");
	FGUI_REQUIRE(warmup);
	warmup.Value()->Dispose();
	warmup = {};
	FGUI_CHECK(context.Objects().LiveCount() == 0u);

	constexpr uint32_t kBatchIterations = 50;
	std::vector<double> samples;
	samples.reserve(11u);
	for (uint32_t sample = 0; sample < 11u; ++sample)
	{
		const auto start = FClock::now();
		for (uint32_t iteration = 0; iteration < kBatchIterations; ++iteration)
		{
			auto created = factory.Create(*package, "Main");
			FGUI_REQUIRE(created);
			created.Value()->Dispose();
		}
		const auto end = FClock::now();
		samples.push_back(std::chrono::duration<double, std::milli>(end - start).count()
			/ static_cast<double>(kBatchIterations));
		FGUI_CHECK(context.Objects().LiveCount() == 0u);
	}
	const double median = MedianMilliseconds(samples);
	RecordPerformanceMetric("componentConstructionMedianMilliseconds", median);
	std::printf("FairyGUI official-component construction median: %.3f ms\n", median);
	FGUI_CHECK(median <= 100.0);

	bool allCyclesSucceeded = true;
	const bool allocationTrackingAvailable = AllocationTrackingAvailable();
	if (allocationTrackingAvailable)
		BeginAllocationTracking();
	for (uint32_t cycle = 0; cycle < 100u; ++cycle)
	{
		auto created = factory.Create(*package, "Main");
		if (!created)
		{
			allCyclesSucceeded = false;
			break;
		}
		created.Value()->Dispose();
	}
	const FAllocationStats allocations = allocationTrackingAvailable
		? EndAllocationTrackingStats() : FAllocationStats{};
	FGUI_REQUIRE(allCyclesSucceeded);
	FGUI_CHECK(context.Objects().LiveCount() == 0u);
	if (allocationTrackingAvailable)
	{
		std::printf("FairyGUI 100 component cycles C++ heap peak: %zu bytes, retained: %zu bytes\n",
			allocations.peakAllocatedBytes, allocations.currentAllocatedBytes);
		RecordPerformanceMetric("componentConstructionPeakAllocatedBytes",
			static_cast<double>(allocations.peakAllocatedBytes));
		RecordPerformanceMetric("componentLifecycleRetainedBytes",
			static_cast<double>(allocations.currentAllocatedBytes));
		FGUI_CHECK(allocations.currentAllocatedBytes <= 1024u * 1024u);
		FGUI_CHECK(allocations.liveAllocationCount == 0u);
		FGUI_CHECK(allocations.peakAllocatedBytes <= 8u * 1024u * 1024u);
	}

	package.reset();
	FGUI_REQUIRE(packages.Remove(packageHandle));
	context.Shutdown();
}

FGUI_TEST(OneThousandCompatibleNodesBatchToOneCommandWithinPortableCeiling)
{
	using FClock = std::chrono::steady_clock;
	std::vector<double> samples;
	CDrawList drawList;
	FDrawState state;
	state.texture = 42;
	for (uint32_t sample = 0; sample < 20u; ++sample)
	{
		const auto start = FClock::now();
		for (uint32_t iteration = 0; iteration < 10u; ++iteration)
		{
			drawList.Clear();
			for (uint32_t node = 0; node < 1000u; ++node)
			{
				FMatrix2D transform;
				transform.tx = static_cast<float>((node % 40u) * 16u);
				transform.ty = static_cast<float>((node / 40u) * 16u);
				FGUI_REQUIRE(CGeometryBuilder::AddQuad(drawList, state, transform,
					{ 0.0f, 0.0f, 16.0f, 16.0f }, { 0.0f, 0.0f, 1.0f, 1.0f }, 0xffffffffu));
			}
		}
		const auto end = FClock::now();
		samples.push_back(std::chrono::duration<double, std::milli>(end - start).count() / 10.0);
		FGUI_CHECK(drawList.Commands().size() == 1u);
		FGUI_CHECK(drawList.Vertices().size() == 4000u);
		FGUI_CHECK(drawList.Indices().size() == 6000u);
	}
	std::sort(samples.begin(), samples.end());
	const double p95 = samples[18];
	RecordPerformanceMetric("layoutAndCommandGenerationP95Milliseconds", p95);
	RecordPerformanceMetric("compatibleNodeDrawCommands",
		static_cast<double>(drawList.Commands().size()));
	std::printf("FairyGUI 1000-node command generation P95: %.3f ms\n", p95);
	// The baseline is intentionally generous enough for shared CI workers while
	// enforcing the production target stated in the runtime plan.
	FGUI_CHECK(p95 <= 2.0);
}

FGUI_TEST(TenThousandCompatibleNodesRemainOneOrderedBatch)
{
	CDrawList drawList;
	FDrawState state;
	state.texture = 43;
	for (uint32_t node = 0; node < 10000u; ++node)
	{
		FMatrix2D transform;
		transform.tx = static_cast<float>(node % 100u);
		transform.ty = static_cast<float>(node / 100u);
		FGUI_REQUIRE(CGeometryBuilder::AddQuad(drawList, state, transform,
			{ 0.0f, 0.0f, 1.0f, 1.0f }, { 0.0f, 0.0f, 1.0f, 1.0f }, 0xffffffffu));
	}
	FGUI_CHECK(drawList.Commands().size() == 1u);
	FGUI_CHECK(drawList.Vertices().size() == 40000u);
	FGUI_CHECK(drawList.Indices().size() == 60000u);
}

FGUI_TEST(StaticUiTreeHasZeroHeapAllocationsAfterWarmup)
{
	CStage stage;
	stage.SetViewport(1920, 1080, 1.0f);
	stage.SetClipRectangle({ 0.0f, 0.0f, 1920.0f, 1080.0f });
	for (uint32_t index = 0; index < 128u; ++index)
	{
		auto shape = std::make_shared<CShapeNode>();
		shape->SetPosition({ static_cast<float>((index % 16u) * 24u),
			static_cast<float>((index / 16u) * 24u) });
		shape->SetSize({ 20.0f, 20.0f });
		shape->SetShape(1, 0.0f, {}, { 0.25f, 0.5f, 1.0f, 1.0f });
		FGUI_REQUIRE(stage.AddChild(shape));
	}
	FStableFontBackend font;
	auto text = std::make_shared<CTextNode>(&font);
	text->SetPosition({ 20.0f, 240.0f });
	text->SetSize({ 400.0f, 40.0f });
	text->SetFontFamily("FairyGUI-Test");
	text->SetText("Static FairyGUI frame");
	FGUI_REQUIRE(stage.AddChild(text));

	CDrawList drawList;
	FRenderFrame frame;
	stage.BuildFrame(1, drawList, frame);
	stage.BuildFrame(2, drawList, frame);
	if (!AllocationTrackingAvailable())
	{
		for (uint64_t frameId = 3; frameId < 13; ++frameId)
			stage.BuildFrame(frameId, drawList, frame);
		std::printf("FairyGUI zero-allocation assertion skipped: sanitizer owns global new/delete\n");
		return;
	}
	BeginAllocationTracking();
	for (uint64_t frameId = 3; frameId < 13; ++frameId)
		stage.BuildFrame(frameId, drawList, frame);
	const size_t allocations = EndAllocationTracking();
	FGUI_CHECK(allocations == 0u);
}
}
