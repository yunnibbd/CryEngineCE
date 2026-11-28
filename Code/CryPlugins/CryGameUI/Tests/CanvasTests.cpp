#include "StdAfx.h"
#include "Canvas/Canvas.h"
#include "Text/UnicodeGraphemes.h"

#include <CryCore/ScopeGuard.h>
#include <CryInput/IInput.h>
#include <CrySystem/ICryPluginManager.h>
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
CRY_TEST(ButtonContentHasOneInputTargetAndPreservesLeafButtons)
{
	const auto definition = CompileTestCanvas(R"(<Canvas version="2" size="240,80" initialFocus="open">
		<Button id="open" size="140,40" action="open" layout="horizontal" focusRight="back">
			<Image id="icon" size="25,40" source="icon.dds"/>
			<Panel id="content" size="115,40"><Label id="caption" size="115,40" bind="caption" bindType="text"/></Panel>
		</Button><Button id="back" size="70,40" position="160,0" text="Back" action="back"/></Canvas>)");
	CRY_TEST_ASSERT(definition);
	if (!definition)
		return;
	SCanvas canvas(definition);
	canvas.SetClientSize(Vec2(240, 80));
	const int button = canvas.FindElement("open");
	const int caption = canvas.FindElement("caption");
	CRY_TEST_ASSERT(canvas.SetBinding("caption", SBindingValue::Text("Inventory")));
	CRY_TEST_CHECK_EQUAL(canvas.states[caption].text, string("Inventory"));
	CRY_TEST_CHECK_EQUAL(definition->elements[caption].stateSourceIndex, button);
	for (float x : { 12.0f, 85.0f })
	{
		const Vec2 point(x / 240, 0.25f);
		const SElement* activated = nullptr;
		CRY_TEST_CHECK_EQUAL(canvas.InspectHitTarget(point), button);
		canvas.HandlePointer(EPointerEvent::Press, point, activated);
		canvas.HandlePointer(EPointerEvent::Release, point, activated);
		CRY_TEST_ASSERT(activated && activated->id == "open" && canvas.ConsumeAction("open") && canvas.PopAction().empty());
	}
	CRY_TEST_ASSERT(canvas.HandleKey(EKey::Right) && canvas.focus == canvas.FindElement("back"));
	CRY_TEST_ASSERT(!CompileTestCanvas(R"(<Canvas version="2" size="200,100"><Button id="outer"><Panel id="p"><Button id="inner"/></Panel></Button></Canvas>)"));
	CRY_TEST_ASSERT(!CompileTestCanvas(R"(<Canvas version="1" size="200,100"><Button id="old" size="60,24"><Label id="child"/></Button></Canvas>)"));
}

CRY_TEST(WrappedSiblingsKeepTheirResponsiveLayoutAndNavigation)
{
	const char* document = R"(<Canvas version="2" size="300,160" scale="expand" initialFocus="a">
		<Panel id="layout" size="0,0" anchorMax="1,1" layout="%s" padding="7,5,9,6" gap="6" columns="3">
		<Button id="before" size="22,18"/>%s<Button id="a" size="50,27" margin="5,1,2,0" flex="1" focusRight="b"/>
		<Label id="label" size="43,20" anchorMax="0.1,0" bind="caption" bindType="text"/>%s
		<Button id="b" size="100,40"/></Panel></Canvas>)";
	for (const char* mode : { "absolute", "horizontal", "vertical", "grid", "overlay", "wrap", "scroll", "scaleToFit" })
	{
		const auto old = CompileTestCanvas(string().Format(document, mode, "", "").c_str());
		const auto wrapped = CompileTestCanvas(string().Format(document, mode,
			"<Panel id=\"group\" layout=\"contents\"><Panel id=\"nested\" layout=\"contents\">", "</Panel></Panel>").c_str());
		CRY_TEST_ASSERT(old && wrapped, mode);
		if (!old || !wrapped)
			continue;
		SCanvas original(old), actual(wrapped);
		for (const Vec2 size : { Vec2(300,160), Vec2(640,200), Vec2(190,320) })
		{
			original.SetClientSize(size); actual.SetClientSize(size);
			original.UpdateLayout(); actual.UpdateLayout();
			for (const char* id : { "before", "a", "label", "b" })
			{
				const SRect& expected = original.states[original.FindElement(id)].visualBounds;
				const SRect& got = actual.states[actual.FindElement(id)].visualBounds;
				CRY_TEST_ASSERT((got.position - expected.position).GetLengthSquared() < 0.0001f, mode);
				CRY_TEST_ASSERT((got.size - expected.size).GetLengthSquared() < 0.0001f, mode);
			}
			const SRect& a = original.states[original.FindElement("a")].visualBounds;
			const SRect& label = original.states[original.FindElement("label")].visualBounds;
			const Vec2 start(std::min(a.position.x, label.position.x), std::min(a.position.y, label.position.y));
			const Vec2 end(std::max(a.position.x + a.size.x, label.position.x + label.size.x),
			               std::max(a.position.y + a.size.y, label.position.y + label.size.y));
			const SRect& group = actual.states[actual.FindElement("group")].visualBounds;
			CRY_TEST_ASSERT((group.position - start).GetLengthSquared() < 0.0001f, mode);
			CRY_TEST_ASSERT((group.size - (end - start)).GetLengthSquared() < 0.0001f, mode);
		}
		CRY_TEST_ASSERT(actual.SetBinding("caption", SBindingValue::Text("Retained")));
		CRY_TEST_ASSERT(actual.HandleKey(EKey::Right) && actual.focus == actual.FindElement("b"));
	}
}

CRY_TEST(ShiftSelectionUsesVisibleOrderAndShrinksBackToItsAnchor)
{
	const auto definition = CompileTestCanvas(R"(<Canvas version="2" size="200,180" initialFocus="table">
		<Table id="table" size="200,160" rowHeight="20" multiSelect="1" action="select">
		<Column field="row.text" text="Name"/></Table></Canvas>)");
	CRY_TEST_ASSERT(definition);
	if (!definition)
		return;
	SCanvas canvas(definition);
	canvas.SetClientSize(Vec2(200,180));
	const SListEntry entries[] = { { 31,"A2" }, { 18,"B1" }, { 11,"A1" }, { 51,"B2" }, { 42,"A3" } };
	CRY_TEST_ASSERT(canvas.SetListEntries(0, entries, CRY_ARRAY_COUNT(entries)));
	const auto click = [&](float y, bool shift)
	{
		const SElement* hit = nullptr;
		const Vec2 pos(0.6f, y / 180.0f);
		canvas.HandlePointer(EPointerEvent::Press, pos, hit, shift);
		canvas.HandlePointer(EPointerEvent::Release, pos, hit);
	};
	click(10, false);
	click(30, false);
	click(90, true);
	const auto& selected = canvas.states[0].selectedRows;
	CRY_TEST_ASSERT(selected.size() == 4 && selected.count(11) && selected.count(31) && selected.count(42) && selected.count(18));
	SListAction change;
	while (canvas.PopListAction(change)) {}
	CRY_TEST_ASSERT(canvas.HandleKey(EKey::Up, true));
	CRY_TEST_ASSERT(selected.size() == 3 && !selected.count(18));
	CRY_TEST_ASSERT(canvas.PopListAction(change) && change.action == "select" && change.key == 42);
	CRY_TEST_ASSERT(canvas.SetListFilter(0, "B"));
	click(50, true);
	CRY_TEST_ASSERT(selected.size() == 1 && selected.count(51));
	click(30, true);
	CRY_TEST_ASSERT(selected.size() == 2 && selected.count(18));
	CRY_TEST_ASSERT(canvas.SetListEntries(0, entries + 1, 2));
	CRY_TEST_ASSERT(selected.size() == 1 && selected.count(18));
}

CRY_TEST(TableCellTemplatesShareGeometryAndDispatchKeyedColumnActions)
{
	const auto document = Parse(R"(<Canvas version="2" size="300,120" initialFocus="table">
		<Table id="table" size="300,120" rowHeight="30" action="select">
		<Column field="row.text" text="Name"/><Column field="left" text="First" cellTemplate="pin.uiwidget"/>
		<Column field="right" text="Second" cellTemplate="pin.uiwidget"/></Table></Canvas>)");
	const auto widget = Parse(R"(<Canvas version="2" size="100,30"><ToggleButton id="pin" size="100,30"
		bind="cell.value" bindType="toggle" action="pin" text="Pin"/></Canvas>)");
	const auto load = [&widget](const char* path) { return std::strcmp(path, "pin.uiwidget") == 0 ? widget : XmlNodeRef(); };
	auto definition = std::make_shared<SCanvasDefinition>();
	SAssetDiagnostic diagnostic;
	const bool valid = CompileCanvasDefinition(document, "test.uicanvas", load, {}, *definition, diagnostic);
	CRY_TEST_ASSERT(valid, diagnostic.message.c_str());
	if (!valid)
		return;
	SCanvas canvas(definition);
	canvas.SetClientSize(Vec2(300,120));
	std::vector<SListEntry> entries(10000);
	for (size_t i = 0; i < entries.size(); ++i)
		entries[i] = { i + 1, "Inventory" };
	CRY_TEST_ASSERT(canvas.SetListEntries(0, entries.data(), entries.size()));
	auto& state = canvas.states[0];
	CRY_TEST_ASSERT(state.cells.size() == 3 && !state.cells[0] && state.cells[1] && state.cells[2]);
	const SElement* activated = nullptr;
	const Vec2 point(0.86f, 75.0f / 120.0f);
	canvas.HandlePointer(EPointerEvent::Press, point, activated);
	canvas.HandlePointer(EPointerEvent::Release, point, activated);
	SListAction action; string field;
	CRY_TEST_ASSERT(canvas.PopListAction(action, &field) && field == "right" && action.key == 2 && action.value.toggle);
	CRY_TEST_ASSERT(canvas.HandleKey(EKey::Left) && canvas.HandleKey(EKey::Activate));
	CRY_TEST_ASSERT(canvas.PopListAction(action, &field) && field == "left" && action.key == 2 && action.value.toggle);
	CRY_TEST_ASSERT(canvas.HandleKey(EKey::Right) && canvas.HandleKey(EKey::Activate));
	CRY_TEST_ASSERT(canvas.PopListAction(action, &field) && field == "right" && action.key == 2 && !action.value.toggle);
	CRY_TEST_ASSERT(state.items[0].fields.empty() && state.items[1].fields.size() == 2);
	document->getChild(0)->getChild(1)->setAttr("cellTemplate", "missing.uiwidget");
	SCanvasDefinition invalid;
	CRY_TEST_ASSERT(!CompileCanvasDefinition(document, "test.uicanvas", load, {}, invalid, diagnostic));
}

CRY_TEST(VisibilitySpecifiesLayoutInputAndPreviewIndependently)
{
	const auto definition = CompileTestCanvas(R"(
		<Canvas version="2" size="320,180" layout="vertical" gap="5">
			<Panel id="header" size="140,60" visibility="hidden" margin="4,3,6,2">
				<Button id="start" position="10,10" size="100,25" action="start"/>
			</Panel>
			<Button id="next" size="100,25" action="next"/>
		</Canvas>)");
	CRY_TEST_ASSERT(definition);
	SCanvas canvas(definition);
	canvas.SetClientSize(Vec2(320, 180));
	canvas.UpdateLayout();
	const int header = canvas.FindElement("header");
	const int start = canvas.FindElement("start");
	const int next = canvas.FindElement("next");
	CRY_TEST_ASSERT(canvas.ParticipatesInLayout(header) && canvas.ParticipatesInLayout(start));
	CRY_TEST_ASSERT(!canvas.IsVisible(header) && !canvas.CanFocus(start));
	CRY_TEST_CHECK_EQUAL(canvas.states[start].visibility.cause, EVisibilityCause::Parent);
	CRY_TEST_CHECK_EQUAL(canvas.states[next].bounds.position.y, 70.0f);
	CRY_TEST_ASSERT(canvas.SetNodeVisibility(header, ENodeVisibility::Visible, true));
	const SElement* action = nullptr;
	const Vec2 pointer(20.0f / 320.0f, 25.0f / 180.0f);
	CRY_TEST_ASSERT(canvas.HandlePointer(EPointerEvent::Press, pointer, action));
	CRY_TEST_CHECK_EQUAL(canvas.focus, start);
	CRY_TEST_ASSERT(canvas.SetNodeVisibility(header, ENodeVisibility::Collapsed, true));
	CRY_TEST_ASSERT(!canvas.ParticipatesInLayout(start) && canvas.focus < 0 && canvas.pressed < 0);
	CRY_TEST_CHECK_EQUAL(canvas.states[next].bounds.position.y, 0.0f);
	canvas.HandlePointer(EPointerEvent::Release, pointer, action);
	CRY_TEST_ASSERT(!action && !canvas.ConsumeAction("start"));
	CRY_TEST_ASSERT(canvas.SetNodeVisibility(header, ENodeVisibility::Inherit, true));
	CRY_TEST_CHECK_EQUAL(canvas.states[next].bounds.position.y, 70.0f);
	CRY_TEST_ASSERT(!canvas.IsVisible(header));
}

CRY_TEST(HitPolicyPassesThroughAnOverlayAndCanAllowChildren)
{
	const auto definition = CompileTestCanvas(R"(
		<Canvas version="2" size="320,180">
			<Button id="base" size="320,180" action="base"/>
			<Panel id="decor" size="320,180" hitTest="none">
				<Button id="blocked" size="320,180" action="blocked"/>
			</Panel>
			<Panel id="group" size="320,180" hitTest="childrenOnly">
				<Button id="child" size="120,80" action="child"/>
			</Panel>
			<Image id="cover" size="320,180" source="cover.dds" hitTest="none"/>
		</Canvas>)");
	CRY_TEST_ASSERT(definition);
	SCanvas canvas(definition);
	canvas.SetClientSize(Vec2(320, 180));
	const SElement* action = nullptr;
	CRY_TEST_ASSERT(canvas.HandlePointer(EPointerEvent::Press, Vec2(0.6f, 0.5f), action));
	CRY_TEST_ASSERT(canvas.HandlePointer(EPointerEvent::Release, Vec2(0.6f, 0.5f), action));
	CRY_TEST_ASSERT(action && canvas.ConsumeAction("base"));
	CRY_TEST_ASSERT(canvas.HandlePointer(EPointerEvent::Press, Vec2(0.2f, 0.2f), action));
	CRY_TEST_ASSERT(canvas.HandlePointer(EPointerEvent::Release, Vec2(0.2f, 0.2f), action));
	CRY_TEST_ASSERT(action && canvas.ConsumeAction("child"));
	CRY_TEST_ASSERT(!canvas.ConsumeAction("blocked"));
}

CRY_TEST(GridPlacementAndAlignmentAgreeWithHitTesting)
{
	const auto definition = CompileTestCanvas(R"(
		<Canvas version="2" size="300,160" layout="grid" columns="3" gap="10">
			<Button id="automatic" size="40,20" slotAlignX="center" action="select"/>
			<Label id="header" gridCell="0,0" gridSpan="3,1" size="160,30" slotAlignX="stretch" margin="5,0,5,0"/>
			<Panel id="summary" gridCell="2,1" gridSpan="1,2" size="80,60" slotAlignY="stretch"/>
			<Button id="second" size="50,20"/>
		</Canvas>)");
	CRY_TEST_ASSERT(definition);
	if (!definition)
		return;
	SCanvas canvas(definition);
	canvas.SetClientSize(Vec2(300, 160));
	canvas.UpdateLayout();
	const int automatic = canvas.FindElement("automatic");
	const int header = canvas.FindElement("header");
	const int summary = canvas.FindElement("summary");
	CRY_TEST_CHECK_CLOSE(canvas.states[header].bounds.size.x, 290.0f, 0.001f);
	CRY_TEST_CHECK_CLOSE(canvas.states[automatic].bounds.position.x, 26.6667f, 0.001f);
	CRY_TEST_CHECK_CLOSE(canvas.states[automatic].bounds.position.y, 40.0f, 0.001f);
	CRY_TEST_CHECK_CLOSE(canvas.states[summary].bounds.size.y, 60.0f, 0.001f);
	CRY_TEST_CHECK_EQUAL(canvas.InspectHitTarget(Vec2(45.0f / 300, 45.0f / 160)), automatic);
	CRY_TEST_ASSERT(canvas.SetNodeVisibility(header, ENodeVisibility::Collapsed, true));
	CRY_TEST_CHECK_CLOSE(canvas.states[automatic].bounds.position.y, 0.0f, 0.001f);
	CRY_TEST_ASSERT(!CompileTestCanvas(R"(
		<Canvas version="2" size="300,160" layout="grid" columns="2">
			<Panel id="invalid" gridSpan="3,1"/>
		</Canvas>)"));
}

CRY_TEST(ProjectContractValidatesNativeFieldsAndActions)
{
	const auto contract = Parse(R"(<GameUIContract>
		<Binding name="caption" type="text"/>
		<Action name="confirm"/>
	</GameUIContract>)");
	const auto load = [contract](const char*) { return contract; };
	const auto ok = Parse(R"(<Canvas version="2" size="320,180" contract="contract.xml">
		<Button id="ok" size="100,30" bind="caption" bindType="text" action="confirm"/>
	</Canvas>)");
	SAssetDiagnostic diagnostic;
	SCanvasDefinition compiled;
	CRY_TEST_ASSERT(CompileCanvasDefinition(ok, "test.uicanvas", load, {}, compiled, diagnostic));
	ok->getChild(0)->setAttr("action", "missing");
	CRY_TEST_ASSERT(!CompileCanvasDefinition(ok, "test.uicanvas", load, {}, compiled, diagnostic));
	ok->getChild(0)->setAttr("action", "confirm");
	contract->getChild(0)->setAttr("type", "number");
	CRY_TEST_ASSERT(!CompileCanvasDefinition(ok, "test.uicanvas", load, {}, compiled, diagnostic));
}

CRY_TEST(LegacyGroupsAndAspectConstraintsRemainIndependent)
{
	const auto definition = CompileTestCanvas(R"(
		<Canvas version="2" size="320,180" layout="horizontal">
			<Panel id="primary" group="menu" hidden="1" size="120,100" margin="5,0,7,0" aspectRatio="2"/>
			<Panel id="sibling" group="menu" size="50,40"/>
			<Panel id="after" size="50,40"/>
		</Canvas>)");
	CRY_TEST_ASSERT(definition);
	SCanvas canvas(definition);
	canvas.SetClientSize(Vec2(320, 180));
	canvas.UpdateLayout();
	const int primary = canvas.FindElement("primary");
	const int sibling = canvas.FindElement("sibling");
	const int after = canvas.FindElement("after");
	CRY_TEST_ASSERT(!canvas.IsVisible(primary) && !canvas.IsVisible(sibling));
	CRY_TEST_ASSERT(canvas.SetNodeVisibility(primary, ENodeVisibility::Visible, true));
	CRY_TEST_ASSERT(canvas.IsVisible(primary) && !canvas.IsVisible(sibling));
	CRY_TEST_CHECK_EQUAL(canvas.states[primary].bounds.size.y, 60.0f);
	CRY_TEST_CHECK_EQUAL(canvas.states[after].bounds.position.x, 132.0f);
	canvas.SetGroupVisible("menu", true);
	CRY_TEST_ASSERT(canvas.IsVisible(sibling));
	CRY_TEST_CHECK_EQUAL(canvas.states[after].bounds.position.x, 182.0f);
}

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

CRY_TEST(TableUsesTheSameVariableRowsForDrawingSelectionAndSorting)
{
	const auto definition = CompileTestCanvas(R"(
		<Canvas version="2" size="320,180">
			<Table id="table" size="320,160" rowHeight="24" rowHeightField="height" multiSelect="1" action="item">
				<Column field="row.text" text="Item"/>
				<Column field="quantity" text="Quantity"/>
			</Table>
		</Canvas>)");
	CRY_TEST_ASSERT(definition);
	SCanvas canvas(definition);
	canvas.SetClientSize(Vec2(320, 180));
	const SListField a[] = { { "quantity", SBindingValue::Number(12) }, { "height", SBindingValue::Number(40) } };
	const SListField b[] = { { "quantity", SBindingValue::Number(2) }, { "height", SBindingValue::Number(20) } };
	const SListEntry entries[] = { { 21, "Toolkit", 0, a, 2 }, { 99, "Rations", 0, b, 2 } };
	CRY_TEST_ASSERT(canvas.SetListEntries(0, entries, 2));
	const SElement* action = nullptr;
	auto click = [&](float x, float y)
	{
		canvas.HandlePointer(EPointerEvent::Press, Vec2(x / 320, y / 180), action);
		canvas.HandlePointer(EPointerEvent::Release, Vec2(x / 320, y / 180), action);
	};
	click(30, 62);
	click(30, 65);
	CRY_TEST_ASSERT(canvas.states[0].selectedRows.count(21) == 1 && canvas.states[0].selectedRows.count(99) == 1);
	click(230, 10);
	CRY_TEST_CHECK_EQUAL(canvas.states[0].ListItem(definition->elements[0], 0).key, uint64(99));
	CRY_TEST_CHECK_EQUAL(canvas.states[0].ListRowStart(definition->elements[0], 1), 20.0f);
	CRY_TEST_ASSERT(canvas.SetListFilter(0, "tool"));
	CRY_TEST_CHECK_EQUAL(canvas.states[0].ListCount(definition->elements[0]), size_t(1));
	CRY_TEST_CHECK_EQUAL(canvas.states[0].ListItem(definition->elements[0], 0).key, uint64(21));
	CRY_TEST_CHECK_EQUAL(canvas.states[0].selectedRows.size(), size_t(2));
}

CRY_TEST(NamedClipsAndTypedBindingsPreserveDefaultNavigation)
{
	const auto definition = CompileTestCanvas(R"(
		<Canvas version="2" size="320,180">
			<Button id="second" position="0,0" size="100,36" tabIndex="2" action="accept"/>
			<Button id="first" position="120,0" size="100,36" tabIndex="1" focusDown="second"/>
			<ProgressBar id="health" position="15,54" size="280,30" bind="health" bindType="number" bindingMode="modelToView" bindingScale="100">
				<Track animation="damage" property="offset"><Key time="0" value="0,0"/><Key time="1" value="20,0"/></Track>
				<Track animation="heal" property="offset"><Key time="0" value="0,0"/><Key time="1" value="-10,0"/></Track>
			</ProgressBar>
		</Canvas>)");
	CRY_TEST_ASSERT(definition);
	SCanvas canvas(definition);
	canvas.SetClientSize(Vec2(320, 180));
	CRY_TEST_ASSERT(canvas.HandleKey(EKey::Next));
	CRY_TEST_CHECK_EQUAL(canvas.focus, canvas.FindElement("first"));
	CRY_TEST_ASSERT(canvas.HandleKey(EKey::Down));
	CRY_TEST_CHECK_EQUAL(canvas.focus, canvas.FindElement("second"));
	SBindingValue value;
	CRY_TEST_ASSERT(canvas.SetBinding("health", SBindingValue::Number(65)) && canvas.GetBinding("health", value));
	CRY_TEST_CHECK_CLOSE(value.number, 65.0f, 0.001f);
	const int health = canvas.FindElement("health");
	CRY_TEST_CHECK_CLOSE(canvas.states[health].visualBounds.position.x, 15.0f, 0.001f);
	CRY_TEST_ASSERT(canvas.PreviewNamedAnimation("damage"));
	canvas.SetPlayback(ECanvasPlaybackState::Paused, 0.5f);
	CRY_TEST_CHECK_CLOSE(canvas.states[health].visualBounds.position.x, 25.0f, 0.001f);
	canvas.SetPlayback(ECanvasPlaybackState::Live);
	CRY_TEST_ASSERT(canvas.PlayNamedAnimation("heal", false));
	canvas.UpdateVisuals(0.5f);
	CRY_TEST_CHECK_CLOSE(canvas.states[health].visualBounds.position.x, 10.0f, 0.001f);
}

CRY_TEST(AnimationCurvesAndCuesShareTheVisualHitGeometry)
{
	const auto definition = CompileTestCanvas(R"(
		<Canvas version="2" size="320,180">
			<Cue animation="motion" time="0.5" action="halfway"/>
			<Panel id="pivot" position="90,90" size="100,20">
				<Track animation="motion" property="rotation"><Key time="0" value="0"/><Key time="1" value="90"/></Track>
				<Track animation="motion" property="scaleXY"><Key time="0" value="1,1"/><Key time="1" value="2,1"/></Track>
				<Button id="button" position="10,5" size="20,10"/>
			</Panel>
			<Panel id="curve" position="0,150" size="10,10">
				<Track animation="motion" property="offset"><Key time="0" value="0,0" curve="0.333333,0,0.666667,0"/><Key time="1" value="80,0"/></Track>
			</Panel>
		</Canvas>)");
	CRY_TEST_ASSERT(definition);
	SCanvas canvas(definition);
	canvas.SetClientSize(Vec2(320, 180));
	const int button = canvas.FindElement("button");
	const int curve = canvas.FindElement("curve");
	CRY_TEST_ASSERT(canvas.PreviewNamedAnimation("motion"));
	canvas.SetPlayback(ECanvasPlaybackState::Paused, 0.5f);
	CRY_TEST_CHECK_CLOSE(canvas.states[curve].visualBounds.position.x, 10.0f, 0.01f);
	CRY_TEST_ASSERT(!canvas.ConsumeAction("halfway"));
	canvas.SetPlayback(ECanvasPlaybackState::Live);
	CRY_TEST_ASSERT(canvas.PlayNamedAnimation("motion", false));
	canvas.UpdateVisuals(0.5f);
	CRY_TEST_ASSERT(canvas.ConsumeAction("halfway"));
	canvas.UpdateVisuals(0.5f);
	const SElementState& state = canvas.states[button];
	const SRect bounds = state.geometryTransform.Bounds(state.visualBounds);
	CRY_TEST_CHECK_CLOSE(bounds.position.x, 135.0f, 0.01f);
	CRY_TEST_CHECK_CLOSE(bounds.position.y, 20.0f, 0.01f);
	CRY_TEST_CHECK_CLOSE(bounds.size.y, 40.0f, 0.01f);
	CRY_TEST_CHECK_EQUAL(canvas.InspectHitTarget(Vec2(140.0f / 320, 40.0f / 180)), button);
	CRY_TEST_CHECK_EQUAL(canvas.InspectHitTarget(Vec2(110.0f / 320, 100.0f / 180)), -1);
	CRY_TEST_ASSERT(!canvas.ConsumeAction("halfway"));
	CRY_TEST_ASSERT(canvas.PlayNamedAnimation("motion", true));
	canvas.UpdateVisuals(0.5f);
	CRY_TEST_ASSERT(canvas.ConsumeAction("halfway"));
}

CRY_TEST(ColorTrackSamplesUseStraightRGBAForAuthoring)
{
	const auto definition = CompileTestCanvas(R"(<Canvas version="2" size="200,100">
		<Panel id="card" size="100,40">
			<Track property="color"><Key time="0" value="#11223300"/><Key time="0.5" value="#FF000080"/><Key time="1" value="#0000FFFF"/></Track>
		</Panel></Canvas>)");
	CRY_TEST_ASSERT(definition);
	SCanvas canvas(definition);
	Vec4 sample(ZERO);
	CRY_TEST_ASSERT(canvas.SampleAnimationTrack("card", nullptr, nullptr, ETrackProperty::Color, 0.0f, sample));
	CRY_TEST_ASSERT(sample.x == 0 && sample.y == 0 && sample.z == 0 && sample.w == 0);
	CRY_TEST_ASSERT(canvas.SampleAnimationTrack("card", nullptr, nullptr, ETrackProperty::Color, 0.75f, sample));
	CRY_TEST_CHECK_CLOSE(sample.x, 64.0f * 255.0f / 191.5f, 0.001f);
	CRY_TEST_CHECK_CLOSE(sample.y, 0.0f, 0.001f);
	CRY_TEST_CHECK_CLOSE(sample.z, 127.5f * 255.0f / 191.5f, 0.001f);
	CRY_TEST_CHECK_CLOSE(sample.w, 191.5f, 0.001f);
}

CRY_TEST(NumericAnimationInputsComposeWithClipsAndUseTheSamePreviewGeometry)
{
	const auto definition = CompileTestCanvas(R"(
		<Canvas version="2" size="200,100">
			<Panel id="parent" position="10,20" size="100,60" clip="1">
				<Panel id="moving" size="20,20" clip="1">
					<Track input="spread" property="offset"><Key time="0" value="0,0"/><Key time="1" value="60,0"/></Track>
					<Track input="aim" property="opacity"><Key time="0" value="1"/><Key time="1" value="0"/></Track>
					<Track animation="flash" property="offset"><Key time="0" value="0,0"/><Key time="1" value="10,0"/></Track>
					<Button id="child" size="20,20" />
				</Panel>
			</Panel>
		</Canvas>)");
	CRY_TEST_ASSERT(definition);
	SCanvas canvas(definition);
	canvas.SetClientSize(Vec2(200, 100));
	const int moving = canvas.FindElement("moving");
	const int child = canvas.FindElement("child");
	CRY_TEST_CHECK_CLOSE(definition->animationDuration, 0.0f, 0.001f);
	Vec4 sample(ZERO);
	CRY_TEST_ASSERT(canvas.SampleAnimationTrack("moving", "flash", nullptr, ETrackProperty::Offset, 0.4f, sample));
	CRY_TEST_CHECK_CLOSE(sample.x, 4.0f, 0.001f);
	CRY_TEST_ASSERT(canvas.SampleAnimationTrack("moving", nullptr, "spread", ETrackProperty::Offset, 0.4f, sample));
	CRY_TEST_CHECK_CLOSE(sample.x, 24.0f, 0.001f);
	CRY_TEST_ASSERT(!canvas.SampleAnimationTrack("moving", nullptr, nullptr, ETrackProperty::Offset, 0.4f, sample));
	CRY_TEST_ASSERT(canvas.SetBinding("spread", SBindingValue::Number(0.5f)));
	CRY_TEST_CHECK_CLOSE(canvas.states[moving].visualBounds.position.x, 40.0f, 0.001f);
	CRY_TEST_CHECK_CLOSE(canvas.states[child].visualClip.position.x, 40.0f, 0.001f);
	CRY_TEST_ASSERT(canvas.SetBinding("aim", SBindingValue::Number(0.25f)));
	CRY_TEST_CHECK_CLOSE(canvas.states[child].opacity, 0.75f, 0.001f);
	CRY_TEST_ASSERT(canvas.PreviewNamedAnimation("flash"));
	canvas.SetPlayback(ECanvasPlaybackState::Paused, 0.5f);
	CRY_TEST_CHECK_CLOSE(canvas.states[moving].visualBounds.position.x, 45.0f, 0.001f);
	CRY_TEST_ASSERT(!canvas.SetBinding("spread", SBindingValue::Toggle(false)));
	CRY_TEST_ASSERT(canvas.SetBinding("spread", SBindingValue::Number(2.0f)));
	SBindingValue value;
	CRY_TEST_ASSERT(canvas.GetBinding("spread", value));
	CRY_TEST_CHECK_CLOSE(value.number, 1.0f, 0.001f);
	CRY_TEST_CHECK_CLOSE(canvas.states[moving].visualBounds.position.x, 75.0f, 0.001f);
	CRY_TEST_ASSERT(!canvas.PreviewNamedAnimation("spread"));
}

CRY_TEST(ThemeSpacingAndStateClipsShareMeasuredHitGeometry)
{
	auto definition = std::make_shared<SCanvasDefinition>();
	SAssetDiagnostic diagnostic;
	const auto styles = Parse(R"(<Styles version="2" font="font.ttf"><Style id="theme" margin="5,4,0,0" mask="rounded" maskRadius="3"/></Styles>)");
	const auto asset = Parse(R"(
		<Canvas version="2" size="200,100" styles="theme.uistyle" transitionInAnimation="enter">
			<Button id="action" size="72,24" style="theme" hoverAnimation="enter" action="ok">
				<Track animation="enter" property="offset"><Key time="0" value="0,0"/><Key time="1" value="12,0"/></Track>
			</Button>
			<Button id="next" position="100,0" size="72,24" margin="8,0,0,0" style="theme"/>
		</Canvas>)");
	const bool compiled = CompileCanvasDefinition(asset, "test.uicanvas", [styles](const char*) { return styles; }, {}, *definition, diagnostic);
	CRY_TEST_CHECK_EQUAL(diagnostic.message, string());
	CRY_TEST_ASSERT(compiled);
	if (!compiled)
		return;
	CRY_TEST_CHECK_EQUAL(definition->font, string("font.ttf"));
	SCanvas canvas(definition);
	canvas.SetClientSize(Vec2(200, 100));
	canvas.UpdateLayout();
	const int action = canvas.FindElement("action");
	const int next = canvas.FindElement("next");
	CRY_TEST_ASSERT(action >= 0 && next >= 0);
	if (action < 0 || next < 0)
		return;
	CRY_TEST_CHECK_CLOSE(canvas.states[next].bounds.position.x, 108.0f, 0.01f);
	CRY_TEST_CHECK_CLOSE(canvas.states[action].bounds.position.x, 5.0f, 0.01f);
	const SElement* invoked = nullptr;
	canvas.HandlePointer(EPointerEvent::Move, Vec2(0.2f, 0.15f), invoked);
	canvas.UpdateVisuals(0.5f);
	CRY_TEST_CHECK_CLOSE(canvas.states[action].visualBounds.position.x, 11.0f, 0.01f);
	CRY_TEST_CHECK_EQUAL(canvas.InspectHitTarget(Vec2(0.2f, 0.15f)), action);
	CRY_TEST_CHECK_EQUAL(canvas.InspectHitTarget(Vec2(0.03f, 0.15f)), -1);
}

CRY_TEST(ScaleBoxFoldoutRangeAndKeyCaptureUseResolvedGeometry)
{
	const auto definition = CompileTestCanvas(R"(
		<Canvas version="2" size="400,300">
			<ScaleBox id="scale" size="400,200" referenceSize="200,100">
				<Foldout id="fold" size="100,0" layout="vertical">
					<ToggleButton id="title" size="100,20" text="Details"/>
					<Panel id="contents" size="100,40" visibilitySource="title" visibilityValue="on">
						<Button id="child" size="100,40" action="show"/>
					</Panel>
				</Foldout>
			</ScaleBox>
			<KeySelector id="key" position="0,210" size="200,30" bind="key" bindType="text" action="changed"/>
			<RangeSlider id="range" position="0,250" size="200,25" value="0.25" upperValue="0.75"/>
		</Canvas>)");
	CRY_TEST_ASSERT(definition);
	SCanvas canvas(definition);
	canvas.SetClientSize(Vec2(400, 300));
	const SElement* action = nullptr;
	auto click = [&](float x, float y)
	{
		canvas.HandlePointer(EPointerEvent::Press, Vec2(x / 400, y / 300), action);
		canvas.HandlePointer(EPointerEvent::Release, Vec2(x / 400, y / 300), action);
	};
	canvas.UpdateLayout();
	CRY_TEST_ASSERT(!canvas.IsVisible(canvas.FindElement("child")));
	const int title = canvas.FindElement("title");
	CRY_TEST_ASSERT(title >= 0);
	if (title < 0)
		return;
	CRY_TEST_CHECK_CLOSE(canvas.states[title].visualBounds.size.x, 200.0f, 0.01f);
	CRY_TEST_CHECK_CLOSE(canvas.states[title].visualBounds.position.y, 0.0f, 0.01f);
	CRY_TEST_CHECK_CLOSE(canvas.states[title].visualBounds.size.y, 40.0f, 0.01f);
	click(150, 25);
	CRY_TEST_CHECK_EQUAL(canvas.focus, title);
	CRY_TEST_ASSERT(canvas.states[title].checked);
	CRY_TEST_ASSERT(canvas.IsVisible(canvas.FindElement("child")));
	click(150, 55);
	CRY_TEST_ASSERT(canvas.ConsumeAction("show"));
	click(40, 225);
	CRY_TEST_ASSERT(canvas.IsCapturingKey() && !canvas.HasTextFocus() && canvas.CaptureNamedKey("Ctrl+K"));
	SBindingValue value;
	CRY_TEST_ASSERT(canvas.GetBinding("key", value) && value.text == "Ctrl+K" && canvas.ConsumeAction("changed"));
	click(180, 263);
	CRY_TEST_CHECK_CLOSE(canvas.states[canvas.FindElement("range")].upperValue, 0.90f, 0.001f);
	CRY_TEST_CHECK_CLOSE(canvas.states[canvas.FindElement("range")].value, 0.25f, 0.001f);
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
	CRY_TEST_ASSERT(canvas.HandleKey(EKey::Cancel));
	CRY_TEST_CHECK_EQUAL(canvas.PopAction(), string("back"));
	CRY_TEST_ASSERT(canvas.PopInputGroup());
	CRY_TEST_CHECK_EQUAL(canvas.focus, previous);
	CRY_TEST_ASSERT(!canvas.HandleKey(EKey::Cancel));
}

CRY_TEST(CanvasV2ValidatesTypesAndWidgetCycles)
{
	const char* const rangeCases[] = {
		R"(<Canvas version="1" size="320,180"><Label id="label" position="0,0" size="100,40" fontSize="6" letterSpacing="0" stateDuration="0"/></Canvas>)",
		R"(<Canvas version="1" size="320,180"><Label id="label" position="0,0" size="100,40" fontSize="96" letterSpacing="24" stateDuration="5"/></Canvas>)",
		R"(<Canvas version="2" size="320,180"><Label id="label" size="100,40" /></Canvas>)"
	};
	for (const char* xml : rangeCases)
		CRY_TEST_ASSERT(CompileTestCanvas(xml));
	for (const char* attribute : { "fontSize=\"5.9\"", "fontSize=\"96.1\"", "letterSpacing=\"24.1\"", "stateDuration=\"5.1\"",
	                              "stateDuration=\"oops\"", "fontSize=\"32px\"", "letterSpacing=\"nan\"", "tabIndex=\"1.5\"",
	                              "position=\"1,2px\"", "anchorMax=\"0,1,1\"", "margin=\"0,1,2\"" })
	{
		string xml;
		xml.Format("<Canvas version=\"2\" size=\"320,180\"><Label id=\"label\" size=\"100,40\" %s/></Canvas>", attribute);
		CRY_TEST_ASSERT(!CompileTestCanvas(xml.c_str()));
	}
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

CRY_TEST(ChoiceVisibilityFollowsInputAndProgrammaticSelection)
{
	const auto definition = CompileTestCanvas(R"(
		<Canvas version="2" size="320,180" initialFocus="device">
			<Dropdown id="device" size="120,28" choiceStepper="1" bind="device" bindType="text">
				<Choice id="keyboard" text="Keyboard"/><Choice id="controller" text="Controller"/>
			</Dropdown>
			<Dropdown id="mode" position="0,35" size="120,28" choiceStepper="1">
				<Choice id="foot" text="On foot"/><Choice id="vehicle" text="In vehicle"/>
			</Dropdown>
			<Panel id="keyboardPanel" visibilitySource="device" visibilityValue="keyboard" size="160,150" position="140,0">
				<Button id="onFoot" visibilitySource="mode" visibilityValue="foot" size="120,40" action="foot"/>
			</Panel>
			<Panel id="controllerPanel" visibilitySource="device" visibilityValue="controller" size="160,150" position="140,0">
				<Button id="inVehicle" visibilitySource="mode" visibilityValue="vehicle" size="120,40" action="vehicle"/>
			</Panel>
		</Canvas>)");
	CRY_TEST_ASSERT(definition);
	SCanvas canvas(definition);
	canvas.SetClientSize(Vec2(320, 180));
	canvas.UpdateLayout();
	const int onFoot = canvas.FindElement("onFoot");
	const int inVehicle = canvas.FindElement("inVehicle");
	CRY_TEST_ASSERT(canvas.IsVisible(onFoot) && !canvas.IsVisible(inVehicle));
	CRY_TEST_ASSERT(canvas.HandleKey(EKey::Right));
	CRY_TEST_ASSERT(!canvas.IsVisible(onFoot) && !canvas.IsVisible(inVehicle));
	const SElement* activated = nullptr;
	const Vec2 modeArrow(111.0f / 320.0f, 49.0f / 180.0f);
	CRY_TEST_ASSERT(canvas.HandlePointer(EPointerEvent::Press, modeArrow, activated));
	CRY_TEST_ASSERT(canvas.HandlePointer(EPointerEvent::Release, modeArrow, activated));
	CRY_TEST_ASSERT(!canvas.IsVisible(onFoot) && canvas.IsVisible(inVehicle));
	CRY_TEST_ASSERT(canvas.SetBinding("device", SBindingValue::Text("keyboard")));
	CRY_TEST_ASSERT(!canvas.IsVisible(onFoot) && !canvas.IsVisible(inVehicle));
	CRY_TEST_ASSERT(canvas.HandleKey(EKey::Left));
	CRY_TEST_ASSERT(canvas.IsVisible(onFoot) && !canvas.IsVisible(inVehicle));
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

CRY_TEST(CanvasScenePlaybackKeepsMaskedInputAndStateInSync)
{
	const auto definition = CompileTestCanvas(R"(
		<Canvas version="2" size="400,200" tooltipTarget="hint" transitionDuration="0.27" transitionOffset="-30,0">
			<Panel id="frame" size="100,80" mask="rounded" maskRadius="24">
				<Panel id="fade" size="100,80" mask="soft" maskFeather="10,0,10,0">
					<Button id="one" size="100,80" action="one" color="#000000" hoverColor="#FFFFFF"
					        stateDuration="0.2" textAlign="left" letterSpacing="2" tooltip="First">
						<Translation locale="zh-CN" tooltip="第一项"/>
					</Button>
				</Panel>
			</Panel>
			<Button id="two" position="112,0" size="80,80" action="two" tooltip="Second"/>
			<Panel id="loop" position="0,100" size="20,30" blend="screen" playback="loop" animateOnShow="1">
				<Track property="offset" easing="linear"><Key time="0" value="0,0"/><Key time="1" value="80,0"/></Track>
			</Panel>
			<Panel id="ping" position="120,100" size="20,30" blend="add" playback="pingPong" animateOnShow="1">
				<Track property="offset" easing="linear"><Key time="0" value="0,0"/><Key time="1" value="80,0"/></Track>
			</Panel>
			<Label id="hint" position="0,150" size="200,40" textAlignTop="1"/>
		</Canvas>)");
	CRY_TEST_ASSERT(definition);
	SCanvas canvas(definition);
	canvas.SetClientSize(Vec2(400, 200));
	canvas.UpdateLayout();
	const int one = canvas.FindElement("one");
	const int loop = canvas.FindElement("loop");
	const int ping = canvas.FindElement("ping");
	CRY_TEST_CHECK_CLOSE(definition->transitionDuration, 0.27f, 0.001f);
	CRY_TEST_CHECK_EQUAL(definition->transitionOffset.x, -30.0f);
	CRY_TEST_ASSERT(definition->elements[one].textAlignment == ETextAlignment::Left);
	CRY_TEST_ASSERT(!definition->elements[one].textAlignTop);
	CRY_TEST_ASSERT(definition->elements[canvas.FindElement("hint")].textAlignTop);
	CRY_TEST_CHECK_EQUAL(definition->elements[one].letterSpacing, 2.0f);
	CRY_TEST_ASSERT(definition->elements[loop].blend == EUIBlendMode::Screen);
	CRY_TEST_CHECK_EQUAL(canvas.InspectElement(Vec2(0.005f, 0.01f)), -1);
	CRY_TEST_CHECK_EQUAL(canvas.InspectElement(Vec2(0.1f, 0.1f)), one);

	const SElement* activated = nullptr;
	CRY_TEST_ASSERT(!canvas.HandlePointer(EPointerEvent::Press, Vec2(0.005f, 0.01f), activated));
	const uint32 normal = canvas.states[one].stateColor;
	CRY_TEST_ASSERT(canvas.HandlePointer(EPointerEvent::Move, Vec2(0.1f, 0.1f), activated));
	canvas.UpdateVisuals(0.1f);
	const uint32 midway = canvas.states[one].stateColor;
	CRY_TEST_ASSERT(midway != normal && midway != definition->elements[one].hoverColor);
	canvas.UpdateVisuals(0.1f);
	CRY_TEST_CHECK_EQUAL(canvas.states[one].stateColor, definition->elements[one].hoverColor);
	CRY_TEST_CHECK_EQUAL(canvas.ResolveTooltip("zh-CN"), string(u8"第一项"));
	CRY_TEST_ASSERT(canvas.HandleKey(EKey::Next));
	CRY_TEST_CHECK_EQUAL(canvas.ResolveTooltip("en"), string("First"));
	CRY_TEST_ASSERT(canvas.HandlePointer(EPointerEvent::Move, Vec2(0.1f, 0.1f), activated));
	CRY_TEST_ASSERT(canvas.HandleKey(EKey::Next));
	CRY_TEST_CHECK_EQUAL(canvas.ResolveTooltip("en"), string("Second"));

	canvas.SetPlayback(ECanvasPlaybackState::Paused, 1.25f);
	canvas.UpdateVisuals(0.5f);
	CRY_TEST_CHECK_EQUAL(canvas.Playback().duration, 2.0f);
	CRY_TEST_CHECK_EQUAL(canvas.Playback().time, 1.25f);
	CRY_TEST_CHECK_CLOSE(canvas.states[loop].visualBounds.position.x, 20.0f, 0.001f);
	CRY_TEST_CHECK_CLOSE(canvas.states[ping].visualBounds.position.x, 180.0f, 0.001f);
	canvas.SetPlayback(ECanvasPlaybackState::Playing);
	canvas.UpdateVisuals(0.25f);
	CRY_TEST_CHECK_CLOSE(canvas.states[loop].visualBounds.position.x, 40.0f, 0.001f);
	CRY_TEST_CHECK_CLOSE(canvas.states[ping].visualBounds.position.x, 160.0f, 0.001f);
}

CRY_TEST(InitialFocusAndLinkedCaptionsFollowNativeValueControls)
{
	const auto definition = CompileTestCanvas(R"(
		<Canvas version="2" size="400,200" initialFocus="difficulty" scrimWidth="0.5" scrimColor="#000000A1">
			<Label id="caption" size="100,38" text="Difficulty" stateSource="difficulty" focusedTextColor="#00A3CE"/>
			<Dropdown id="difficulty" position="100,0" size="245,38" fontSize="18" choiceStepper="1"
			          focusedTextColor="#00A3CE" focusStroke="0" bind="settings.difficulty" bindType="text">
				<Choice id="easy" text="Easy"/><Choice id="normal" text="Normal"/><Choice id="hard" text="Hard"/>
			</Dropdown>
			<Slider id="volume" position="100,52" size="245,38" fontSize="18" valueScale="1" value="0.5" step="0.1"/>
			<List id="modes" position="100,104" size="245,38" fontSize="18" choiceStepper="1"
			      selectFirst="1" action="mode"/>
		</Canvas>)");
	CRY_TEST_ASSERT(definition);
	if (!definition)
		return;
	SCanvas canvas(definition);
	canvas.SetClientSize(Vec2(400, 200));
	canvas.UpdateLayout();
	CRY_TEST_CHECK_EQUAL(canvas.pageScrim.width, 0.5f);
	CRY_TEST_CHECK_EQUAL(canvas.focus, canvas.FindElement("difficulty"));
	CRY_TEST_CHECK_EQUAL(canvas.states[0].stateTextColor, *definition->elements[0].focusedTextColor);
	CRY_TEST_ASSERT(canvas.HandleKey(EKey::Right));
	SBindingValue value;
	CRY_TEST_ASSERT(canvas.GetBinding("settings.difficulty", value));
	CRY_TEST_CHECK_EQUAL(value.text, string("normal"));
	const SElement* activated = nullptr;
	CRY_TEST_ASSERT(canvas.HandlePointer(EPointerEvent::Press, Vec2(0.10f, 0.08f), activated));
	CRY_TEST_ASSERT(canvas.HandlePointer(EPointerEvent::Release, Vec2(0.10f, 0.08f), activated));
	CRY_TEST_ASSERT(canvas.GetBinding("settings.difficulty", value));
	CRY_TEST_CHECK_EQUAL(value.text, string("normal"));

	CRY_TEST_ASSERT(canvas.HandlePointer(EPointerEvent::Press, Vec2(0.83f, 0.34f), activated));
	CRY_TEST_ASSERT(canvas.HandlePointer(EPointerEvent::Release, Vec2(0.83f, 0.34f), activated));
	CRY_TEST_CHECK_CLOSE(canvas.states[canvas.FindElement("volume")].value, 0.6f, 0.001f);
	canvas.states[canvas.FindElement("modes")].items = { { 7, "1280 x 720" }, { 12, "1920 x 1080" } };
	canvas.states[canvas.FindElement("modes")].selectedRow = 7;
	CRY_TEST_ASSERT(canvas.HandleKey(EKey::Next));
	CRY_TEST_ASSERT(canvas.HandleKey(EKey::Right));
	CRY_TEST_CHECK_EQUAL(canvas.states[canvas.FindElement("modes")].selectedRow, uint64(12));
	CRY_TEST_CHECK_EQUAL(canvas.PopAction(), string("mode"));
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

CRY_TEST(KeyedListKeepsVisualSelectionAndQueuesActionsInOrder)
{
	const auto definition = CompileTestCanvas(R"(
		<Canvas version="2" size="320,180">
			<List id="rows" size="120,45" rowHeight="20" action="picked"/>
			<Button id="confirm" position="0,70" size="120,45" action="confirm"/>
		</Canvas>)");
	CRY_TEST_ASSERT(definition);
	SCanvas canvas(definition);
	canvas.SetClientSize(Vec2(320, 180));
	canvas.states[0].items = { { 8, "a" }, { 77, "b" }, { 15, "c" }, { 99, "d" } };
	CRY_TEST_ASSERT(canvas.HandleKey(EKey::Next));
	CRY_TEST_ASSERT(canvas.HandleKey(EKey::End));
	CRY_TEST_CHECK_EQUAL(canvas.states[0].selectedRow, uint64(99));
	CRY_TEST_CHECK_EQUAL(canvas.states[0].scroll, 35.0f);
	CRY_TEST_ASSERT(canvas.HandleKey(EKey::Next));
	CRY_TEST_ASSERT(canvas.HandleKey(EKey::Activate));
	CRY_TEST_CHECK_EQUAL(canvas.PopAction(), string("picked"));
	CRY_TEST_CHECK_EQUAL(canvas.PopAction(), string("confirm"));
	CRY_TEST_ASSERT(canvas.PopAction().empty());
}

CRY_TEST(KeyedTreeAndTilesKeepDataAndActionsConsistent)
{
	const auto definition = CompileTestCanvas(R"(
		<Canvas version="2" size="320,180">
			<TreeView id="tree" size="120,80" rowHeight="20" action="select"/>
			<TileView id="tiles" position="120,0" size="192,80" columns="3" rowHeight="32" selectFirst="1"
			          action="selectTile" dropAction="moveTile"/>
		</Canvas>)");
	CRY_TEST_ASSERT(definition);
	SCanvas canvas(definition);
	canvas.SetClientSize(Vec2(320, 180));
	canvas.UpdateLayout();
	const SListEntry hierarchy[] = { { 9, "First child", 2 }, { 2, "Root" }, { 10, "Second child", 2 } };
	const SListEntry cycle[] = { { 1, "A", 2 }, { 2, "B", 1 } };
	const SListField field{ "row.count", SBindingValue::Number(5) };
	const SListEntry items[] = { { 11, "A", 0, &field, 1 }, { 12, "B" }, { 13, "C" }, { 14, "D" } };
	CRY_TEST_ASSERT(canvas.SetListEntries(0, hierarchy, CRY_ARRAY_COUNT(hierarchy)));
	CRY_TEST_ASSERT(!canvas.SetListEntries(0, cycle, CRY_ARRAY_COUNT(cycle)));
	CRY_TEST_CHECK_EQUAL(canvas.states[0].ListItem(definition->elements[0], 0).key, uint64(2));
	CRY_TEST_ASSERT(canvas.SetTreeItemExpanded(0, 2, false));
	CRY_TEST_CHECK_EQUAL(canvas.states[0].ListCount(definition->elements[0]), size_t(1));
	CRY_TEST_ASSERT(canvas.SetTreeItemExpanded(0, 2, true));
	CRY_TEST_CHECK_EQUAL(canvas.states[0].ListCount(definition->elements[0]), size_t(3));
	CRY_TEST_ASSERT(canvas.SetListEntries(1, items, CRY_ARRAY_COUNT(items)));
	CRY_TEST_ASSERT(canvas.UpdateListEntry(1, { 11, "A updated", 0, &field, 1 }));
	CRY_TEST_CHECK_EQUAL(canvas.states[1].items.front().text, string("A updated"));
	const SElement* activated = nullptr;
	canvas.HandlePointer(EPointerEvent::Press, Vec2(130.0f / 320.0f, 10.0f / 180.0f), activated);
	canvas.HandlePointer(EPointerEvent::Move, Vec2(205.0f / 320.0f, 10.0f / 180.0f), activated);
	canvas.HandlePointer(EPointerEvent::Release, Vec2(205.0f / 320.0f, 10.0f / 180.0f), activated);
	SListAction action;
	CRY_TEST_ASSERT(canvas.PopListAction(action));
	CRY_TEST_CHECK_EQUAL(action.action, string("moveTile"));
	CRY_TEST_CHECK_EQUAL(action.key, uint64(11));
	CRY_TEST_CHECK_EQUAL(action.targetKey, uint64(12));
}

CRY_TEST(MultilineNumericAndSearchInputUseTheSameCanvas)
{
	const auto definition = CompileTestCanvas(R"(
		<Canvas version="2" size="320,180" initialFocus="note">
			<MultiLineTextField id="note" size="150,72" action="save" bind="note" bindType="text"/>
			<SpinBox id="count" position="160,0" size="96,36" numberMax="100" value="1" bind="count" bindType="number"/>
			<SearchDropdown id="options" position="0,96" size="120,30" bind="option" bindType="text">
				<Choice id="alpha" text="Alpha"/><Choice id="beta" text="Beta"/>
			</SearchDropdown>
			<RichText id="title" position="140,90" size="140,72">
				<Span text="Profile" fontSize="20"/><Span text="settings" textColor="#58bbff"/>
			</RichText>
		</Canvas>)");
	CRY_TEST_ASSERT(definition);
	SCanvas canvas(definition);
	canvas.SetClientSize(Vec2(320, 180));
	CRY_TEST_ASSERT(canvas.HandleText(u8"上", false));
	CRY_TEST_ASSERT(canvas.HandleKey(EKey::Activate));
	CRY_TEST_ASSERT(canvas.HandleText(u8"下", true));
	CRY_TEST_ASSERT(canvas.HandleText(u8"下", false));
	CRY_TEST_ASSERT(canvas.HandleKey(EKey::Undo));
	CRY_TEST_CHECK_EQUAL(canvas.states[0].text, string(u8"上\n"));
	CRY_TEST_ASSERT(canvas.HandleKey(EKey::Redo));
	CRY_TEST_CHECK_EQUAL(canvas.states[0].text, string(u8"上\n下"));
	CRY_TEST_ASSERT(canvas.HandleKey(EKey::Submit));
	CRY_TEST_CHECK_EQUAL(canvas.PopAction(), string("save"));
	CRY_TEST_ASSERT(canvas.HandleKey(EKey::Next));
	CRY_TEST_ASSERT(canvas.HandleKey(EKey::SelectAll));
	CRY_TEST_ASSERT(canvas.HandleText("150", false));
	CRY_TEST_ASSERT(canvas.HandleKey(EKey::Activate));
	CRY_TEST_CHECK_EQUAL(canvas.states[1].value, 100.0f);
	CRY_TEST_ASSERT(canvas.HandleKey(EKey::Next));
	CRY_TEST_ASSERT(canvas.HandleKey(EKey::Activate));
	CRY_TEST_ASSERT(canvas.HandleText("BETA", false));
	CRY_TEST_ASSERT(canvas.HandleKey(EKey::Activate));
	SBindingValue value;
	CRY_TEST_ASSERT(canvas.GetBinding("option", value));
	CRY_TEST_CHECK_EQUAL(value.text, string("beta"));
}

CRY_TEST(DropdownKeepsKeyboardSelectionInsideTheVisiblePopup)
{
	string xml = R"(<Canvas version="2" size="200,120" initialFocus="options">
		<Dropdown id="options" position="130,90" size="90,20" rowHeight="20" text="item9" action="changed">)";
	for (int i = 0; i < 12; ++i)
	{
		stack_string choice;
		choice.Format("<Choice id=\"item%d\" text=\"Item %d\"/>", i, i);
		xml += choice.c_str();
	}
	xml += R"(</Dropdown><Button id="next" size="60,20"/></Canvas>)";
	const auto definition = CompileTestCanvas(xml.c_str());
	CRY_TEST_ASSERT(definition);
	SCanvas canvas(definition);
	canvas.SetClientSize(Vec2(200, 120));
	CRY_TEST_ASSERT(canvas.HandleKey(EKey::Activate));
	const int selector = canvas.FindElement("options");
	auto popup = canvas.GetChoicePopup();
	CRY_TEST_ASSERT(popup.rows > 0 && popup.rows <= 6);
	for (int row = 0; row < popup.rows; ++row)
	{
		const SRect bounds = popup.RowBounds(row);
		CRY_TEST_ASSERT(bounds.position.x >= 0 && bounds.position.x + bounds.size.x <= 200);
		CRY_TEST_ASSERT(bounds.position.y >= 0 && bounds.position.y + bounds.size.y <= 120);
		const int choice = canvas.DropdownChoice(popup, row);
		CRY_TEST_CHECK_EQUAL(canvas.IsChoiceFocused(choice), choice == 9);
	}
	CRY_TEST_ASSERT(canvas.HandleKey(EKey::Down) && canvas.IsDropdownOpen(selector));
	CRY_TEST_ASSERT(canvas.HandleKey(EKey::Cancel));
	CRY_TEST_CHECK_EQUAL(canvas.states[selector].selected, 9);
	CRY_TEST_ASSERT(canvas.PopAction().empty());
	CRY_TEST_ASSERT(canvas.HandleKey(EKey::Activate) && canvas.HandleKey(EKey::Down));
	CRY_TEST_ASSERT(canvas.HandleKey(EKey::Activate));
	CRY_TEST_CHECK_EQUAL(canvas.focus, selector);
	CRY_TEST_CHECK_EQUAL(canvas.states[selector].selected, 10);
	CRY_TEST_CHECK_EQUAL(canvas.PopAction(), string("changed"));
	CRY_TEST_ASSERT(canvas.HandleKey(EKey::Activate));
	CRY_TEST_ASSERT(canvas.HandleScroll(Vec2(0.8f, 0.5f), 20));
	popup = canvas.GetChoicePopup();
	CRY_TEST_CHECK_EQUAL(canvas.DropdownChoice(popup, 0), 0);
	const SRect first = popup.firstRow;
	const Vec2 center = first.position + first.size * 0.5f;
	const SElement* action = nullptr;
	CRY_TEST_ASSERT(canvas.HandlePointer(EPointerEvent::Press, Vec2(center.x / 200, center.y / 120), action));
	CRY_TEST_CHECK_EQUAL(canvas.states[selector].selected, 0);
}

CRY_TEST(SingleLineEditsUndoSelectionAndKeepCompositionSeparate)
{
	const auto definition = CompileTestCanvas(R"(<Canvas version="2" size="200,120" initialFocus="name">
		<TextField id="name" size="160,24" text="old" action="send"/></Canvas>)");
	CRY_TEST_ASSERT(definition);
	SCanvas canvas(definition);
	canvas.SetClientSize(Vec2(200, 120));
	CRY_TEST_ASSERT(canvas.HandleKey(EKey::SelectAll));
	CRY_TEST_ASSERT(canvas.HandleText(u8"你", true));
	CRY_TEST_ASSERT(canvas.HandleKey(EKey::Undo));
	CRY_TEST_CHECK_EQUAL(canvas.states[0].text, string("old"));
	CRY_TEST_ASSERT(canvas.HandleText(u8"你好", false));
	CRY_TEST_ASSERT(canvas.HandleKey(EKey::Undo));
	string selected;
	CRY_TEST_ASSERT(canvas.CopySelection(selected));
	CRY_TEST_CHECK_EQUAL(selected, string("old"));
	CRY_TEST_ASSERT(canvas.HandleKey(EKey::Redo) && canvas.HandleKey(EKey::Backspace));
	CRY_TEST_CHECK_EQUAL(canvas.states[0].text, string(u8"你"));
	CRY_TEST_ASSERT(canvas.HandleKey(EKey::Undo));
	CRY_TEST_CHECK_EQUAL(canvas.states[0].text, string(u8"你好"));
	CRY_TEST_ASSERT(canvas.HandleKey(EKey::SelectAll) && canvas.HandleText("a\r\nb\nc\rd", false));
	CRY_TEST_CHECK_EQUAL(canvas.states[0].text, string("a b c d"));
	CRY_TEST_ASSERT(canvas.PopAction().empty());
}

CRY_TEST(SpaceActivatesButtonsAndRemainsTextInsideEditableControls)
{
	const auto definition = CompileTestCanvas(R"(<Canvas version="2" size="240,120" initialFocus="toggle">
		<ToggleButton id="toggle" size="80,20" action="toggle"/>
		<TextField id="name" position="0,25" size="120,20" action="submit"/>
		<SearchDropdown id="search" position="0,50" size="120,20" action="choose">
			<Choice id="one" text="First item"/><Choice id="two" text="Second item"/>
		</SearchDropdown></Canvas>)");
	CRY_TEST_ASSERT(definition);
	SCanvas canvas(definition);
	canvas.SetClientSize(Vec2(240, 120));
	CRY_TEST_ASSERT(canvas.HandleKey(EKey::Space) && canvas.states[0].checked);
	CRY_TEST_CHECK_EQUAL(canvas.PopAction(), string("toggle"));
	CRY_TEST_ASSERT(canvas.HandleKey(EKey::Next) && !canvas.HandleKey(EKey::Space));
	CRY_TEST_ASSERT(canvas.HandleText(" ", false));
	CRY_TEST_CHECK_EQUAL(canvas.states[1].text, string(" "));
	CRY_TEST_ASSERT(canvas.PopAction().empty());
	CRY_TEST_ASSERT(canvas.HandleKey(EKey::Next) && canvas.HandleKey(EKey::Activate));
	CRY_TEST_ASSERT(!canvas.HandleKey(EKey::Space) && canvas.HandleText(" ", false));
	CRY_TEST_ASSERT(canvas.HandleText("ni", true) && canvas.HandleKey(EKey::Down));
	CRY_TEST_ASSERT(canvas.HandleKey(EKey::Activate) && canvas.IsDropdownOpen(2));
	CRY_TEST_ASSERT(canvas.HandleKey(EKey::Cancel) && canvas.IsDropdownOpen(2));
	CRY_TEST_CHECK_EQUAL(canvas.DropdownFilter(), string(" "));
	CRY_TEST_ASSERT(canvas.HandleKey(EKey::Down) && canvas.HandleKey(EKey::Activate));
	CRY_TEST_CHECK_EQUAL(canvas.states[2].selected, 1);
	CRY_TEST_CHECK_EQUAL(canvas.PopAction(), string("choose"));
}

CRY_TEST(TreeArrowsNavigateBetweenParentAndChildAtEachDepth)
{
	const auto definition = CompileTestCanvas(R"(<Canvas version="2" size="240,160" initialFocus="tree">
		<TreeView id="tree" size="160,60" action="choose"/><Button id="other" position="0,80" size="80,24"/>
		</Canvas>)");
	CRY_TEST_ASSERT(definition);
	SCanvas canvas(definition);
	canvas.SetClientSize(Vec2(240, 160));
	const SListEntry tree[] = { { 1, "Root" }, { 2, "First", 1 }, { 3, "Second", 1 }, { 4, "Third level", 3 } };
	CRY_TEST_ASSERT(canvas.SetListEntries(0, tree, CRY_ARRAY_COUNT(tree)) && canvas.HandleKey(EKey::Home));
	CRY_TEST_ASSERT(canvas.HandleKey(EKey::Left) && canvas.states[0].collapsedItems.count(1));
	CRY_TEST_ASSERT(canvas.HandleKey(EKey::Right) && !canvas.states[0].collapsedItems.count(1));
	CRY_TEST_ASSERT(canvas.HandleKey(EKey::Right) && canvas.states[0].selectedRow == 2);
	CRY_TEST_ASSERT(canvas.HandleKey(EKey::Right) && canvas.focus == 0 && canvas.states[0].selectedRow == 2);
	CRY_TEST_ASSERT(canvas.HandleKey(EKey::Down) && canvas.HandleKey(EKey::Right) && canvas.states[0].selectedRow == 4);
	CRY_TEST_ASSERT(canvas.HandleKey(EKey::Left) && canvas.states[0].selectedRow == 3);
	CRY_TEST_ASSERT(canvas.HandleKey(EKey::Left) && canvas.states[0].collapsedItems.count(3));
	CRY_TEST_ASSERT(canvas.HandleKey(EKey::Left) && canvas.states[0].selectedRow == 1);
}

CRY_TEST(LauncherKeyboardRoutePreservesSpaceAndTextShortcuts)
{
	auto* ui = gEnv->pSystem->GetIPluginManager()->QueryPlugin<ICryGameUI>();
	CRY_TEST_ASSERT(ui);
	if (!ui)
		return;
	const CanvasId id = ui->CreateCanvas(Parse(R"(<Canvas version="2" size="200,100" initialFocus="go">
		<Button id="go" size="80,24" action="go"/>
		<TextField id="name" position="0,30" size="120,28" bind="name" bindType="text" action="submit"/>
		</Canvas>)"));
	CRY_TEST_ASSERT(id);
	if (!id)
		return;
	ScopeGuard destroy{ [ui, id] { ui->DestroyCanvas(id); } };
	SInputEvent key;
	key.deviceType = eIDT_Keyboard;
	key.state = eIS_Pressed;
	key.keyId = eKI_Space;
	key.modifiers = eMM_Ctrl;
	CRY_TEST_ASSERT(!ui->HandleInputEvent(id, key));
	key.modifiers = eMM_None;
	CRY_TEST_ASSERT(ui->HandleInputEvent(id, key) && ui->ConsumeAction(id, "go"));
	key.state = eIS_Released;
	ui->HandleInputEvent(id, key);
	CRY_TEST_ASSERT(ui->PopAction(id).empty());
	key.state = eIS_Pressed;
	key.keyId = eKI_Tab;
	CRY_TEST_ASSERT(ui->HandleInputEvent(id, key));
	key.keyId = eKI_Space;
	CRY_TEST_ASSERT(!ui->HandleInputEvent(id, key) && ui->HandleText(id, " ", false));
	key.keyId = eKI_Z;
	key.modifiers = eMM_Ctrl;
	CRY_TEST_ASSERT(ui->HandleInputEvent(id, key));
	SBindingValue text;
	CRY_TEST_ASSERT(ui->GetBinding(id, "name", text) && text.text.empty());
	CRY_TEST_ASSERT(ui->PopAction(id).empty());
}

CRY_TEST(RangeSliderUsesTheSameStepForBothHandles)
{
	const auto definition = CompileTestCanvas(R"(<Canvas version="2" size="200,100">
		<RangeSlider id="range" size="200,40" step="0.1" value="0" upperValue="1"/></Canvas>)");
	CRY_TEST_ASSERT(definition);
	SCanvas canvas(definition);
	canvas.SetClientSize(Vec2(200, 100));
	CRY_TEST_ASSERT(canvas.SetRange(0, 0.26f, 0.74f));
	CRY_TEST_CHECK_CLOSE(canvas.states[0].value, 0.3f, 0.0001f);
	CRY_TEST_CHECK_CLOSE(canvas.states[0].upperValue, 0.7f, 0.0001f);
	const SElement* action = nullptr;
	CRY_TEST_ASSERT(canvas.HandlePointer(EPointerEvent::Press, Vec2(0.86f, 0.2f), action));
	CRY_TEST_ASSERT(canvas.HandlePointer(EPointerEvent::Release, Vec2(0.86f, 0.2f), action));
	CRY_TEST_CHECK_CLOSE(canvas.states[0].upperValue, 0.9f, 0.0001f);
	CRY_TEST_ASSERT(canvas.HandleKey(EKey::Right));
	CRY_TEST_CHECK_CLOSE(canvas.states[0].upperValue, 1.0f, 0.0001f);
	CRY_TEST_ASSERT(!canvas.SetRange(0, 0.8f, 0.2f));
}

CRY_TEST(NestedScrollPassesTheWheelAtItsBoundary)
{
	const auto definition = CompileTestCanvas(R"(<Canvas version="2" size="200,150">
		<Panel id="outer" size="160,100" layout="scroll" rowHeight="10">
			<Panel id="inner" size="160,50" layout="scroll" rowHeight="10">
				<Panel id="items" size="160,60"/>
			</Panel>
			<Panel id="tail" size="160,120"/>
		</Panel>
		<Panel id="disabled" position="161,0" size="39,100" layout="scroll" disabled="1">
			<Panel id="more" size="39,160"/>
		</Panel></Canvas>)");
	CRY_TEST_ASSERT(definition);
	SCanvas canvas(definition);
	canvas.SetClientSize(Vec2(200, 150));
	const Vec2 point(0.2f, 0.15f);
	const int outer = canvas.FindElement("outer"), inner = canvas.FindElement("inner");
	CRY_TEST_ASSERT(canvas.HandleScroll(point, -1));
	CRY_TEST_CHECK_EQUAL(canvas.states[inner].scroll, 10.0f);
	CRY_TEST_CHECK_EQUAL(canvas.states[outer].scroll, 0.0f);
	CRY_TEST_ASSERT(canvas.HandleScroll(point, -1));
	CRY_TEST_CHECK_EQUAL(canvas.states[outer].scroll, 10.0f);
	CRY_TEST_ASSERT(!canvas.HandleScroll(Vec2(0.9f, 0.15f), -1));
	CRY_TEST_CHECK_EQUAL(canvas.states[canvas.FindElement("disabled")].scroll, 0.0f);
}

CRY_TEST(SingleLineSubmitWaitsForCompositionCommit)
{
	const auto definition = CompileTestCanvas(R"(
		<Canvas version="2" size="320,180" initialFocus="message">
			<TextField id="message" size="220,24" action="send"/>
			<TextField id="plain" position="0,35" size="220,24"/>
		</Canvas>)");
	CRY_TEST_ASSERT(definition);
	SCanvas canvas(definition);
	canvas.SetClientSize(Vec2(320, 180));
	CRY_TEST_ASSERT(canvas.HandleText("ni", true));
	CRY_TEST_ASSERT(canvas.HandleKey(EKey::Activate));
	CRY_TEST_ASSERT(canvas.PopAction().empty());
	CRY_TEST_ASSERT(canvas.HandleText(u8"你", false));
	CRY_TEST_ASSERT(canvas.HandleKey(EKey::Activate));
	CRY_TEST_CHECK_EQUAL(canvas.PopAction(), string("send"));
	CRY_TEST_CHECK_EQUAL(canvas.states[0].text, string(u8"你"));
	CRY_TEST_ASSERT(canvas.HandleKey(EKey::Next));
	CRY_TEST_ASSERT(!canvas.HandleKey(EKey::Activate));
}

CRY_TEST(WidgetParametersSlotsAndWrapRemainEditable)
{
	const XmlNodeRef page = Parse(R"(
		<Canvas version="2" size="320,180" safeArea="10,10,10,10">
			<Instance id="card" source="Card.uiwidget" size="100,100">
				<Parameter id="heading" value="Player profile"/>
				<Fill slot="body" source="Content.uiwidget"/>
			</Instance>
		</Canvas>)");
	const TLoadDocument load = [](const char* path) -> XmlNodeRef
	{
		if (std::strcmp(path, "Card.uiwidget") == 0)
			return Parse(R"(
				<Canvas version="2" size="100,100">
					<Label id="title" size="100,20" text="Untitled"/>
					<Slot id="body" position="0,24" size="100,76" layout="wrap" gap="5" slotAccepts="profile.body"/>
					<Parameter id="heading" target="title" property="text"/>
				</Canvas>)");
		if (std::strcmp(path, "Content.uiwidget") == 0)
			return Parse(R"(
				<Canvas version="2" size="100,76" widgetType="profile.body">
					<Label id="first" size="70,20" text="First"/>
					<Label id="second" size="70,20" text="Second"/>
				</Canvas>)");
		return {};
	};
	auto definition = std::make_shared<SCanvasDefinition>();
	SAssetDiagnostic diagnostic;
	CRY_TEST_ASSERT(CompileCanvasDefinition(page, "test.uicanvas", load, {}, *definition, diagnostic));
	SCanvas canvas(definition);
	canvas.SetClientSize(Vec2(320, 180));
	canvas.UpdateLayout();
	CRY_TEST_CHECK_EQUAL(canvas.states[canvas.FindElement("card.title")].text, string("Player profile"));
	const int first = canvas.FindElement("card.body.first");
	const int second = canvas.FindElement("card.body.second");
	CRY_TEST_ASSERT(first >= 0 && second >= 0);
	CRY_TEST_CHECK_EQUAL(canvas.states[first].bounds.position.x, 10.0f);
	CRY_TEST_CHECK_EQUAL(canvas.states[second].bounds.position.y - canvas.states[first].bounds.position.y, 25.0f);
	SCanvasDefinition wrongType;
	diagnostic = {};
	CRY_TEST_ASSERT(!CompileCanvasDefinition(page, "test.uicanvas", [&load](const char* path)
	{
		const XmlNodeRef widget = load(path);
		if (widget && std::strcmp(path, "Content.uiwidget") == 0)
			widget->setAttr("widgetType", "inventory.row");
		return widget;
	}, {}, wrongType, diagnostic));
	CRY_TEST_CHECK_EQUAL(diagnostic.property, string("source"));
}

CRY_TEST(PreviewVisualStateDoesNotModifyBindingsOrFocus)
{
	const auto definition = CompileTestCanvas(R"(
		<Canvas version="2" size="320,180">
			<ToggleButton id="enable" size="180,40" text="Off" checkedText="On" bind="enable" bindType="toggle"
				color="#102030" checkedColor="#50CF50" focusedColor="#F0F0F0" action="toggle"/>
		</Canvas>)");
	CRY_TEST_ASSERT(definition);
	if (!definition)
		return;
	SCanvas canvas(definition);
	canvas.SetClientSize(Vec2(320, 180));
	const int enable = canvas.FindElement("enable");
	CRY_TEST_ASSERT(canvas.SetControlStatePreview(enable, EPreviewControlState::Checked));
	CRY_TEST_CHECK_EQUAL(canvas.states[enable].stateColor, definition->elements[enable].checkedColor);
	SBindingValue value;
	CRY_TEST_ASSERT(canvas.GetBinding("enable", value) && !value.toggle);
	CRY_TEST_ASSERT(canvas.SetControlStatePreview(enable, EPreviewControlState::Focused));
	CRY_TEST_ASSERT(canvas.VisualInteraction(enable).focused && canvas.focus != enable);
	CRY_TEST_ASSERT(!canvas.ConsumeAction("toggle"));
	CRY_TEST_ASSERT(canvas.SetControlStatePreview(-1, EPreviewControlState::Live));
	CRY_TEST_CHECK_EQUAL(canvas.states[enable].stateColor, definition->elements[enable].color);
}

CRY_TEST(ButtonFocusIndicatorFollowsInputWithoutLosingFocus)
{
	const auto definition = CompileTestCanvas(R"(
		<Canvas version="2" size="320,140" initialFocus="action">
			<Button id="action" size="90,40" action="apply"/>
			<ToggleButton id="toggle" position="100,0" size="90,40"/>
			<Button id="custom" position="200,0" size="90,40" focusStroke="1"/>
			<Button id="plain" position="0,50" size="90,40" focusStroke="0"/>
			<TextField id="field" position="100,50" size="90,40"/>
		</Canvas>)");
	CRY_TEST_ASSERT(definition);
	if (!definition)
		return;
	SCanvas canvas(definition);
	canvas.SetClientSize(Vec2(320, 140));
	using Indicator = SCanvas::EFocusIndicator;
	const auto indicator = [&](int index) { return canvas.GetFocusIndicator(definition->elements[index], index); };
	const SElement* activated = nullptr;
	const Vec2 point(0.1f, 0.1f);
	CRY_TEST_ASSERT(indicator(0) == Indicator::Outline);
	CRY_TEST_ASSERT(canvas.HandlePointer(EPointerEvent::Press, point, activated));
	CRY_TEST_ASSERT(canvas.HandlePointer(EPointerEvent::Release, point, activated));
	CRY_TEST_ASSERT(activated && canvas.ConsumeAction("apply"));
	canvas.HandlePointer(EPointerEvent::Leave, point, activated);
	CRY_TEST_ASSERT(canvas.focus == 0 && indicator(0) == Indicator::None && indicator(1) == Indicator::None);
	CRY_TEST_ASSERT(indicator(2) == Indicator::TopStroke && indicator(3) == Indicator::None && indicator(4) == Indicator::Outline);
	SCanvas nextPage(definition);
	nextPage.ResetInitialFocus(&canvas);
	CRY_TEST_ASSERT(nextPage.focus == 0 && nextPage.GetFocusIndicator(definition->elements[0], 0) == Indicator::None);
	CRY_TEST_ASSERT(canvas.SetControlStatePreview(0, EPreviewControlState::Focused) && indicator(0) == Indicator::Outline);
	CRY_TEST_ASSERT(canvas.SetControlStatePreview(-1, EPreviewControlState::Live) && indicator(0) == Indicator::None);
	canvas.highContrast = true;
	CRY_TEST_ASSERT(indicator(0) == Indicator::Outline && indicator(3) == Indicator::Outline);
	canvas.highContrast = false;
	CRY_TEST_ASSERT(!canvas.HandleKey(EKey::Delete) && indicator(0) == Indicator::None);
	const auto revision = canvas.paintRevision;
	CRY_TEST_ASSERT(canvas.HandleKey(EKey::Activate) && canvas.ConsumeAction("apply"));
	CRY_TEST_ASSERT(canvas.paintRevision != revision && indicator(0) == Indicator::Outline);
	CRY_TEST_ASSERT(canvas.HandleKey(EKey::Next) && canvas.focus == 1 && indicator(1) == Indicator::Outline);
	canvas.HandlePointer(EPointerEvent::Move, point, activated);
	CRY_TEST_ASSERT(canvas.focus == 1 && indicator(1) == Indicator::Outline);
}

CRY_TEST(AsymmetricSafeAreaFollowsViewportAndCompositingPreservesInput)
{
	const auto definition = CompileTestCanvas(R"(
		<Canvas version="2" size="320,180" scale="expand" safeArea="6,10,12,14">
			<BackgroundBlur id="glass" size="150,100" blurRadius="14" color="#30112030">
				<Retainer id="card" position="4,5" size="120,56" refreshFrames="3">
					<Button id="continue" position="3,4" size="100,40" text="Continue"/>
				</Retainer>
			</BackgroundBlur>
		</Canvas>)");
	CRY_TEST_ASSERT(definition);
	if (!definition)
		return;
	SCanvas canvas(definition);
	canvas.SetClientSize(Vec2(320, 240));
	const int glass = canvas.FindElement("glass");
	const int card = canvas.FindElement("card");
	const int button = canvas.FindElement("continue");
	CRY_TEST_CHECK_EQUAL(definition->elements[glass].blurRadius, 14.0f);
	CRY_TEST_CHECK_EQUAL(definition->elements[card].refreshFrames, uint32(3));
	const Vec4 insets(0.1f, 0.2f, 0.03f, 0.04f);
	CRY_TEST_ASSERT(canvas.SetSafeArea(&insets));
	canvas.UpdateLayout();
	CRY_TEST_CHECK_CLOSE(canvas.states[glass].bounds.position.x, 32.0f, 0.01f);
	CRY_TEST_CHECK_CLOSE(canvas.states[glass].bounds.position.y, 48.0f, 0.01f);
	CRY_TEST_CHECK_EQUAL(canvas.InspectHitTarget(Vec2(48.0f / 320, 65.0f / 240)), button);
	canvas.SetClientSize(Vec2(640, 180));
	canvas.UpdateLayout();
	CRY_TEST_CHECK_CLOSE(canvas.states[glass].bounds.position.x, 64.0f, 0.01f);
	CRY_TEST_CHECK_CLOSE(canvas.states[glass].bounds.position.y, 36.0f, 0.01f);
	CRY_TEST_ASSERT(canvas.SetSafeArea(nullptr));
	canvas.UpdateLayout();
	CRY_TEST_CHECK_EQUAL(canvas.states[glass].bounds.position.x, 6.0f);
}

CRY_TEST(LocalizedParametersFollowTheTranslationAndDoNotRecurse)
{
	const auto definition = CompileTestCanvas(R"(
		<Canvas version="2" size="320,180">
			<Label id="status" size="320,40" text="{user} has {count} items">
				<Translation locale="zh-CN" text="{count} 件物品归 {user}"/>
			</Label>
		</Canvas>)");
	CRY_TEST_ASSERT(definition);
	SCanvas canvas(definition);
	canvas.states[0].textParameters = { { "user", "{count}" }, { "count", "3" } };
	CRY_TEST_CHECK_EQUAL(ResolveText("en-US", definition->elements[0], canvas.states[0]), string("{count} has 3 items"));
	CRY_TEST_CHECK_EQUAL(ResolveText("zh-CN", definition->elements[0], canvas.states[0]), string(u8"3 件物品归 {count}"));
}
}
}
