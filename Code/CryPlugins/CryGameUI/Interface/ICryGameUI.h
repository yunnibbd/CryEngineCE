#pragma once

#include <CryMath/Cry_Math.h>
#include <CryRenderer/IUIRenderer.h>
#include <CrySystem/ICryPlugin.h>
#include <CrySystem/XML/IXml.h>

#include <vector>

struct SInputEvent;
struct IEntity;

namespace Cry::GameUI
{
using CanvasId = uint64;
// Borrow results for the duration of the call. Sandbox and the runtime can
// use different allocators and must release their own storage.
template<class T>
using TResultVisitor = void (*)(const T& result, void* context);

constexpr uint64 PrimaryViewport = static_cast<uint64>(-1);
constexpr char StartupCanvasCVar[] = "ui_gameui_canvas";

enum class EPointerEvent : uint8
{
	Move,
	Press,
	Release,
	Leave,
	Cancel,
	Context
};

enum class ENodeVisibility : uint8 { Inherit, Visible, Hidden, Collapsed };
enum class ENodeHitTest : uint8 { SelfAndChildren, ChildrenOnly, None };
enum class EVisibilityCause : uint8 { None, Node, Parent, Group, Condition, Preview, Popup };

struct SNodeVisibility
{
	ENodeVisibility effective = ENodeVisibility::Collapsed;
	EVisibilityCause cause = EVisibilityCause::None;
	bool hitTestable = false;
};

struct SNodeInspection
{
	SNodeVisibility visibility;
	string asset;
	string style;
	string binding;
	string action;
	Vec2 position = Vec2(ZERO);
	Vec2 size = Vec2(ZERO);
	Vec2 clipPosition = Vec2(ZERO);
	Vec2 clipSize = Vec2(ZERO);
	bool focused = false;
	bool hovered = false;
	bool pressed = false;
};

struct SInteractionInspection
{
	string visualPath;
	string hitPath;
	string previousFocus;
	string focus;
};

struct SBatchBreakdown
{
	uint32 texture = 0;
	uint32 clipping = 0;
	uint32 blending = 0;
	uint32 masking = 0;
	uint32 shader = 0;
};

using TNodeVisibilityVisitor = void (*)(const char* id, const SNodeVisibility& visibility, void* context);

struct SNodePreviewVisibility
{
	const char* element;
	ENodeVisibility visibility;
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
	Cancel,
	Up,
	Down,
	Undo,
	Redo,
	Submit,
	Space
};

enum class EBindingType : uint8 { Text, Number, Toggle };
enum class ETrackProperty : uint8 { Opacity, Color, Offset, Scale, Rotation, ScaleXY };
enum class EBindingMode : uint8 { TwoWay, ModelToView };

struct SBindingDescriptor
{
	const char* name;
	EBindingType type;
	const char* description = "";
};

using TBindingDescriptorVisitor = void (*)(const SBindingDescriptor& field, void* context);

struct SProjectControlDescriptor
{
	const char* name;
	const char* widgetAsset;
};

using TProjectControlVisitor = void (*)(const SProjectControlDescriptor& control, void* context);
using TActionDescriptorVisitor = void (*)(const char* name, const char* description, void* context);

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

struct SListField
{
	const char* name = nullptr;
	SBindingValue value;
};

struct SListEntry
{
	uint64 key = 0;
	const char* text = nullptr;
	uint64 parentKey = 0;
	const SListField* fields = nullptr;
	size_t fieldCount = 0;
};

struct SListAction
{
	string control;
	string action;
	uint64 key = 0;
	uint64 targetKey = 0;
	SBindingValue value;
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

struct SElementPresentation
{
	Vec2 offset = Vec2(ZERO);
	Vec2 size = Vec2(ZERO); // A zero size retains the authored size.
	float opacity = 1.0f;
	float rotationDegrees = 0.0f;
	float scale = 1.0f;
};

enum class ECanvasPlaybackState : uint8 { Live, Playing, Paused };
enum class EPreviewControlState : uint8 { Live, Normal, Hovered, Focused, Pressed, Checked, Disabled };

struct SCanvasPlaybackInfo
{
	float time = 0.0f;
	float duration = 0.0f;
	bool looping = false;
	ECanvasPlaybackState state = ECanvasPlaybackState::Live;
};

struct SElementAnchorGeometry
{
	Vec2 minimum = Vec2(ZERO);
	Vec2 maximum = Vec2(ZERO);
	Vec2 parentSize = Vec2(ZERO);
};

struct SCanvasGuides
{
	Vec2 position = Vec2(ZERO);
	bool vertical = false;
	bool horizontal = false;
};

struct SCanvasDebugNode
{
	string id;
	int parent = -1;
	SNodeInspection inspection;
	SBindingValue bindingValue;
	bool hasBindingValue = false;
};

struct SCanvasTraceEvent
{
	double time = 0.0;
	string event;
	string target;
	string detail;
	Vec2 pointer = Vec2(ZERO);
};

struct SCanvasDebugSnapshot
{
	std::vector<SCanvasDebugNode> nodes;
	std::vector<SCanvasTraceEvent> events;
	bool recording = false;
	bool pointerCaptured = false;
};

using TCanvasInstanceVisitor = void (*)(CanvasId id, const char* source, void* context);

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

enum class EAccessibleRole : uint8 { Group, Text, Button, Toggle, Progress, Edit, List, Slider, ComboBox, Tabs, Scrollbar, Image };

struct SAccessibleElement
{
	string id;
	string parentId;
	string name;
	string value;
	EAccessibleRole role = EAccessibleRole::Group;
	Vec2 position = Vec2(ZERO);
	Vec2 size = Vec2(ZERO);
	float fraction = 0.0f;
	bool disabled = false;
	bool focusable = false;
	bool focused = false;
	bool checked = false;
	bool expanded = false;
};

using TCanvasActionHandler = void (*)(CanvasId canvas, const char* action, void* context);
using TAccessibleElementVisitor = void (*)(const SAccessibleElement& node, void* context);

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
#if CRY_PLATFORM_WEB
	virtual bool RenderWebScreen(const Vec2& clientSize, const SUIDisplayContext& output, IUIRenderer& renderer) = 0;
	virtual CanvasId GetWebTextInputRect(Vec2& position, Vec2& size) const = 0;
#endif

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
	virtual const char* GetElementAtPoint(CanvasId canvas, const Vec2& pointer) = 0;
	string InspectElement(CanvasId canvas, const Vec2& pointer) { return string(GetElementAtPoint(canvas, pointer)); }
	virtual bool VisitAssetDiagnostic(const XmlNodeRef& document, const char* path,
	                                  TResultVisitor<SAssetDiagnostic> visitor, void* context) const = 0;
	bool ValidateAsset(const XmlNodeRef& document, const char* path, SAssetDiagnostic& diagnostic) const
	{
		diagnostic = {};
		return VisitAssetDiagnostic(document, path, [](const SAssetDiagnostic& result, void* context)
		{
			*static_cast<SAssetDiagnostic*>(context) = { result.path.c_str(), result.node.c_str(),
				result.property.c_str(), result.message.c_str(), result.line };
		}, &diagnostic);
	}

	// Switch the launcher overlay to a gameplay-owned canvas. Zero restores the project canvas.
	virtual void SetLauncherCanvas(CanvasId canvas, bool interactive) = 0;
	// PrimaryViewport follows the main game output across display context changes.
	virtual bool SetViewportLayer(uint64 viewport, CanvasId canvas, int order, bool interactive, bool modal) = 0;
	virtual void RemoveViewportLayer(uint64 viewport, CanvasId canvas) = 0;
	virtual bool RenderViewport(const Vec2& clientSize, const SUIDisplayContext& output) = 0;
	virtual bool RouteViewportPointer(uint64 viewport, EPointerEvent event, const Vec2& position) = 0;
	virtual bool RouteViewportInput(uint64 viewport, const SInputEvent& event) = 0;

	// Route a world-space ray to the nearest enabled Canvas Surface component.
	virtual bool HandleWorldPointer(EPointerEvent event, const Vec3& origin, const Vec3& direction, float distance) = 0;
	virtual void RenderWorldPreviews() = 0;

	virtual string PopAction(CanvasId canvas) = 0;
	// Decorative leaf panels and images support rotation around their visual center.
	virtual bool SetElementPresentation(CanvasId canvas, const char* element, const SElementPresentation& presentation) = 0;
	virtual bool AttachCanvasSurface(IEntity& entity, const char* asset, const char* materialTemplate) = 0;
	virtual bool SeekAnimation(CanvasId canvas, const char* element, float seconds) = 0;
	virtual bool GetTextInputRect(CanvasId canvas, Vec2& position, Vec2& size) const = 0;
	// When set, a handler consumes queued actions on the main thread before rendering.
	virtual bool SetActionHandler(CanvasId canvas, TCanvasActionHandler handler, void* context) = 0;
	virtual bool SetTextParameter(CanvasId canvas, const char* element, const char* name, const char* utf8) = 0;
	virtual bool VisitAccessibleElements(CanvasId canvas, TAccessibleElementVisitor visitor, void* context) = 0;
	virtual bool GetElementAnchorGeometry(CanvasId canvas, const char* id, SElementAnchorGeometry& geometry) const = 0;
	// A negative time keeps the current playhead. Live restores the authored playback triggers.
	virtual bool SetCanvasPlayback(CanvasId canvas, ECanvasPlaybackState state, float time = -1.0f) = 0;
	virtual bool GetCanvasPlayback(CanvasId canvas, SCanvasPlaybackInfo& info) const = 0;
	// The caller places both pages in the route before starting. The outgoing layer is removed on completion.
	virtual bool TransitionViewportPages(uint64 viewport, CanvasId outgoing, CanvasId incoming, bool reverse = false) = 0;
	virtual bool IsViewportTransitionActive(uint64 viewport) const = 0;
	virtual bool RenderViewportRoute(uint64 viewport, const Vec2& clientSize, const SUIDisplayContext& output) = 0;
	// Updates a keyed list without activating its action.
	virtual bool SetSelectedListKey(CanvasId canvas, const char* element, uint64 key) = 0;
	virtual bool SetListEntries(CanvasId canvas, const char* element, const SListEntry* entries, size_t count) = 0;
	virtual bool UpdateListEntry(CanvasId canvas, const char* element, const SListEntry& entry) = 0;
	virtual bool SetTreeItemExpanded(CanvasId canvas, const char* element, uint64 key, bool expanded) = 0;
	virtual bool PopListAction(CanvasId canvas, SListAction& action) = 0;
	// An empty path restores the authored image. Paths are resolved through CryPak.
	virtual bool SetImageSource(CanvasId canvas, const char* element, const char* path) = 0;
	// Inherit restores the authored node value. Parents, groups and conditions still apply.
	virtual bool SetNodeVisibility(CanvasId canvas, const char* element, ENodeVisibility visibility) = 0;
	// Replaces the editor-owned instance's preview overrides in one layout update.
	virtual bool SetNodePreviewVisibility(CanvasId canvas, const SNodePreviewVisibility* overrides, size_t count) = 0;
	virtual bool GetNodeVisibility(CanvasId canvas, const char* element, SNodeVisibility& visibility) = 0;
	virtual bool VisitNodeVisibility(CanvasId canvas, TNodeVisibilityVisitor visitor, void* context) = 0;
	virtual uint32 GetNodeVisibilityRevision(CanvasId canvas) const = 0;
	virtual bool SetListFilter(CanvasId canvas, const char* element, const char* filter) = 0;
	// Returns the total selection size. Copies up to capacity keys in data order.
	virtual size_t GetSelectedListKeys(CanvasId canvas, const char* element, uint64* keys, size_t capacity) const = 0;
	virtual bool SetRange(CanvasId canvas, const char* element, float minimum, float maximum) = 0;
	virtual bool GetRange(CanvasId canvas, const char* element, float& minimum, float& maximum) const = 0;
	virtual bool IsCapturingKey(CanvasId canvas) const = 0;
	virtual bool CaptureNamedKey(CanvasId canvas, const char* name) = 0;
	// Project plugins register stable names for the authoring tools.
	virtual bool RegisterBinding(const SBindingDescriptor& field) = 0;
	virtual void VisitBindings(TBindingDescriptorVisitor visitor, void* context) const = 0;
	virtual bool PlayNamedAnimation(CanvasId canvas, const char* name, bool reverse = false) = 0;
	virtual bool PreviewNamedAnimation(CanvasId canvas, const char* name) = 0;
	virtual bool VisitNodeInspection(CanvasId canvas, const char* id, TResultVisitor<SNodeInspection> visitor, void* context) const = 0;
	bool InspectNode(CanvasId canvas, const char* id, SNodeInspection& inspection) const
	{
		return VisitNodeInspection(canvas, id, [](const SNodeInspection& result, void* context)
		{
			*static_cast<SNodeInspection*>(context) = { result.visibility, result.asset.c_str(), result.style.c_str(),
				result.binding.c_str(), result.action.c_str(), result.position, result.size, result.clipPosition,
				result.clipSize, result.focused, result.hovered, result.pressed };
		}, &inspection);
	}
	// Measures a preview without submitting renderer commands. Geometry uses the supplied logical client size.
	virtual bool MeasureCanvas(CanvasId canvas, const Vec2& clientSize) = 0;
	virtual float GetElementLayoutScale(CanvasId canvas, const char* element) const = 0;
	// The editor inserts a registered control as a normal widget instance. The asset remains independently cookable.
	virtual bool RegisterProjectControl(const SProjectControlDescriptor& control) = 0;
	virtual void VisitProjectControls(TProjectControlVisitor visitor, void* context) const = 0;
	virtual bool VisitInteraction(CanvasId canvas, const Vec2& normalizedPoint,
	                              TResultVisitor<SInteractionInspection> visitor, void* context) = 0;
	bool InspectInteraction(CanvasId canvas, const Vec2& normalizedPoint, SInteractionInspection& inspection)
	{
		return VisitInteraction(canvas, normalizedPoint, [](const SInteractionInspection& result, void* context)
		{
			*static_cast<SInteractionInspection*>(context) = { result.visualPath.c_str(), result.hitPath.c_str(),
				result.previousFocus.c_str(), result.focus.c_str() };
		}, &inspection);
	}
	virtual SBatchBreakdown GetBatchBreakdown(CanvasId canvas) const = 0;
	virtual bool RegisterAction(const char* name, const char* description) = 0;
	virtual void VisitActions(TActionDescriptorVisitor visitor, void* context) const = 0;
	// Origin and scale map authored layout units into the canvas's logical client area.
	virtual bool GetCanvasTransform(CanvasId canvas, Vec2& origin, float& scale) const = 0;
	virtual void SetAuthoringGuides(CanvasId canvas, const SCanvasGuides& guides) = 0;
	virtual void VisitCanvasInstances(TCanvasInstanceVisitor visitor, void* context) const = 0;
	virtual bool VisitCanvasDebugSnapshot(CanvasId canvas, TResultVisitor<SCanvasDebugSnapshot> visitor, void* context) const = 0;
	virtual bool SetCanvasTraceEnabled(CanvasId canvas, bool enabled) = 0;
	virtual bool VisitBinding(CanvasId canvas, const char* name, TResultVisitor<SBindingValue> visitor, void* context) const = 0;
	virtual bool SetControlStatePreview(CanvasId canvas, const char* element, EPreviewControlState state) = 0;
	// Per-edge fractions of the layout area, in left, top, right, bottom order. Null restores the asset's insets.
	virtual bool SetCanvasSafeArea(CanvasId canvas, const Vec4* insets) = 0;
	virtual bool RefreshRetainedLayer(CanvasId canvas, const char* element) = 0;
	// Samples a channel without changing playback. Colors are straight RGBA (0..255) from the rendered curve.
	virtual bool SampleAnimationTrack(CanvasId canvas, const char* element, const char* clip, const char* input,
	                                  ETrackProperty property, float time, Vec4& value) const = 0;
	virtual bool RouteViewportPointerWithModifiers(uint64 viewport, EPointerEvent event, const Vec2& position, bool extendSelection) = 0;
	// Returns the table column's field alongside a cell action, or an empty field for a row action.
	virtual bool PopListActionWithColumn(CanvasId canvas, SListAction& action, string& columnField) = 0;
};
}
