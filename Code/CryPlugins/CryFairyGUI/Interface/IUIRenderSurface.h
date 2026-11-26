#pragma once

#include "FairyGuiHandles.h"
#include "FairyGuiTypes.h"

#include <cstdint>

namespace Cry::FairyGUI
{
enum class EFairyGuiRenderSurfaceUpdateMode : uint8_t
{
	EveryFrame,
	Manual
};

enum class EFairyGuiSurfacePointerEventType : uint8_t
{
	Move,
	Down,
	Up,
	DoubleClick,
	Wheel,
	Cancel
};

struct SFairyGuiRenderSurfaceDesc
{
	uint32_t width = 512;
	uint32_t height = 512;
	float dpiScale = 1.0f;
	EFairyGuiColorSpace colorSpace = EFairyGuiColorSpace::Srgb;
	float clearColor[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
	// Non-transient surfaces expose a stable renderer texture name suitable for
	// CryEngine material bindings. Transient surfaces may be pooled and only
	// guarantee the sampledTextureHandle used by UI2D.
	bool transient = false;
	bool clearOnRender = true;
	EFairyGuiRenderSurfaceUpdateMode updateMode = EFairyGuiRenderSurfaceUpdateMode::EveryFrame;
};

struct SFairyGuiRenderSurfaceTextureBinding
{
	uint64_t sampledTextureHandle = 0;
	char textureName[96] = {};
	bool stableMaterialTexture = false;
};

struct SFairyGuiSurfacePointerEvent
{
	EFairyGuiSurfacePointerEventType type = EFairyGuiSurfacePointerEventType::Move;
	uint32_t pointerId = 0;
	float surfaceX = 0.0f;
	float surfaceY = 0.0f;
	float wheelDelta = 0.0f;
	uint32_t buttons = 0;
	uint32_t modifiers = 0;
};

struct IUIRenderSurface
{
	virtual ~IUIRenderSurface() = default;
	virtual SFairyGuiRenderSurfaceHandle GetHandle() const = 0;
	virtual const SFairyGuiRenderSurfaceDesc& GetDesc() const = 0;
	virtual SFairyGuiObjectHandle GetBoundObject() const = 0;
	virtual bool BindObject(SFairyGuiObjectHandle object,
		SFairyGuiError* pError = nullptr) = 0;
	virtual bool GetTextureBinding(SFairyGuiRenderSurfaceTextureBinding& outBinding,
		SFairyGuiError* pError = nullptr) const = 0;
	virtual void Invalidate() = 0;
	virtual bool MapPoint(float surfaceX, float surfaceY, float& outStageX,
		float& outStageY, SFairyGuiError* pError = nullptr) const = 0;
	virtual bool SubmitPointerEvent(const SFairyGuiSurfacePointerEvent& event,
		SFairyGuiError* pError = nullptr) = 0;
};
}
