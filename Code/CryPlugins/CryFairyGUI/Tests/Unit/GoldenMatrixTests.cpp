#include "TestAssets.h"
#include "TestHarness.h"

#include "Runtime/Controls/GImage.h"
#include "Runtime/Controls/GRoot.h"
#include "Runtime/Display/ShapeNode.h"
#include "Runtime/Display/Stage.h"
#include "Runtime/Foundation/UIContext.h"
#include "Runtime/Input/InputRouter.h"
#include "Runtime/Rendering/DrawList.h"

#include <array>
#include <cstdio>
#include <memory>
#include <string>

namespace Cry::FairyGUI::Tests
{
namespace
{
void AppendInputTrace(SFairyGuiEvent& event, void* pUserData)
{
	auto& trace = *static_cast<std::string*>(pUserData);
	char line[96];
	const int length = std::snprintf(line, sizeof(line), "%u %u %.1f %.1f\n",
		static_cast<uint32_t>(event.id), static_cast<uint32_t>(event.phase),
		event.stageX, event.stageY);
	if (length > 0)
	{
		trace.append(line, static_cast<size_t>(length));
	}
}
}

FGUI_TEST(ViewportAndDpiGoldenMatrixIsStable)
{
	CStage stage;
	auto shape = std::make_shared<CShapeNode>();
	shape->SetPosition({ 12.0f, 24.0f });
	shape->SetSize({ 64.0f, 32.0f });
	shape->SetShape(1, 0.0f, {}, { 0.25f, 0.5f, 1.0f, 0.75f });
	FGUI_REQUIRE(stage.AddChild(shape));

	struct FResolution { uint32_t width; uint32_t height; };
	const std::array<FResolution, 4> resolutions = { {
		{ 1280, 720 }, { 1920, 1080 }, { 2560, 1440 }, { 3440, 1440 }
	} };
	const std::array<float, 3> dpiScales = { 1.0f, 1.5f, 2.0f };
	std::string dump = "v1\n";
	uint64_t frameId = 0;
	CDrawList drawList;
	for (const FResolution& resolution : resolutions)
	{
		for (float dpiScale : dpiScales)
		{
			stage.SetViewport(resolution.width, resolution.height, dpiScale);
			FRenderFrame frame;
			stage.BuildFrame(++frameId, drawList, frame);
			char line[128];
			const int length = std::snprintf(line, sizeof(line), "%u %u %.2f %zu %zu %zu\n",
				frame.viewportWidth, frame.viewportHeight, frame.dpiScale,
				drawList.Vertices().size(), drawList.Indices().size(), drawList.Commands().size());
			if (length > 0) dump.append(line, static_cast<size_t>(length));
		}
	}
	if (dump != LoadTestText("Golden/viewport_dpi_matrix_v1.golden"))
	{
		ReportFailure("viewport/dpi golden", __FILE__, __LINE__, dump);
	}
}

FGUI_TEST(PointerInputTraceGoldenIsStable)
{
	CUIContext context({});
	auto stage = std::make_shared<CStage>();
	auto root = std::make_unique<CGRoot>(context, stage);
	root->SetSize(200.0f, 100.0f);
	auto child = std::make_unique<CGImage>(context);
	child->SetPosition(10.0f, 10.0f);
	child->SetSize(60.0f, 40.0f);
	CGImage* pChild = child.get();
	FGUI_REQUIRE(root->AddChild(std::move(child)));

	std::string trace = "v1\n";
	for (EFairyGuiEventId id : { EFairyGuiEventId::PointerEnter, EFairyGuiEventId::PointerMove,
		EFairyGuiEventId::PointerDown, EFairyGuiEventId::PointerUp,
		EFairyGuiEventId::Click, EFairyGuiEventId::PointerLeave })
	{
		pChild->AddEventListener(id, &AppendInputTrace, &trace);
	}

	CInputRouter router(context, *stage, *root);
	FPointerInput input;
	input.type = FPointerInput::EType::Move;
	input.screenPosition = { 20.0f, 20.0f };
	router.Queue(input);
	input.type = FPointerInput::EType::Down;
	router.Queue(input);
	input.type = FPointerInput::EType::Up;
	router.Queue(input);
	input.type = FPointerInput::EType::Move;
	input.screenPosition = { 180.0f, 80.0f };
	router.Queue(input);
	router.Update();

	if (trace != LoadTestText("Golden/pointer_input_trace_v1.golden"))
	{
		ReportFailure("pointer input trace golden", __FILE__, __LINE__, trace);
	}
}
}
