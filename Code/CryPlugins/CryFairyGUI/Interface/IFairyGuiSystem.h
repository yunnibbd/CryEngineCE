#pragma once

#include "FairyGuiHandles.h"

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

enum class EFairyGuiScaleMode : uint8_t
{
	MatchWidth,
	MatchHeight,
	MatchWidthOrHeight,
	NoScale
};

enum class EFairyGuiColorSpace : uint8_t
{
	Srgb,
	Linear,
	Hdr10
};

// Platform window integrations use this protocol to feed native IME composition
// without exposing Win32, SDL, Cocoa, or any other platform type to the runtime.
enum class EFairyGuiImeEventType : uint8_t
{
	Start,
	Update,
	Commit,
	Cancel
};

enum class EFairyGuiErrorCode : uint16_t
{
	None,
	InvalidArgument,
	InvalidUtf8,
	FileNotFound,
	ReadFailed,
	MalformedPackage,
	UnsupportedVersion,
	UnsupportedCompression,
	PackageNotFound,
	ResourceNotFound,
	CapabilityUnavailable,
	SystemShuttingDown
};

struct SFairyGuiError
{
	EFairyGuiErrorCode code = EFairyGuiErrorCode::None;
	uint64_t offset = 0;
	char message[256] = {};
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
	// selectionStart and selectionLength are Unicode-codepoint offsets inside
	// utf8Text, not byte offsets. utf8Text may be null for Start and Cancel.
	virtual bool SubmitImeEvent(
		EFairyGuiImeEventType type,
		const char* utf8Text,
		uint32_t selectionStart = 0,
		uint32_t selectionLength = 0,
		SFairyGuiError* pError = nullptr) = 0;
	virtual SFairyGuiRuntimeStats GetRuntimeStats() const = 0;
	virtual void Shutdown() = 0;
};
}
