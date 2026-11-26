#include "StdAfx.h"
#include "Canvas.h"
#include "UnicodeGraphemes.h"

#include <CrySystem/Testing/CryTest.h>

#include <cstring>

namespace Cry::GameUI
{
namespace
{
XmlNodeRef Parse(const char* xml)
{
	return gEnv->pSystem->LoadXmlFromBuffer(xml, std::strlen(xml));
}

std::shared_ptr<const SCanvasDefinition> CompileTestCanvas(const char* xml)
{
	auto definition = std::make_shared<SCanvasDefinition>();
	SAssetDiagnostic diagnostic;
	return CompileCanvasDefinition(Parse(xml), "test.uicanvas", {}, {}, *definition, diagnostic) ? definition : nullptr;
}
}

CRY_TEST_SUITE(CryGameUI)
{
CRY_TEST(CanvasV1RetainsFitAndIndependentState)
{
	const auto definition = CompileTestCanvas(
		R"(<Canvas version="1" size="800,450"><ToggleButton id="choice" position="320,200" size="160,50" action="choose"/></Canvas>)");
	CRY_TEST_ASSERT(definition);
	SCanvas first(definition);
	SCanvas second(definition);
	first.SetClientSize(Vec2(1024, 768));
	second.SetClientSize(Vec2(1280, 720));
	const SElement* activated = nullptr;
	CRY_TEST_ASSERT(first.HandlePointer(EPointerEvent::Press, Vec2(0.5f, 0.5f), activated));
	CRY_TEST_ASSERT(first.HandlePointer(EPointerEvent::Release, Vec2(0.5f, 0.5f), activated));
	CRY_TEST_ASSERT(activated && first.ConsumeAction("choose"));
	CRY_TEST_ASSERT(first.states[0].checked && !second.states[0].checked);
	CRY_TEST_CHECK_CLOSE(first.origin.y, 96.0f, 0.01f);
	CRY_TEST_CHECK_EQUAL(second.origin.y, 0.0f);
	CRY_TEST_CHECK_EQUAL(first.states[0].bounds.position.x, 320.0f);
}

CRY_TEST(CanvasV2ClipsHitTestingAndRestoresModalFocus)
{
	const auto definition = CompileTestCanvas(R"(
		<Canvas version="2" size="400,200" scale="expand" safeArea="10,5,10,5">
			<Panel id="menu" size="100,40" group="menu" layout="scroll" gap="2">
				<Button id="first" size="0,40" anchorMax="1,0" action="first"/>
				<Button id="second" size="0,40" anchorMax="1,0" action="second"/>
			</Panel>
			<Panel id="details" position="200,0" size="100,52" group="details" hidden="1">
				<Button id="close" size="100,52" action="close"/>
			</Panel>
		</Canvas>)");
	CRY_TEST_ASSERT(definition);
	SCanvas canvas(definition);
	canvas.SetClientSize(Vec2(600, 200));
	canvas.UpdateLayout();
	CRY_TEST_CHECK_EQUAL(canvas.InspectElement(Vec2(0.1f, 0.4f)), -1);
	CRY_TEST_ASSERT(canvas.HandleScroll(Vec2(0.1f, 0.1f), -2));
	CRY_TEST_CHECK_EQUAL(canvas.InspectElement(Vec2(0.1f, 0.1f)), canvas.FindElement("second"));
	canvas.SetInputGroup("menu");
	canvas.HandleKey(EKey::Next);
	const int previous = canvas.focus;
	canvas.SetGroupVisible("details", true);
	CRY_TEST_ASSERT(canvas.PushInputGroup("details"));
	CRY_TEST_CHECK_EQUAL(canvas.focus, canvas.FindElement("close"));
	CRY_TEST_ASSERT(canvas.PopInputGroup());
	CRY_TEST_CHECK_EQUAL(canvas.focus, previous);
}

CRY_TEST(CanvasV2ValidatesTypesAndWidgetCycles)
{
	SCanvasDefinition definition;
	SAssetDiagnostic diagnostic;
	CRY_TEST_ASSERT(!CompileCanvasDefinition(Parse(
		R"(<Canvas version="2" size="800,450"><Slider id="gain" size="96,20" bind="audio" bindType="toggle"/></Canvas>)"),
		"bad.uicanvas", {}, {}, definition, diagnostic));
	CRY_TEST_CHECK_EQUAL(diagnostic.node, string("gain"));
	CRY_TEST_CHECK_EQUAL(diagnostic.property, string("bindType"));
	const auto widget = Parse(R"(<Canvas version="2" size="800,450"><Instance id="cycle" source="widget.uiwidget"/></Canvas>)");
	CRY_TEST_ASSERT(!CompileCanvasDefinition(widget, "widget.uiwidget", [widget](const char*) { return widget; },
		{}, definition, diagnostic));
	CRY_TEST_CHECK_EQUAL(diagnostic.message, string("Widget reference cycle"));
}

CRY_TEST(CanvasV2TracksLayoutAndInputTogether)
{
	const auto definition = CompileTestCanvas(R"(
		<Canvas version="2" size="400,200">
			<Button id="animated" size="50,40" action="move">
				<Track property="offset" easing="linear"><Key time="0" value="0,0"/><Key time="1" value="200,0"/></Track>
			</Button>
		</Canvas>)");
	CRY_TEST_ASSERT(definition);
	SCanvas canvas(definition);
	canvas.SetClientSize(Vec2(400, 200));
	CRY_TEST_ASSERT(canvas.PlayAnimation("animated", false));
	canvas.UpdateVisuals(0.75f);
	CRY_TEST_CHECK_EQUAL(canvas.InspectElement(Vec2(0.1f, 0.1f)), -1);
	CRY_TEST_CHECK_EQUAL(canvas.InspectElement(Vec2(0.42f, 0.1f)), 0);
	CRY_TEST_ASSERT(canvas.PlayAnimation("animated", true));
	canvas.UpdateVisuals(0.6f);
	CRY_TEST_CHECK_EQUAL(canvas.InspectElement(Vec2(0.1f, 0.1f)), 0);
}

CRY_TEST(TextFieldEditsCompleteGraphemeClusters)
{
	const auto definition = CompileTestCanvas(
		R"(<Canvas version="2" size="800,450"><TextField id="input" size="400,60" bind="input" bindType="text"/></Canvas>)");
	CRY_TEST_ASSERT(definition);
	SCanvas canvas(definition);
	canvas.SetClientSize(Vec2(800, 450));
	CRY_TEST_ASSERT(canvas.HandleKey(EKey::Next));
	CRY_TEST_ASSERT(canvas.HandleText(u8"你👩‍🚀é", false));
	CRY_TEST_ASSERT(canvas.HandleKey(EKey::Backspace));
	CRY_TEST_ASSERT(canvas.HandleKey(EKey::Left, true));
	string selected;
	CRY_TEST_ASSERT(canvas.CopySelection(selected));
	CRY_TEST_CHECK_EQUAL(selected, string(u8"👩‍🚀"));
	CRY_TEST_ASSERT(canvas.HandleText(u8"好", true));
	CRY_TEST_ASSERT(canvas.HandleText(u8"好", false));
	SBindingValue binding;
	CRY_TEST_ASSERT(canvas.GetBinding("input", binding));
	CRY_TEST_CHECK_EQUAL(binding.text, string(u8"你好"));
	std::vector<size_t> boundaries;
	CRY_TEST_ASSERT(!GetGraphemeBoundaries("\xc0\xaf", boundaries));
}
}
}
