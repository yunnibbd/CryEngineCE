#pragma once

#include "../Interface/IUIRenderSurface.h"
#include "../Runtime/Foundation/PlatformServices.h"
#include "../Runtime/Foundation/UIMath.h"

#include <memory>

namespace Cry::FairyGUI
{
class CCryFairyGuiSystem;
class CDrawList;

class CCryRenderSurface final : public IUIRenderSurface
{
public:
	CCryRenderSurface(CCryFairyGuiSystem& owner,
		SFairyGuiRenderSurfaceHandle handle,
		const SFairyGuiRenderSurfaceDesc& desc,
		FRenderTargetResource resource);
	~CCryRenderSurface() override;

	SFairyGuiRenderSurfaceHandle GetHandle() const override { return m_handle; }
	const SFairyGuiRenderSurfaceDesc& GetDesc() const override { return m_desc; }
	SFairyGuiObjectHandle GetBoundObject() const override { return m_boundObject; }
	bool BindObject(SFairyGuiObjectHandle object,
		SFairyGuiError* pError = nullptr) override;
	bool GetTextureBinding(SFairyGuiRenderSurfaceTextureBinding& outBinding,
		SFairyGuiError* pError = nullptr) const override;
	void Invalidate() override { m_dirty = true; }
	bool MapPoint(float surfaceX, float surfaceY, float& outStageX,
		float& outStageY, SFairyGuiError* pError = nullptr) const override;
	bool SubmitPointerEvent(const SFairyGuiSurfacePointerEvent& event,
		SFairyGuiError* pError = nullptr) override;

	bool Render(uint64_t frameId);
	void ReleaseRenderTarget();

private:
	static void SetError(SFairyGuiError* pError, EFairyGuiErrorCode code,
		const char* message);

	CCryFairyGuiSystem& m_owner;
	SFairyGuiRenderSurfaceHandle m_handle;
	SFairyGuiRenderSurfaceDesc m_desc;
	FRenderTargetResource m_resource;
	SFairyGuiObjectHandle m_boundObject;
	std::unique_ptr<CDrawList> m_pDrawList;
	FRect m_sourceBounds;
	FRect m_contentBounds;
	bool m_hasMapping = false;
	bool m_dirty = true;
};
}
