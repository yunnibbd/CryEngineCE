#pragma once

#include "FairyGuiBusinessEvents.h"
#include "FairyGuiHandles.h"
#include "FairyGuiTypes.h"
#include "IUIRenderSurface.h"

#include <cstdint>

namespace Cry::FairyGUI
{
struct IFairyGuiObject;

using FFairyGuiListItemProvider = const char* (*)(uint32_t index, void* pUserData);
using FFairyGuiListItemRenderer = void (*)(uint32_t index, IFairyGuiObject* pItem,
	void* pUserData);

struct SFairyGuiTreeNodeDesc
{
	// Index of a previous descriptor that represents the parent folder, or -1
	// to attach the node to the invisible tree root.
	int32_t parentIndex = -1;
	const char* text = nullptr;
	const char* icon = nullptr;
	bool folder = false;
	bool expanded = false;
};

// A cheap, allocation-free snapshot intended for diagnostics, automated lifecycle
// gates, and in-engine profiling overlays. Counts describe the current UI context;
// the root object, when present, is included in liveObjectCount.
struct SFairyGuiRuntimeStats
{
	uint64_t frameId = 0;
	uint32_t liveObjectCount = 0;
	uint32_t livePackageCount = 0;
	uint32_t textureCount = 0;
	uint32_t listenerCount = 0;
	uint32_t businessEventListenerCount = 0;
	uint32_t renderSurfaceCount = 0;
	uint32_t activeTweenCount = 0;
	uint32_t activeTransitionCount = 0;
	uint32_t activeTimerCount = 0;
	uint32_t pendingAsyncLoadCount = 0;
	uint32_t queuedInputCount = 0;
	uint32_t pointerStateCount = 0;
	uint32_t pointerCaptureCount = 0;
	uint32_t movieClipCount = 0;
	uint32_t drawCallCount = 0;
	uint32_t vertexCount = 0;
	uint32_t indexCount = 0;
	bool hasFocus = false;
	bool dragDropActive = false;
	bool imeCompositionActive = false;
	bool shuttingDown = false;
};

using FFairyGuiPackageLoadCallback = void (*)(void* pUserData,
	SFairyGuiRequestHandle request, SFairyGuiPackageHandle package, const SFairyGuiError& error);

struct IFairyGuiSystem
{
	virtual ~IFairyGuiSystem() = default;

	virtual bool LoadPackage(
		const char* path,
		SFairyGuiPackageHandle& outHandle,
		SFairyGuiError* pError = nullptr) = 0;
	virtual bool LoadPackageAsync(
		const char* path,
		FFairyGuiPackageLoadCallback callback,
		void* pUserData,
		SFairyGuiRequestHandle& outRequest,
		SFairyGuiError* pError = nullptr) = 0;
	// Re-reads a package through CryPak and atomically replaces the metadata
	// used by future object creation. Existing objects retain the old immutable
	// package snapshot until they are disposed, so editor hot reload cannot
	// invalidate live handles or callbacks.
	virtual bool ReloadPackage(
		SFairyGuiPackageHandle package,
		SFairyGuiError* pError = nullptr) = 0;
	virtual void CancelRequest(SFairyGuiRequestHandle request) = 0;
	virtual void UnloadPackage(SFairyGuiPackageHandle package) = 0;
	virtual bool CreateObject(
		SFairyGuiPackageHandle package,
		const char* resourceName,
		SFairyGuiObjectHandle& outObject,
		SFairyGuiError* pError = nullptr) = 0;
	virtual SFairyGuiObjectHandle GetRoot() const = 0;
	virtual IFairyGuiObject* ResolveObject(SFairyGuiObjectHandle handle) = 0;
	// Moves an already constructed object below another component while
	// preserving its handle, listeners and runtime state. This is the native
	// equivalent of GComponent::addChild and is needed by package controllers
	// that construct screens into authored containers.
	virtual bool ReparentObject(
		SFairyGuiObjectHandle object,
		SFairyGuiObjectHandle newParent,
		SFairyGuiError* pError = nullptr) = 0;
	// Creates a runtime rectangle below an authored component. insertBefore may
	// be invalid to append the graph above the existing children. Colors use
	// packed RRGGBBAA, matching FairyGUI package graph records.
	virtual bool CreateRectangle(
		SFairyGuiObjectHandle parent,
		SFairyGuiObjectHandle insertBefore,
		float x,
		float y,
		float width,
		float height,
		float lineWidth,
		uint32_t lineColorRgba,
		uint32_t fillColorRgba,
		SFairyGuiObjectHandle& outObject,
		SFairyGuiError* pError = nullptr) = 0;
	// Creates a text object without requiring an authored FairyGUI package.
	// Alignment values match FairyGUI: 0 = left/top, 1 = center/middle,
	// 2 = right/bottom. Colors use packed RRGGBBAA.
	virtual bool CreateText(
		SFairyGuiObjectHandle parent,
		float x,
		float y,
		float width,
		float height,
		const char* text,
		float fontSize,
		uint32_t colorRgba,
		uint8_t horizontalAlign,
		uint8_t verticalAlign,
		bool bold,
		bool singleLine,
		SFairyGuiObjectHandle& outObject,
		SFairyGuiError* pError = nullptr) = 0;
	// Creates a non-interactive image directly from a CryPak/VFS texture path.
	// fillMode matches FairyGUI loader fill modes (0 = none, 4 = scale free,
	// 5 = scale without borders). This keeps native frontends independent of
	// authored SWF/GFX assets while still allowing existing DDS art to be reused.
	virtual bool CreateImage(
		SFairyGuiObjectHandle parent,
		float x,
		float y,
		float width,
		float height,
		const char* texturePath,
		uint8_t fillMode,
		float alpha,
		SFairyGuiObjectHandle& outObject,
		SFairyGuiError* pError = nullptr) = 0;
	// Binds the authored list item template to native game callbacks. Virtual
	// lists only instantiate visible rows; non-virtual lists are used for grid
	// and pagination layouts such as the official Bag example.
	virtual bool ConfigureList(
		SFairyGuiObjectHandle list,
		uint32_t itemCount,
		bool virtualList,
		FFairyGuiListItemProvider provider,
		FFairyGuiListItemRenderer renderer,
		void* pUserData,
		SFairyGuiError* pError = nullptr) = 0;
	virtual bool SetListItemCount(
		SFairyGuiObjectHandle list,
		uint32_t itemCount,
		SFairyGuiError* pError = nullptr) = 0;
	virtual bool ConfigureTree(
		SFairyGuiObjectHandle tree,
		const SFairyGuiTreeNodeDesc* pNodes,
		uint32_t nodeCount,
		SFairyGuiError* pError = nullptr) = 0;
	virtual void SetDesignResolution(
		uint32_t width,
		uint32_t height,
		EFairyGuiScaleMode mode) = 0;
	virtual void SetDpiScale(float dpiScale) = 0;
	virtual void SetSafeArea(float left, float top, float right, float bottom) = 0;
	virtual void SetColorSpace(EFairyGuiColorSpace colorSpace) = 0;
	// Injects a screen-space pointer event from a native platform window. This
	// is the primary touch/pen path because legacy CryInput exposes neither a
	// touch device type nor a multi-contact identifier. Multiple active pointer
	// IDs are routed independently by the runtime.
	virtual bool SubmitPointerEvent(
		const SFairyGuiPointerEvent& event,
		SFairyGuiError* pError = nullptr) = 0;
	// Re-resolves every authored source string against CryLocalization. Runtime
	// language changes are detected automatically; call this after reloading
	// localization data without changing the active language.
	virtual void RefreshLocalization() = 0;
	// selectionStart and selectionLength are Unicode-codepoint offsets inside
	// utf8Text, not byte offsets. utf8Text may be null for Start and Cancel.
	virtual bool SubmitImeEvent(
		EFairyGuiImeEventType type,
		const char* utf8Text,
		uint32_t selectionStart = 0,
		uint32_t selectionLength = 0,
		SFairyGuiError* pError = nullptr) = 0;
	// Synchronous, schema-matched business events replace the old string-based
	// UI method invocation model. Field storage only needs to remain valid for
	// the duration of PublishBusinessEvent.
	virtual SFairyGuiEventSubscriptionHandle SubscribeBusinessEvent(
		SFairyGuiBusinessEventType type,
		SFairyGuiBusinessEventSchema schema,
		FairyGuiBusinessEventCallback callback,
		void* pUserData,
		int32_t priority = 0,
		bool once = false) = 0;
	virtual bool UnsubscribeBusinessEvent(SFairyGuiEventSubscriptionHandle subscription) = 0;
	virtual bool PublishBusinessEvent(
		const SFairyGuiBusinessEvent& event,
		uint32_t* pDeliveredCount = nullptr,
		SFairyGuiError* pError = nullptr) = 0;
	virtual bool CreateRenderSurface(const SFairyGuiRenderSurfaceDesc& desc,
		SFairyGuiRenderSurfaceHandle& outHandle,
		SFairyGuiError* pError = nullptr) = 0;
	virtual void DestroyRenderSurface(SFairyGuiRenderSurfaceHandle surface) = 0;
	virtual IUIRenderSurface* ResolveRenderSurface(
		SFairyGuiRenderSurfaceHandle surface) = 0;
	virtual SFairyGuiRuntimeStats GetRuntimeStats() const = 0;
	virtual void Shutdown() = 0;
};
}
