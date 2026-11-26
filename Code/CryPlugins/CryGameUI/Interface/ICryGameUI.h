#pragma once

#include <CryMath/Cry_Math.h>
#include <CryRenderer/IUIRenderer.h>
#include <CrySystem/ICryPlugin.h>
#include <CrySystem/XML/IXml.h>

struct SInputEvent;

namespace Cry::GameUI
{
using CanvasId = uint64;
constexpr char StartupCanvasCVar[] = "ui_gameui_canvas";

enum class EPointerEvent : uint8
{
	Move,
	Press,
	Release,
	Leave,
	Cancel
};

enum class EKey : uint8
{
	Next,
	Previous,
	Activate,
	Backspace,
	Left,
	Right,
	Home,
	End,
	Delete,
	SelectAll,
	Copy,
	Cut,
	Paste,
	Cancel
};

enum class EBindingType : uint8 { Text, Number, Toggle };

struct SBindingValue
{
	EBindingType type = EBindingType::Text;
	string text;
	float number = 0.0f;
	bool toggle = false;

	static SBindingValue Text(const char* value) { SBindingValue result; result.text = value; return result; }
	static SBindingValue Number(float value) { SBindingValue result; result.type = EBindingType::Number; result.number = value; return result; }
	static SBindingValue Toggle(bool value) { SBindingValue result; result.type = EBindingType::Toggle; result.toggle = value; return result; }
};

struct SListItem
{
	uint64 key = 0;
	const char* text = nullptr;
};

struct SElementGeometry
{
	Vec2 position = Vec2(ZERO);
	Vec2 size = Vec2(ZERO);
	Vec2 clipPosition = Vec2(ZERO);
	Vec2 clipSize = Vec2(ZERO);
	bool focused = false;
	bool hovered = false;
};

struct SAssetDiagnostic
{
	string path;
	string node;
	string property;
	string message;
	int line = 0;
};

struct SCanvasStats
{
	uint32 drawCalls = 0;
	uint32 quads = 0;
	uint32 visibleListRows = 0;
	uint32 layoutPasses = 0;
	uint32 visibleElements = 0;
	float layoutMilliseconds = 0;
	float submitMilliseconds = 0;
	float cpuP95Milliseconds = 0;
	uint32 cpuSamples = 0;
};

struct ICryGameUI : Cry::IEnginePlugin
{
	CRYINTERFACE_DECLARE_GUID(ICryGameUI, "3a1e4264-d608-4bfc-952f-cec42a099510"_cry_guid);

	// Each call creates an independent instance. Zero indicates a load failure.
	virtual CanvasId CreateCanvas(const char* assetPath) = 0;
	virtual CanvasId CreateCanvas(const XmlNodeRef& document) = 0;
	virtual void DestroyCanvas(CanvasId canvas) = 0;

	// Submit between BeginFrame and EndFrame of the supplied renderer output.
	virtual bool RenderCanvas(CanvasId canvas, const Vec2& clientSize, const SUIDisplayContext& output,
	                          TUIRenderTargetHandle target = 0) = 0;

	// Position is a fraction of the host's client area, with origin at its top left.
	// Fractions outside [0, 1] are valid when releasing a captured pointer.
	virtual bool HandlePointer(CanvasId canvas, EPointerEvent event, const Vec2& position) = 0;
	virtual bool HandleKey(CanvasId canvas, EKey key, bool extendSelection = false) = 0;
	// Translate keyboard and gamepad events from a host that already owns input routing.
	virtual bool HandleInputEvent(CanvasId canvas, const SInputEvent& event) = 0;
	virtual bool HandleText(CanvasId canvas, const char* utf8, bool composing) = 0;
	virtual bool HandleScroll(CanvasId canvas, const Vec2& position, float rows) = 0;

	virtual bool SetText(CanvasId canvas, const char* element, const char* utf8) = 0;
	virtual bool SetValue(CanvasId canvas, const char* element, float value) = 0;
	virtual bool SetItems(CanvasId canvas, const char* element, const char* const* items, size_t count) = 0;
	virtual bool SetListItems(CanvasId canvas, const char* element, const SListItem* items, size_t count) = 0;
	virtual uint64 GetSelectedListKey(CanvasId canvas, const char* element) const = 0;
	virtual void SetGroupVisible(CanvasId canvas, const char* group, bool visible) = 0;
	virtual void SetInputGroup(CanvasId canvas, const char* group) = 0;
	virtual bool PushInputGroup(CanvasId canvas, const char* group) = 0;
	virtual bool PopInputGroup(CanvasId canvas) = 0;
	virtual bool ConsumeAction(CanvasId canvas, const char* action) = 0;
	virtual SCanvasStats GetCanvasStats(CanvasId canvas) const = 0;
	virtual bool SetBinding(CanvasId canvas, const char* name, const SBindingValue& value) = 0;
	virtual bool GetBinding(CanvasId canvas, const char* name, SBindingValue& value) const = 0;
	virtual bool SetGroupPreview(CanvasId canvas, const char* group, bool visible) = 0;
	virtual bool PlayAnimation(CanvasId canvas, const char* element, bool reverse = false) = 0;
	virtual bool SetCanvasLocale(CanvasId canvas, const char* locale) = 0;
	virtual void SetLayoutOverlay(CanvasId canvas, bool enabled, const char* selectedElement) = 0;
	virtual bool GetElementGeometry(CanvasId canvas, const char* id, SElementGeometry& geometry) const = 0;
	virtual string InspectElement(CanvasId canvas, const Vec2& pointer) = 0;
	virtual bool ValidateAsset(const XmlNodeRef& document, const char* path, SAssetDiagnostic& diagnostic) const = 0;

	// Switch the launcher overlay to a gameplay-owned canvas. Zero restores the project canvas.
	virtual void SetLauncherCanvas(CanvasId canvas, bool interactive) = 0;
	virtual bool SetViewportLayer(uint64 viewport, CanvasId canvas, int order, bool interactive, bool modal) = 0;
	virtual void RemoveViewportLayer(uint64 viewport, CanvasId canvas) = 0;
	virtual bool RenderViewport(const Vec2& clientSize, const SUIDisplayContext& output) = 0;
	virtual bool RouteViewportPointer(uint64 viewport, EPointerEvent event, const Vec2& position) = 0;
	virtual bool RouteViewportInput(uint64 viewport, const SInputEvent& event) = 0;

	// Route a world-space ray to the nearest enabled Canvas Surface component.
	virtual bool HandleWorldPointer(EPointerEvent event, const Vec3& origin, const Vec3& direction, float distance) = 0;
	virtual void RenderWorldPreviews() = 0;
};
}
