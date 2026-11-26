#include "StdAfx.h"
#include "CryRenderSurface.h"

#include "CryFairyGuiSystem.h"

#include "../Runtime/Controls/GObject.h"
#include "../Runtime/Display/DisplayObject.h"
#include "../Runtime/Foundation/UIContext.h"
#include "../Runtime/Input/InputRouter.h"
#include "../Runtime/Rendering/DrawList.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace Cry::FairyGUI
{
CCryRenderSurface::CCryRenderSurface(CCryFairyGuiSystem& owner,
	SFairyGuiRenderSurfaceHandle handle, const SFairyGuiRenderSurfaceDesc& desc,
	FRenderTargetResource resource)
	: m_owner(owner)
	, m_handle(handle)
	, m_desc(desc)
	, m_resource(resource)
	, m_pDrawList(std::make_unique<CDrawList>())
{
}

CCryRenderSurface::~CCryRenderSurface()
{
	ReleaseRenderTarget();
}

void CCryRenderSurface::SetError(SFairyGuiError* pError, EFairyGuiErrorCode code,
	const char* message)
{
	if (pError == nullptr)
	{
		return;
	}
	pError->code = code;
	pError->offset = 0;
	std::snprintf(pError->message, sizeof(pError->message), "%s",
		message != nullptr ? message : "");
}

bool CCryRenderSurface::BindObject(SFairyGuiObjectHandle object,
	SFairyGuiError* pError)
{
	if (m_owner.m_shuttingDown)
	{
		SetError(pError, EFairyGuiErrorCode::SystemShuttingDown,
			"FairyGUI is shutting down");
		return false;
	}
	if (object.IsValid())
	{
		CGObject* const pObject = m_owner.m_pContext != nullptr
			? m_owner.m_pContext->Objects().ResolveAs<CGObject>(object) : nullptr;
		if (pObject == nullptr || pObject->IsDisposed() || pObject->DisplayObject() == nullptr)
		{
			SetError(pError, EFairyGuiErrorCode::InvalidArgument,
				"render surface object handle is invalid");
			return false;
		}
	}
	m_boundObject = object;
	m_hasMapping = false;
	m_dirty = true;
	SetError(pError, EFairyGuiErrorCode::None, "");
	return true;
}

bool CCryRenderSurface::GetTextureBinding(
	SFairyGuiRenderSurfaceTextureBinding& outBinding, SFairyGuiError* pError) const
{
	outBinding = {};
	if (!m_resource)
	{
		SetError(pError, EFairyGuiErrorCode::CapabilityUnavailable,
			"render surface texture is unavailable");
		return false;
	}
	outBinding.sampledTextureHandle = m_resource.texture;
	outBinding.stableMaterialTexture = !m_desc.transient;
	if (!m_desc.transient)
	{
		std::snprintf(outBinding.textureName, sizeof(outBinding.textureName),
			"$UI2DTarget_%016llx",
			static_cast<unsigned long long>(m_resource.target));
	}
	SetError(pError, EFairyGuiErrorCode::None, "");
	return true;
}

bool CCryRenderSurface::MapPoint(float surfaceX, float surfaceY, float& outStageX,
	float& outStageY, SFairyGuiError* pError) const
{
	outStageX = 0.0f;
	outStageY = 0.0f;
	if (!std::isfinite(surfaceX) || !std::isfinite(surfaceY) || !m_hasMapping
		|| m_sourceBounds.IsEmpty() || m_contentBounds.IsEmpty()
		|| !m_contentBounds.Contains({ surfaceX, surfaceY }))
	{
		SetError(pError, EFairyGuiErrorCode::InvalidArgument,
			"surface point is outside the rendered UI content");
		return false;
	}
	const float normalizedX = (surfaceX - m_contentBounds.x) / m_contentBounds.width;
	const float normalizedY = (surfaceY - m_contentBounds.y) / m_contentBounds.height;
	outStageX = m_sourceBounds.x + normalizedX * m_sourceBounds.width;
	outStageY = m_sourceBounds.y + normalizedY * m_sourceBounds.height;
	SetError(pError, EFairyGuiErrorCode::None, "");
	return true;
}

bool CCryRenderSurface::SubmitPointerEvent(
	const SFairyGuiSurfacePointerEvent& event, SFairyGuiError* pError)
{
	if (m_owner.m_pInputRouter == nullptr)
	{
		SetError(pError, EFairyGuiErrorCode::CapabilityUnavailable,
			"FairyGUI input router is unavailable");
		return false;
	}
	float stageX = 0.0f;
	float stageY = 0.0f;
	if (!MapPoint(event.surfaceX, event.surfaceY, stageX, stageY, pError))
	{
		return false;
	}
	FPointerInput input;
	switch (event.type)
	{
	case EFairyGuiSurfacePointerEventType::Down: input.type = FPointerInput::EType::Down; break;
	case EFairyGuiSurfacePointerEventType::Up: input.type = FPointerInput::EType::Up; break;
	case EFairyGuiSurfacePointerEventType::DoubleClick:
		input.type = FPointerInput::EType::DoubleClick; break;
	case EFairyGuiSurfacePointerEventType::Wheel: input.type = FPointerInput::EType::Wheel; break;
	case EFairyGuiSurfacePointerEventType::Cancel: input.type = FPointerInput::EType::Cancel; break;
	default: input.type = FPointerInput::EType::Move; break;
	}
	input.pointerId = event.pointerId;
	input.screenPosition = { stageX, stageY };
	input.wheelDelta = event.wheelDelta;
	input.buttons = event.buttons;
	input.modifiers = event.modifiers;
	m_owner.m_pInputRouter->Queue(input);
	SetError(pError, EFairyGuiErrorCode::None, "");
	return true;
}

bool CCryRenderSurface::Render(uint64_t frameId)
{
	if (!m_resource || m_pDrawList == nullptr
		|| (m_desc.updateMode == EFairyGuiRenderSurfaceUpdateMode::Manual && !m_dirty))
	{
		return false;
	}
	m_pDrawList->Clear();
	m_hasMapping = false;
	CGObject* const pObject = m_owner.m_pContext != nullptr && m_boundObject.IsValid()
		? m_owner.m_pContext->Objects().ResolveAs<CGObject>(m_boundObject) : nullptr;
	if (pObject != nullptr && !pObject->IsDisposed() && pObject->DisplayObject() != nullptr)
	{
		CDisplayObject* const pDisplayObject = pObject->DisplayObject();
		m_sourceBounds = pDisplayObject->WorldBounds();
		if (!m_sourceBounds.IsEmpty())
		{
			pDisplayObject->Render(*m_pDrawList);
			const float scale = std::min(
				static_cast<float>(m_desc.width) / m_sourceBounds.width,
				static_cast<float>(m_desc.height) / m_sourceBounds.height);
			m_contentBounds.width = m_sourceBounds.width * scale;
			m_contentBounds.height = m_sourceBounds.height * scale;
			m_contentBounds.x = (static_cast<float>(m_desc.width) - m_contentBounds.width) * 0.5f;
			m_contentBounds.y = (static_cast<float>(m_desc.height) - m_contentBounds.height) * 0.5f;
			m_pDrawList->TransformCoordinates(scale, {
				m_contentBounds.x - m_sourceBounds.x * scale,
				m_contentBounds.y - m_sourceBounds.y * scale });
			m_hasMapping = true;
		}
	}

	FRenderFrame frame;
	frame.frameId = frameId;
	frame.viewportWidth = m_desc.width;
	frame.viewportHeight = m_desc.height;
	frame.dpiScale = m_desc.dpiScale;
	frame.renderTarget = m_resource.target;
	switch (m_desc.colorSpace)
	{
	case EFairyGuiColorSpace::Linear: frame.colorSpace = FRenderFrame::EColorSpace::Linear; break;
	case EFairyGuiColorSpace::Hdr10: frame.colorSpace = FRenderFrame::EColorSpace::Hdr10; break;
	default: frame.colorSpace = FRenderFrame::EColorSpace::Srgb; break;
	}
	m_owner.m_renderer.SubmitFrame(frame, *m_pDrawList);
	m_dirty = false;
	return true;
}

void CCryRenderSurface::ReleaseRenderTarget()
{
	if (m_resource.target != 0)
	{
		m_owner.m_renderer.DestroyRenderTarget(m_resource.target);
		m_resource = {};
	}
}
}
