// Copyright 2004-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include <CryCore/BaseTypes.h>
#include <CryMath/Cry_Math.h>

using TUIFrameHandle = uint64;
using TUITextureHandle = uint64;
using TUIRenderTargetHandle = uint64;

struct SUIVertex
{
	Vec2 position;
	Vec2 uv;
	uint32 color = 0xffffffffu;
};

enum class EUIBlendMode : uint8
{
	NormalPremultiplied,
	Add,
	Multiply,
	Screen,
	Replace,
	NormalStraight
};

enum class EUIMaskOp : uint8
{
	None,
	Push,
	Pop,
	Test
};

enum class EUIShaderVariant : uint8
{
	Rgba,
	Alpha,
	SdfText,
	MaskWrite,
	Composite,
	BackdropBlur,
	RetainedLayer
};

enum class EUIColorSpace : uint8
{
	Srgb,
	Linear,
	Hdr10
};

struct SUISafeArea
{
	float left = 0.0f;
	float top = 0.0f;
	float right = 0.0f;
	float bottom = 0.0f;
};

// Identifies the renderer output that is active on the calling thread. Editor
// viewports use independent output ids and dimensions, while a standalone game
// normally renders through the base output (id zero).
struct SUIDisplayContext
{
	uint64 id = 0;
	uint32 width = 0;
	uint32 height = 0;
};

struct SUIScissorRect
{
	int32 x = 0;
	int32 y = 0;
	int32 width = 0;
	int32 height = 0;
};

// Fixed-size per-command data copied into SUIFrameWriteView::pConstants. Keeping
// this POD in the renderer protocol makes the immutable frame self-contained
// across the game/render-thread boundary.
struct SUICommandConstants
{
	// left, top, right, bottom in physical viewport pixels.
	Vec4 softClipRectangle = Vec4(0.0f, 0.0f, 0.0f, 0.0f);
	// Fade distance for the corresponding rectangle edge. Zero disables an edge.
	Vec4 softClipSoftness = Vec4(0.0f, 0.0f, 0.0f, 0.0f);
	uint64 layerSignature = 0;
	uint32 layerRefreshFrames = 0;
	uint32 layerRefreshRequest = 0;
	float blurRadius = 0.0f;
};

struct SUIDrawCommand
{
	uint32 firstIndex = 0;
	uint32 indexCount = 0;
	uint32 baseVertex = 0;
	// For RetainedLayer, the number of immediately following commands in the layer.
	uint32 layerCommandCount = 0;
	TUITextureHandle texture = 0;
	SUIScissorRect scissor;
	EUIBlendMode blend = EUIBlendMode::NormalPremultiplied;
	EUIMaskOp maskOp = EUIMaskOp::None;
	EUIShaderVariant shader = EUIShaderVariant::Rgba;
	uint8 stencilRef = 0;
	uint32 constantsOffset = 0;
};

struct SUIFrameDesc
{
	uint64 frameId = 0;
	uint32 deviceGeneration = 0;
	uint64 displayContext = 0;
	uint32 viewportWidth = 0;
	uint32 viewportHeight = 0;
	float logicalWidth = 0.0f;
	float logicalHeight = 0.0f;
	float dpiScale = 1.0f;
	SUISafeArea safeArea;
	EUIColorSpace colorSpace = EUIColorSpace::Srgb;
	TUIRenderTargetHandle renderTarget = 0;
};

struct SUIFrameCounts
{
	uint32 vertexCount = 0;
	uint32 indexCount = 0;
	uint32 commandCount = 0;
	uint32 constantsSize = 0;
	uint32 textureReferenceCount = 0;
	uint32 renderTargetReferenceCount = 0;
};

struct SUIFrameWriteView
{
	SUIVertex* pVertices = nullptr;
	uint32* pIndices = nullptr;
	SUIDrawCommand* pCommands = nullptr;
	uint8* pConstants = nullptr;
	TUITextureHandle* pTextureReferences = nullptr;
	TUIRenderTargetHandle* pRenderTargetReferences = nullptr;
};

enum class EUITextureFormat : uint8
{
	R8,
	Rgba8,
	Bgra8
};

struct SUITextureDesc
{
	uint32 width = 0;
	uint32 height = 0;
	EUITextureFormat format = EUITextureFormat::Rgba8;
	bool srgb = true;
	bool premultipliedAlpha = true;
};

struct SUITextureUpload
{
	const void* pData = nullptr;
	uint32 dataSize = 0;
	uint32 rowPitch = 0;
	uint32 x = 0;
	uint32 y = 0;
	uint32 width = 0;
	uint32 height = 0;
};

struct SUIRenderTargetDesc
{
	uint32 width = 0;
	uint32 height = 0;
	EUIColorSpace colorSpace = EUIColorSpace::Srgb;
	Vec4 clearColor = Vec4(0.0f, 0.0f, 0.0f, 0.0f);
	bool transient = true;
	bool clearOnRender = true;
};

struct IUIRenderer
{
	virtual ~IUIRenderer() = default;
	virtual bool AcquireFrame(const SUIFrameDesc& desc, const SUIFrameCounts& counts,
		TUIFrameHandle& outHandle, SUIFrameWriteView& outView) = 0;
	virtual void SubmitFrame(TUIFrameHandle frame) = 0;
	virtual void CancelFrame(TUIFrameHandle frame) = 0;
	virtual TUITextureHandle CreateTexture(const SUITextureDesc& desc,
		const SUITextureUpload& initialData) = 0;
	virtual void UpdateTextureRegion(TUITextureHandle texture, const SUITextureUpload& data) = 0;
	virtual void DestroyTexture(TUITextureHandle texture) = 0;
	// A render target has a separate target handle for SUIFrameDesc and a sampled
	// texture handle for Composite draw commands. Both handles are generation-safe.
	virtual TUIRenderTargetHandle CreateRenderTarget(const SUIRenderTargetDesc& desc,
		TUITextureHandle& outTexture) = 0;
	virtual void DestroyRenderTarget(TUIRenderTargetHandle renderTarget) = 0;
	// Used during plugin/renderer shutdown after render-thread commands are flushed.
	// Invalidates every writing, submitted, or in-flight CPU frame and releases its
	// strong resource references.
	virtual void DiscardAllFrames() = 0;
	virtual uint32 GetDeviceGeneration() const = 0;
#if CRY_PLATFORM_WEB
	// Cooked images can be uploaded by a browser renderer without a native texture ID.
	virtual TUITextureHandle LoadImage(const char* path, uint32& width, uint32& height) { return 0; }
#endif
	// Returns true when immutable UI frames are waiting for the specified output.
	// Storage-only implementations may keep the default unsupported result.
	virtual bool HasPendingFrames(uint64 displayContext) const
	{
		(void)displayContext;
		return false;
	}
	// Frame producers should query this after BeginFrame so their immutable frame
	// is routed to the same output that will execute the UI2D graphics stage.
	// Storage-only implementations may keep the default unsupported result.
	virtual bool GetActiveDisplayContext(SUIDisplayContext& outContext) const
	{
		outContext = {};
		return false;
	}
};
