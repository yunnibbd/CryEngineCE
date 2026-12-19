#include "StdAfx.h"
#include "UI2DStage.h"

#include "../../Common/UI2D/UI2DRenderer.h"
#include "../../Common/Textures/Texture.h"
#include "Common/UtilityPasses.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <limits>

namespace
{
uint32 NextCapacity(uint32 requested)
{
	uint32 capacity = 256;
	while (capacity < requested && capacity <= std::numeric_limits<uint32>::max() / 2)
	{
		capacity *= 2;
	}
	return std::max(capacity, requested);
}
}

struct CUI2DStage::SBackdrop
{
	explicit SBackdrop(CGraphicsPipeline& pipeline) : downsample(&pipeline), blur(&pipeline) {}
	_smart_ptr<CTexture> capture;
	_smart_ptr<CTexture> filtered;
	_smart_ptr<CTexture> temporary;
	CStretchRectPass downsample;
	CGaussianBlurPass blur;
};

CUI2DStage::CUI2DStage(CGraphicsPipeline& graphicsPipeline)
	: CGraphicsPipelineStage(graphicsPipeline)
{
}

CUI2DStage::~CUI2DStage()
{
	ResetDeviceResources();
}

ETEX_Format CUI2DStage::GetRenderTargetFormat(EUIColorSpace colorSpace)
{
	return colorSpace == EUIColorSpace::Srgb ? eTF_R8G8B8A8 : eTF_R16G16B16A16F;
}

bool CUI2DStage::EnsureStencilTarget(CTexture*& target, uint32 width, uint32 height, const char* identifier)
{
	if (width == 0 || height == 0) return false;
	const ETEX_Format format = CRendererResources::s_hwTexFormatSupport.GetClosestFormatSupported(eTF_D24S8);
	if (target == nullptr)
	{
		const std::string name = m_graphicsPipeline.MakeUniqueTexIdentifierName(identifier);
		target = CTexture::GetOrCreateDepthStencil(name.c_str(), width, height,
			Clr_FarPlane, eTT_2D, FT_NOMIPS | FT_DONT_STREAM, format);
	}
	else if (target->GetWidth() != width || target->GetHeight() != height || !CTexture::IsTextureExist(target))
	{
		if (target->Invalidate(width, height, format) || !CTexture::IsTextureExist(target))
			target->CreateDepthStencil(format, Clr_FarPlane);
	}
	return target && CTexture::IsTextureExist(target) && (target->GetFlags() & FT_FAILED) == 0;
}

CTexture* CUI2DStage::CreateEffectTarget(const char* identifier, uint32 width, uint32 height, ETEX_Format format)
{
	char label[96];
	cry_sprintf(label, "%s_%llu", identifier, static_cast<unsigned long long>(++m_renderTargetNameSerial));
	const std::string name = m_graphicsPipeline.MakeUniqueTexIdentifierName(label);
	CTexture* target = CTexture::GetOrCreateRenderTarget(name.c_str(), width, height, Clr_Transparent,
		eTT_2D, FT_NOMIPS | FT_DONT_STREAM | FT_STATE_CLAMP, format);
	if (!CTexture::IsTextureExist(target) || (target->GetFlags() & FT_FAILED))
		SAFE_RELEASE(target);
	return target;
}

CTexture* CUI2DStage::BlurBackdrop(CTexture* source, uint32 width, uint32 height, float radius)
{
	if (!source || !source->GetDevTexture() || !CShaderMan::s_shPostEffects || !std::isfinite(radius) || radius <= 0.0f)
		return nullptr;
	PROFILE_LABEL_SCOPE("UI2D_BACKDROP_BLUR");
	const ETEX_Format format = source->GetDstFormat();
	if (!m_backdrop || m_backdrop->capture->GetWidth() != width || m_backdrop->capture->GetHeight() != height
		|| m_backdrop->capture->GetDstFormat() != format)
	{
		m_backdrop.reset();
		auto backdrop = std::make_unique<SBackdrop>(m_graphicsPipeline);
		backdrop->capture.Assign_NoAddRef(CreateEffectTarget("$UI2DBackdropInput", width, height, format));
		const uint32 halfWidth = (width + 1) / 2, halfHeight = (height + 1) / 2;
		backdrop->filtered.Assign_NoAddRef(CreateEffectTarget("$UI2DBackdropBlur", halfWidth, halfHeight, format));
		backdrop->temporary.Assign_NoAddRef(CreateEffectTarget("$UI2DBackdropTemporary", halfWidth, halfHeight, format));
		if (!backdrop->capture || !backdrop->filtered || !backdrop->temporary)
			return nullptr;
		m_backdrop = std::move(backdrop);
	}
	// Swapchain images need not expose a shader-resource view. Copy the already
	// drawn pixels into a sampleable image before running the existing blur pass.
	const SResourceRegionMapping region = { { 0, 0, 0, 0 }, { 0, 0, 0, 0 }, { width, height, 1, 1 }, 0 };
	GetDeviceObjectFactory().GetCoreCommandList().GetCopyInterface()->Copy(source->GetDevTexture(),
		m_backdrop->capture->GetDevTexture(), region);
	m_backdrop->downsample.Execute(m_backdrop->capture, m_backdrop->filtered);
	m_backdrop->blur.Execute(m_backdrop->filtered, m_backdrop->temporary, 1.0f, clamp_tpl(radius / 5.0f, 0.3f, 12.0f));
	return m_backdrop->filtered;
}

CUI2DStage::SRetainedLayer* CUI2DStage::AcquireRetainedLayer(uint64 id, uint32 width, uint32 height, ETEX_Format format)
{
	constexpr uint64 PixelBudget = 16 * 1024 * 1024;
	constexpr size_t MaxLayers = 8;
	const uint64 pixels = uint64(width) * height;
	if (!id || pixels > PixelBudget)
		return nullptr;
	const auto existing = m_retainedLayers.find(id);
	if (existing != m_retainedLayers.end())
	{
		SRetainedLayer& layer = existing->second;
		if (layer.texture->GetWidth() == width && layer.texture->GetHeight() == height && layer.texture->GetDstFormat() == format)
		{
			layer.touched = m_executionSerial;
			return &layer;
		}
		m_retainedLayers.erase(existing);
	}
	uint64 usedPixels = 0;
	for (const auto& entry : m_retainedLayers)
		usedPixels += uint64(entry.second.texture->GetWidth()) * entry.second.texture->GetHeight();
	while (m_retainedLayers.size() >= MaxLayers || usedPixels + pixels > PixelBudget)
	{
		const auto oldest = std::min_element(m_retainedLayers.begin(), m_retainedLayers.end(),
			[](const auto& a, const auto& b) { return a.second.touched < b.second.touched; });
		if (oldest->second.touched == m_executionSerial)
			return nullptr;
		usedPixels -= uint64(oldest->second.texture->GetWidth()) * oldest->second.texture->GetHeight();
		m_retainedLayers.erase(oldest);
	}
	SRetainedLayer layer;
	layer.texture.Assign_NoAddRef(CreateEffectTarget("$UI2DRetained", width, height, format));
	if (!layer.texture)
		return nullptr;
	layer.touched = m_executionSerial;
	return &m_retainedLayers.emplace(id, std::move(layer)).first->second;
}

void CUI2DStage::Init()
{
	// Geometry buffers are allocated lazily because UI can be disabled and because
	// package-driven screens have very different vertex counts.
}

void CUI2DStage::ReleaseBuffers()
{
	CDeviceBufferManager* const pBufferManager = CDeviceBufferManager::Instance();
	if (m_vertexBuffer != ~0u)
	{
		if (pBufferManager != nullptr) pBufferManager->Destroy(m_vertexBuffer);
		m_vertexBuffer = ~0u;
	}
	if (m_indexBuffer != ~0u)
	{
		if (pBufferManager != nullptr) pBufferManager->Destroy(m_indexBuffer);
		m_indexBuffer = ~0u;
	}
	m_vertexCapacity = 0;
	m_indexCapacity = 0;
}

bool CUI2DStage::EnsureBuffers(uint32 vertexCount, uint32 indexCount)
{
	CDeviceBufferManager* const pBufferManager = CDeviceBufferManager::Instance();
	if (pBufferManager == nullptr) return false;
	if (vertexCount > m_vertexCapacity)
	{
		if (m_vertexBuffer != ~0u) pBufferManager->Destroy(m_vertexBuffer);
		m_vertexCapacity = NextCapacity(vertexCount);
		m_vertexBuffer = pBufferManager->Create(BBT_VERTEX_BUFFER, BU_DYNAMIC,
			static_cast<buffer_size_t>(CDeviceBufferManager::AlignBufferSizeForStreaming(
				static_cast<buffer_size_t>(m_vertexCapacity) * sizeof(SVF_TP3F_C4B_T2F))));
	}
	if (indexCount > m_indexCapacity)
	{
		if (m_indexBuffer != ~0u) pBufferManager->Destroy(m_indexBuffer);
		m_indexCapacity = NextCapacity(indexCount);
		m_indexBuffer = pBufferManager->Create(BBT_INDEX_BUFFER, BU_DYNAMIC,
			static_cast<buffer_size_t>(CDeviceBufferManager::AlignBufferSizeForStreaming(
				static_cast<buffer_size_t>(m_indexCapacity) * sizeof(uint32))));
	}
	return (vertexCount == 0 || m_vertexBuffer != ~0u)
		&& (indexCount == 0 || m_indexBuffer != ~0u);
}

uint64 CUI2DStage::GetRenderState(EUIBlendMode blendMode) const
{
	const uint64 base = GS_NODEPTHTEST;
	switch (blendMode)
	{
	case EUIBlendMode::Add:
		return base | GS_BLSRC_ONE | GS_BLDST_ONE;
	case EUIBlendMode::Multiply:
		return base | GS_BLSRC_DSTCOL | GS_BLDST_ONEMINUSSRCALPHA;
	case EUIBlendMode::Screen:
		return base | GS_BLSRC_ONE | GS_BLDST_ONEMINUSSRCCOL;
	case EUIBlendMode::Replace:
		return base | GS_BLSRC_ONE | GS_BLDST_ZERO;
	case EUIBlendMode::NormalStraight:
		return base | GS_BLSRC_SRCALPHA | GS_BLDST_ONEMINUSSRCALPHA;
	default:
		return base | GS_BLSRC_ONE | GS_BLDST_ONEMINUSSRCALPHA;
	}
}

CTexture* CUI2DStage::ResolveTexture(TUITextureHandle handle) const
{
	const auto registered = m_textures.find(handle);
	if (registered != m_textures.end()) return registered->second;
	if (handle == 0 || handle > static_cast<TUITextureHandle>(std::numeric_limits<int>::max()))
	{
		return CRendererResources::s_ptexWhite;
	}
	CTexture* pTexture = CTexture::GetByID(static_cast<int>(handle));
	return pTexture != nullptr ? pTexture : CRendererResources::s_ptexWhite;
}

void CUI2DStage::ReleaseTextures()
{
	for (auto& entry : m_textures) SAFE_RELEASE(entry.second);
	m_textures.clear();
	m_renderTargets.clear();
}

void CUI2DStage::ResetDeviceResources()
{
	SAFE_RELEASE(m_pStencilTarget);
	SAFE_RELEASE(m_pLayerStencilTarget);
	m_primitives.clear();
	m_backdrop.reset();
	m_retainedLayers.clear();
	ReleaseTextures();
	CollectRetiredRenderTargets(true);
	ReleaseBuffers();
	SAFE_RELEASE(m_pShader);
}

void CUI2DStage::CollectRetiredRenderTargets(bool force)
{
	constexpr size_t MaxReadyTransientTargets = 8;
	size_t readyTransientTargets = 0;
	for (size_t index = 0; index < m_retiredRenderTargets.size(); )
	{
		SRetiredRenderTarget& retired = m_retiredRenderTargets[index];
		bool ready = retired.fence == 0 && m_executionSerial >= retired.readyAfterSerial;
		if (retired.fence != 0)
		{
			ready = GetDeviceObjectFactory().SyncFence(retired.fence, force, false) == S_OK;
			if (ready || force)
			{
				GetDeviceObjectFactory().ReleaseFence(retired.fence);
				retired.fence = 0;
				ready = true;
			}
		}
		if (force || (ready && (!retired.desc.transient
			|| readyTransientTargets++ >= MaxReadyTransientTargets)))
		{
			SAFE_RELEASE(retired.pTexture);
			m_retiredRenderTargets.erase(m_retiredRenderTargets.begin() + index);
			continue;
		}
		++index;
	}
}

void CUI2DStage::RetireRenderTarget(CTexture* pTexture, const SUIRenderTargetDesc& desc)
{
	if (pTexture == nullptr) return;
	SRetiredRenderTarget retired;
	retired.pTexture = pTexture;
	retired.desc = desc;
	retired.readyAfterSerial = m_executionSerial + 3;
	if (GetDeviceObjectFactory().CreateFence(retired.fence) != S_OK
		|| GetDeviceObjectFactory().IssueFence(retired.fence) != S_OK)
	{
		if (retired.fence != 0) GetDeviceObjectFactory().ReleaseFence(retired.fence);
		retired.fence = 0;
	}
	m_retiredRenderTargets.emplace_back(retired);
}

CTexture* CUI2DStage::AcquireRenderTarget(TUIRenderTargetHandle handle,
	const SUIRenderTargetDesc& desc)
{
	CollectRetiredRenderTargets(false);
	for (size_t index = 0; index < m_retiredRenderTargets.size(); ++index)
	{
		SRetiredRenderTarget& retired = m_retiredRenderTargets[index];
		if (retired.fence != 0 || m_executionSerial < retired.readyAfterSerial
			|| !retired.desc.transient || retired.desc.width != desc.width
			|| retired.desc.height != desc.height
			|| retired.desc.colorSpace != desc.colorSpace) continue;
		CTexture* const pTexture = retired.pTexture;
		m_retiredRenderTargets.erase(m_retiredRenderTargets.begin() + index);
		return pTexture;
	}
	char name[96];
	// Persistent render surfaces are referenced by CryEngine materials through
	// this deterministic name. Transient targets remain serially named because
	// they can be pooled and deliberately do not expose a stable material slot.
	const unsigned long long nameId = desc.transient
		? static_cast<unsigned long long>(++m_renderTargetNameSerial)
		: static_cast<unsigned long long>(handle);
	cry_sprintf(name, "$UI2DTarget_%016llx", nameId);
	uint32 flags = FT_DONT_STREAM | FT_NOMIPS | FT_STATE_CLAMP;
	if (desc.colorSpace == EUIColorSpace::Srgb) flags |= FT_USAGE_ALLOWREADSRGB;
	return CTexture::GetOrCreateRenderTarget(name, desc.width, desc.height,
		ColorF(desc.clearColor.x, desc.clearColor.y, desc.clearColor.z, desc.clearColor.w),
		eTT_2D, flags, GetRenderTargetFormat(desc.colorSpace));
}

void CUI2DStage::ProcessRenderTargetChanges(CUI2DRenderer& renderer)
{
	std::vector<CUI2DFramePool::SRenderTargetSnapshot> created;
	std::vector<TUIRenderTargetHandle> destroyed;
	renderer.ConsumeRenderTargetChanges(created, destroyed);
	for (const TUIRenderTargetHandle handle : destroyed)
	{
		const auto found = m_renderTargets.find(handle);
		if (found == m_renderTargets.end()) continue;
		m_textures.erase(found->second.texture);
		RetireRenderTarget(found->second.pTexture, found->second.desc);
		m_renderTargets.erase(found);
	}
	for (const CUI2DFramePool::SRenderTargetSnapshot& snapshot : created)
	{
		CTexture* const pTexture = AcquireRenderTarget(snapshot.handle, snapshot.desc);
		if (pTexture == nullptr) continue;
		SRenderTargetEntry entry;
		entry.texture = snapshot.texture;
		entry.desc = snapshot.desc;
		entry.pTexture = pTexture;
		m_renderTargets[snapshot.handle] = entry;
		m_textures[snapshot.texture] = pTexture;
	}
}

void CUI2DStage::ProcessTextureChanges(CUI2DRenderer& renderer)
{
	std::vector<CUI2DFramePool::STextureSnapshot> dirty;
	std::vector<TUITextureHandle> destroyed;
	renderer.ConsumeTextureChanges(dirty, destroyed);
	for (const TUITextureHandle handle : destroyed)
	{
		const auto found = m_textures.find(handle);
		if (found == m_textures.end()) continue;
		SAFE_RELEASE(found->second);
		m_textures.erase(found);
	}
	for (const CUI2DFramePool::STextureSnapshot& snapshot : dirty)
	{
		if (snapshot.pixels.empty()) continue;
		ETEX_Format format = eTF_R8G8B8A8;
		if (snapshot.desc.format == EUITextureFormat::R8) format = eTF_A8;
		else if (snapshot.desc.format == EUITextureFormat::Bgra8) format = eTF_B8G8R8A8;
		const auto found = m_textures.find(snapshot.handle);
		if (found != m_textures.end())
		{
			found->second->UpdateTextureRegion(snapshot.pixels.data(),
				static_cast<int>(snapshot.x), static_cast<int>(snapshot.y), 0,
				static_cast<int>(snapshot.width), static_cast<int>(snapshot.height), 1,
				format);
			continue;
		}
		if (!snapshot.fullUpload) continue;
		char name[64];
		cry_sprintf(name, "$UI2D_%016llx", static_cast<unsigned long long>(snapshot.handle));
		int flags = FT_DONT_STREAM | FT_NOMIPS | FT_STATE_CLAMP;
		if (snapshot.desc.srgb) flags |= FT_USAGE_ALLOWREADSRGB;
		CTexture* pTexture = CTexture::GetOrCreate2DTexture(name,
			static_cast<int>(snapshot.desc.width), static_cast<int>(snapshot.desc.height), 1,
			flags, nullptr, format);
		if (pTexture != nullptr)
		{
			pTexture->UpdateTextureRegion(snapshot.pixels.data(), 0, 0, 0,
				static_cast<int>(snapshot.desc.width), static_cast<int>(snapshot.desc.height), 1,
				format);
			m_textures.emplace(snapshot.handle, pTexture);
		}
	}
}

void CUI2DStage::Execute()
{
	++m_executionSerial;
	CUI2DRenderer* const pRenderer = static_cast<CUI2DRenderer*>(m_graphicsPipeline.GetUIRenderer());
	if (pRenderer == nullptr) return;
	CUI2DRenderer& renderer = *pRenderer;
	const uint32 deviceGeneration = renderer.GetDeviceGeneration();
	if (m_deviceGeneration == 0)
		m_deviceGeneration = deviceGeneration;
	else if (m_deviceGeneration != deviceGeneration)
	{
		ResetDeviceResources();
		m_deviceGeneration = deviceGeneration;
	}
	CollectRetiredRenderTargets(false);
	ProcessRenderTargetChanges(renderer);
	ProcessTextureChanges(renderer);
	const uint64 displayContext = static_cast<uint64>(GetRenderOutput().m_uniqueId);
	TUIFrameHandle frame = 0;
	CUI2DFramePool::SReadView view;
	while (renderer.ConsumeNext(displayContext, frame, view))
	{
		ExecuteFrame(renderer, frame, view);
	}
}

void CUI2DStage::ExecuteFrame(CUI2DRenderer& renderer, TUIFrameHandle frame,
	const CUI2DFramePool::SReadView& view)
{
	struct SFrameRelease
	{
		CUI2DRenderer& renderer;
		TUIFrameHandle frame;
		~SFrameRelease() { renderer.ReleaseFrame(frame); }
	} release{ renderer, frame };

	if (view.desc.viewportWidth == 0 || view.desc.viewportHeight == 0)
	{
		return;
	}

	CTexture* pTarget = GetRenderOutput().GetColorTarget();
	const SUIRenderTargetDesc* pTargetDesc = nullptr;
	if (view.desc.renderTarget != 0)
	{
		const auto found = m_renderTargets.find(view.desc.renderTarget);
		if (found == m_renderTargets.end()) return;
		pTarget = found->second.pTexture;
		pTargetDesc = &found->second.desc;
		if (view.desc.viewportWidth > pTargetDesc->width
			|| view.desc.viewportHeight > pTargetDesc->height
			|| view.desc.colorSpace != pTargetDesc->colorSpace) return;
	}
#if CRY_RENDERER_WEBGPU
	else if (auto* pDisplay = GetRenderOutput().GetDisplayContext())
	{
		if (pDisplay->IsNativeScalingEnabled())
			pTarget = pDisplay->GetCurrentBackBuffer();
	}
#endif
	if (pTarget == nullptr)
	{
		if (view.desc.frameId <= 2) CryLogAlways("[UI2D] Frame %llu has no color target",
			static_cast<unsigned long long>(view.desc.frameId));
		return;
	}
	// A queued frame can still describe the previous window size.
	if (view.desc.viewportWidth > static_cast<uint32>(pTarget->GetWidth())
	    || view.desc.viewportHeight > static_cast<uint32>(pTarget->GetHeight()))
	{
		return;
	}
	if (pTargetDesc != nullptr && pTargetDesc->clearOnRender)
	{
		CClearSurfacePass::Execute(pTarget, ColorF(pTargetDesc->clearColor.x,
			pTargetDesc->clearColor.y, pTargetDesc->clearColor.z,
			pTargetDesc->clearColor.w));
	}
	// An empty surface frame is still meaningful: it clears a persistent target
	// so removed UI does not leave stale material contents behind.
	if (view.counts.vertexCount == 0 || view.counts.indexCount == 0
		|| view.counts.commandCount == 0)
	{
		return;
	}

	// Validate the immutable frame before touching GPU resources.
	for (uint32 index = 0; index < view.counts.commandCount; ++index)
	{
		const SUIDrawCommand& command = view.pCommands[index];
		if (command.firstIndex > view.counts.indexCount
			|| command.indexCount > view.counts.indexCount - command.firstIndex
			|| command.baseVertex > view.counts.vertexCount
			|| command.constantsOffset > view.counts.constantsSize
			|| sizeof(SUICommandConstants) > view.counts.constantsSize - command.constantsOffset)
		{
			return;
		}
		for (uint32 offset = 0; offset < command.indexCount; ++offset)
		{
			const uint64 vertexIndex = static_cast<uint64>(command.baseVertex)
				+ view.pIndices[command.firstIndex + offset];
			if (vertexIndex >= view.counts.vertexCount) return;
		}
	}

	if (!EnsureBuffers(view.counts.vertexCount, view.counts.indexCount))
	{
		if (view.desc.frameId <= 2) CryLogAlways("[UI2D] Frame %llu could not allocate buffers",
			static_cast<unsigned long long>(view.desc.frameId));
		return;
	}
	if (m_pShader == nullptr)
	{
		SCOPED_ALLOW_FILE_ACCESS_FROM_THIS_THREAD();
		IRenderer* const pRenderInterface = m_graphicsPipeline.GetRenderer();
		if (pRenderInterface == nullptr) return;
		// This stage owns the shader and releases it on device reset.
		m_pShader = static_cast<CShader*>(pRenderInterface->EF_LoadShader("UI2D", 0));
		if (m_pShader == nullptr)
		{
			if (view.desc.frameId <= 2) CryLogAlways("[UI2D] Frame %llu could not load shader",
				static_cast<unsigned long long>(view.desc.frameId));
			return;
		}
	}

	m_vertices.resize(view.counts.vertexCount);
	const float scaleX = 2.0f / static_cast<float>(view.desc.viewportWidth);
	const float scaleY = 2.0f / static_cast<float>(view.desc.viewportHeight);
	for (uint32 index = 0; index < view.counts.vertexCount; ++index)
	{
		const SUIVertex& source = view.pVertices[index];
		SVF_TP3F_C4B_T2F& target = m_vertices[index];
		target.pos = Vec4f(source.position.x * scaleX - 1.0f,
			1.0f - source.position.y * scaleY, 0.0f, 1.0f);
		target.st = source.uv;
		target.color.dcolor = source.color;
	}

	CDeviceBufferManager* const pBufferManager = CDeviceBufferManager::Instance();
	if (pBufferManager == nullptr
		|| !pBufferManager->UpdateBuffer(m_vertexBuffer, m_vertices.data(),
		static_cast<buffer_size_t>(m_vertices.size()) * sizeof(m_vertices[0]))
		|| !pBufferManager->UpdateBuffer(m_indexBuffer, view.pIndices,
			static_cast<buffer_size_t>(view.counts.indexCount) * sizeof(uint32)))
	{
		return;
	}

	// A dynamic buffer write can move its backing allocation without changing its handle.
	auto* const pGraphics = GetDeviceObjectFactory().GetCoreCommandList().GetGraphicsInterface();
	pGraphics->InvalidateGeometryStreams();

	const bool hasMasks = std::any_of(view.pCommands, view.pCommands + view.counts.commandCount,
		[](const SUIDrawCommand& command) { return command.maskOp != EUIMaskOp::None; });
	if (hasMasks)
	{
		if (!EnsureStencilTarget(m_pStencilTarget, view.desc.viewportWidth, view.desc.viewportHeight, "$UI2DStencil")) return;
		CClearSurfacePass::Execute(m_pStencilTarget, CLEAR_STENCIL, Clr_Unused.r, 0);
	}
	const SRenderViewport viewport(0, 0, static_cast<int>(view.desc.viewportWidth),
		static_cast<int>(view.desc.viewportHeight));
	static const CCryNameTSCRC rgbaTechnique("UI_RGBA");
	static const CCryNameTSCRC alphaTechnique("UI_Alpha");
	static const CCryNameTSCRC sdfTechnique("UI_SDFText");
	static const CCryNameTSCRC maskTechnique("UI_MaskWrite");
	static const CCryNameTSCRC compositeTechnique("UI_Composite");
	// Resource sets from the previous UI frame are destroyed here. A new set can
	// reuse an address from the command list's cache even when its texture differs.
	pGraphics->InvalidateResourceBindings();
	m_primitives.clear();
	m_primitives.reserve(view.counts.commandCount);

	const auto draw = [&](const SUIDrawCommand& command, CTexture* colorTarget, CTexture* stencilTarget, CTexture* effectTexture)
	{
		if (command.indexCount == 0) return true;
		// Test against reference zero is used by a top-level inverted FairyGUI
		// mask. Push and Pop still require a non-zero level.
		if (command.maskOp != EUIMaskOp::None
			&& (command.stencilRef > 254
				|| (command.stencilRef == 0 && command.maskOp != EUIMaskOp::Test))) return true;

		const int left = std::max(0, command.scissor.x);
		const int top = std::max(0, command.scissor.y);
		const int right = std::min(static_cast<int>(view.desc.viewportWidth),
			command.scissor.x + std::max(0, command.scissor.width));
		const int bottom = std::min(static_cast<int>(view.desc.viewportHeight),
			command.scissor.y + std::max(0, command.scissor.height));
		if (right <= left || bottom <= top) return true;

		const bool writesMask = command.maskOp == EUIMaskOp::Push
			|| command.maskOp == EUIMaskOp::Pop;
		// An untextured MaskWrite command covers its entire geometry. Only
		// texture masks need the alpha test in UI_MaskWrite.
		const bool testsMaskAlpha = writesMask
			&& (command.shader != EUIShaderVariant::MaskWrite || command.texture != 0);
		m_primitives.emplace_back(testsMaskAlpha
			? CRenderPrimitive::eFlags_None
			: CRenderPrimitive::eFlags_ReflectShaderConstants_PS);
		CRenderPrimitive& primitive = m_primitives.back();
		const CCryNameTSCRC* pTechnique = &rgbaTechnique;
		if (testsMaskAlpha)
			pTechnique = &maskTechnique;
		else if (command.shader == EUIShaderVariant::Alpha) pTechnique = &alphaTechnique;
		else if (command.shader == EUIShaderVariant::SdfText) pTechnique = &sdfTechnique;
		// Generated effect textures already contain premultiplied color. The
		// standard RGBA technique samples them with the same tint and clip.
		else if (command.shader == EUIShaderVariant::Composite) pTechnique = &compositeTechnique;
		primitive.SetTechnique(m_pShader, *pTechnique, 0);
		uint64 renderState = GetRenderState(command.blend);
		if (writesMask)
			renderState |= GS_STENCIL | GS_NOCOLMASK_RGBA;
		else if (command.maskOp == EUIMaskOp::Test)
			renderState |= GS_STENCIL;
		primitive.SetRenderState(renderState);
		if (command.maskOp != EUIMaskOp::None)
		{
			int stencilOperation = FSS_STENCOP_KEEP;
			uint8 stencilReference = command.stencilRef;
			uint8 stencilWriteMask = 0;
			if (command.maskOp == EUIMaskOp::Push)
			{
				stencilOperation = FSS_STENCOP_INCR;
				stencilReference = static_cast<uint8>(command.stencilRef - 1);
				stencilWriteMask = 0xff;
			}
			else if (command.maskOp == EUIMaskOp::Pop)
			{
				stencilOperation = FSS_STENCOP_DECR;
				stencilWriteMask = 0xff;
			}
			const int stencilState = STENC_FUNC(FSS_STENCFUNC_EQUAL)
				| STENCOP_FAIL(FSS_STENCOP_KEEP)
				| STENCOP_ZFAIL(FSS_STENCOP_KEEP)
				| STENCOP_PASS(stencilOperation);
			primitive.SetStencilState(stencilState, stencilReference, 0xff, stencilWriteMask);
		}
		primitive.SetCullMode(eCULL_None);
		primitive.SetCustomVertexStream(m_vertexBuffer, EDefaultInputLayouts::TP3F_C4B_T2F,
			sizeof(SVF_TP3F_C4B_T2F));
		primitive.SetCustomIndexStream(m_indexBuffer, Index32);
		primitive.SetDrawInfo(eptTriangleList, command.baseVertex, command.firstIndex,
			command.indexCount);
		primitive.SetTexture(0, effectTexture ? effectTexture : ResolveTexture(command.texture));
		primitive.SetSampler(0, EDefaultSamplerStates::LinearClamp);

		m_renderPass.SetRenderTarget(0, colorTarget);
		m_renderPass.SetDepthTarget(stencilTarget);
		m_renderPass.SetViewport(viewport);
		D3DRectangle scissor;
		scissor.left = left;
		scissor.top = top;
		scissor.right = right;
		scissor.bottom = bottom;
		m_renderPass.SetScissor(true, scissor);
		m_renderPass.BeginAddingPrimitives();
		if (primitive.Compile(m_renderPass) == CRenderPrimitive::eDirty_None)
		{
			if (!testsMaskAlpha)
			{
				SUICommandConstants constants;
				std::memcpy(&constants, view.pConstants + command.constantsOffset, sizeof(constants));
				static const CCryNameR softClipRectangle("UI_SoftClipRectangle");
				static const CCryNameR softClipSoftness("UI_SoftClipSoftness");
				auto& constantManager = primitive.GetConstantManager();
				constantManager.BeginNamedConstantUpdate();
				constantManager.SetNamedConstant(softClipRectangle,
					constants.softClipRectangle, eHWSC_Pixel);
				constantManager.SetNamedConstant(softClipSoftness,
					constants.softClipSoftness, eHWSC_Pixel);
				constantManager.EndNamedConstantUpdate(&m_renderPass.GetViewport(),
					m_graphicsPipeline.GetCurrentRenderView());
			}
			if (m_renderPass.AddPrimitive(&primitive))
			{
				m_renderPass.Execute();
				return true;
			}
		}
		else if (view.desc.frameId <= 2)
		{
			CryLogAlways("[UI2D] Could not build the UI render pipeline. Check the installed shader cache for this renderer.");
		}
		return false;
	};

	CTexture* const screenStencil = hasMasks ? m_pStencilTarget : nullptr;
	const uint32 width = view.desc.viewportWidth, height = view.desc.viewportHeight;
	for (uint32 index = 0; index < view.counts.commandCount; ++index)
	{
		const SUIDrawCommand& command = view.pCommands[index];
		if (command.shader == EUIShaderVariant::RetainedLayer)
		{
			const uint32 length = command.layerCommandCount;
			if (!length || length >= view.counts.commandCount - index)
				continue;
			SRetainedLayer* layer = AcquireRetainedLayer(command.texture, width, height, pTarget->GetDstFormat());
			if (!layer)
				continue;
			SUICommandConstants constants;
			std::memcpy(&constants, view.pConstants + command.constantsOffset, sizeof(constants));
			const bool due = constants.layerRefreshFrames
				? m_executionSerial - layer->refreshed >= constants.layerRefreshFrames : constants.layerSignature != layer->signature;
			if (due || !layer->refreshed || layer->request != constants.layerRefreshRequest)
			{
				PROFILE_LABEL_SCOPE("UI2D_RETAINED_LAYER_REFRESH");
				const auto* first = view.pCommands + index + 1;
				const auto* end = first + length;
				CTexture* layerStencil = nullptr;
				if (std::any_of(first, end, [](const SUIDrawCommand& item) { return item.maskOp != EUIMaskOp::None; }))
				{
					if (!EnsureStencilTarget(m_pLayerStencilTarget, width, height, "$UI2DLayerStencil"))
						continue;
					layerStencil = m_pLayerStencilTarget;
					CClearSurfacePass::Execute(layerStencil, CLEAR_STENCIL, Clr_Unused.r, 0);
				}
				CClearSurfacePass::Execute(layer->texture, Clr_Transparent);
				if (!std::all_of(first, end, [&](const SUIDrawCommand& item) { return draw(item, layer->texture, layerStencil, nullptr); }))
					continue;
				layer->signature = constants.layerSignature;
				layer->request = constants.layerRefreshRequest;
				layer->refreshed = m_executionSerial;
			}
			if (draw(command, pTarget, screenStencil, layer->texture))
				index += length;
			continue;
		}
		if (command.shader == EUIShaderVariant::BackdropBlur)
		{
			SUICommandConstants constants;
			std::memcpy(&constants, view.pConstants + command.constantsOffset, sizeof(constants));
			if (CTexture* backdrop = BlurBackdrop(pTarget, width, height, constants.blurRadius))
				draw(command, pTarget, screenStencil, backdrop);
			continue;
		}
		draw(command, pTarget, screenStencil, nullptr);
	}
}
