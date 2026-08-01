#include "TestAssets.h"
#include "TestHarness.h"

#include "Runtime/Rendering/GeometryBuilder.h"

#include <cstdio>

namespace Cry::FairyGUI::Tests
{
namespace
{
std::string DumpGolden(const CDrawList& drawList)
{
	std::string output = "v1\nvertices " + std::to_string(drawList.Vertices().size()) + "\n";
	char line[160];
	for (const FRenderVertex& vertex : drawList.Vertices())
	{
		const int length = std::snprintf(line, sizeof(line), "v %.3f %.3f %.3f %.3f %08x\n",
			vertex.position.x, vertex.position.y, vertex.uv.x, vertex.uv.y, vertex.color);
		if (length > 0) output.append(line, static_cast<size_t>(length));
	}
	output += "indices " + std::to_string(drawList.Indices().size());
	for (uint32_t index : drawList.Indices()) output += " " + std::to_string(index);
	output += "\ncommands " + std::to_string(drawList.Commands().size()) + "\n";
	for (const FDrawCommand& command : drawList.Commands())
	{
		const int length = std::snprintf(line, sizeof(line), "c %llu %u %u %u %u\n",
			static_cast<unsigned long long>(command.state.texture), command.firstIndex, command.indexCount,
			static_cast<uint32_t>(command.state.maskOperation), static_cast<uint32_t>(command.state.stencilReference));
		if (length > 0) output.append(line, static_cast<size_t>(length));
	}
	return output;
}
}

FGUI_TEST(DrawCommandVertexAndUvGoldenIsStable)
{
	CDrawList drawList;
	FDrawState state;
	state.texture = 9;
	FMatrix2D transform;
	transform.tx = 10.0f;
	transform.ty = 20.0f;
	const FRect uv = { 0.1f, 0.2f, 0.3f, 0.4f };
	FGUI_REQUIRE(CGeometryBuilder::AddQuad(drawList, state, transform,
		{ 1.0f, 2.0f, 3.0f, 4.0f }, uv, 0x44332211u));
	FGUI_REQUIRE(CGeometryBuilder::AddQuad(drawList, state, transform,
		{ 5.0f, 2.0f, 2.0f, 4.0f }, uv, 0x44332211u));
	state.texture = 10;
	FGUI_REQUIRE(CGeometryBuilder::AddQuad(drawList, state, transform,
		{ 8.0f, 2.0f, 1.0f, 4.0f }, uv, 0x44332211u));
	FGUI_CHECK(DumpGolden(drawList) == LoadTestText("Golden/ui2d_quad_v1.golden"));
}

FGUI_TEST(StencilStateIsPartOfTheBackendIndependentGoldenCommand)
{
	CDrawList drawList;
	drawList.SetMaskState({ FDrawState::EMaskOperation::Test, 7u });
	FDrawState state;
	state.texture = 11;
	FGUI_REQUIRE(CGeometryBuilder::AddQuad(drawList, state, {},
		{ 0.0f, 0.0f, 10.0f, 10.0f }, { 0.0f, 0.0f, 1.0f, 1.0f }, 0xffffffffu));
	FGUI_REQUIRE(drawList.Commands().size() == 1u);
	FGUI_CHECK(drawList.Commands()[0].state.maskOperation == FDrawState::EMaskOperation::Test);
	FGUI_CHECK(drawList.Commands()[0].state.stencilReference == 7u);
}
}
