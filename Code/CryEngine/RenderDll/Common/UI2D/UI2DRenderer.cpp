#include "../../StdAfx.h"

#include "UI2DRenderer.h"

#include "../RenderThread.h"

bool CUI2DRenderer::AcquireFrame(const SUIFrameDesc& desc, const SUIFrameCounts& counts,
	TUIFrameHandle& outHandle, SUIFrameWriteView& outView)
{
	return m_framePool.AcquireFrame(desc, counts, outHandle, outView);
}

void CUI2DRenderer::SubmitFrame(TUIFrameHandle frame)
{
	if (SRenderThread* const pRenderThread = m_pRenderThread.load(std::memory_order_acquire))
	{
		pRenderThread->RC_UI2DSubmit(frame);
		return;
	}
	RT_SubmitFrame(frame);
}

void CUI2DRenderer::RT_SubmitFrame(TUIFrameHandle frame)
{
	const size_t before = m_framePool.SubmittedCount();
	m_framePool.SubmitFrame(frame);
	const size_t after = m_framePool.SubmittedCount();
	if (after != 0)
	{
		m_submittedFrames.fetch_add(1, std::memory_order_relaxed);
		if (before == after) m_droppedFrames.fetch_add(1, std::memory_order_relaxed);
	}
}

void CUI2DRenderer::CancelFrame(TUIFrameHandle frame)
{
	m_framePool.CancelFrame(frame);
}

TUITextureHandle CUI2DRenderer::CreateTexture(const SUITextureDesc& desc,
	const SUITextureUpload& initialData)
{
	return m_framePool.CreateTexture(desc, initialData);
}

void CUI2DRenderer::UpdateTextureRegion(TUITextureHandle texture, const SUITextureUpload& data)
{
	m_framePool.UpdateTextureRegion(texture, data);
}

void CUI2DRenderer::DestroyTexture(TUITextureHandle texture)
{
	m_framePool.DestroyTexture(texture);
}

TUIRenderTargetHandle CUI2DRenderer::CreateRenderTarget(const SUIRenderTargetDesc& desc,
	TUITextureHandle& outTexture)
{
	return m_framePool.CreateRenderTarget(desc, outTexture);
}

void CUI2DRenderer::DestroyRenderTarget(TUIRenderTargetHandle renderTarget)
{
	m_framePool.DestroyRenderTarget(renderTarget);
}

void CUI2DRenderer::DiscardAllFrames()
{
	m_framePool.DiscardAllFrames();
}

bool CUI2DRenderer::GetActiveDisplayContext(SUIDisplayContext& outContext) const
{
	outContext = {};
	const FActiveDisplayContextProvider provider =
		m_displayContextProvider.load(std::memory_order_acquire);
	const void* const pOwner = m_pDisplayContextOwner.load(std::memory_order_acquire);
	return provider != nullptr && pOwner != nullptr && provider(pOwner, outContext);
}

bool CUI2DRenderer::ConsumeLatest(uint64 displayContext, TUIFrameHandle& outHandle,
	CUI2DFramePool::SReadView& outView)
{
	if (!m_framePool.ConsumeLatest(displayContext, outHandle, outView)) return false;
	m_consumedFrames.fetch_add(1, std::memory_order_relaxed);
	m_vertices.fetch_add(outView.counts.vertexCount, std::memory_order_relaxed);
	m_indices.fetch_add(outView.counts.indexCount, std::memory_order_relaxed);
	m_drawCommands.fetch_add(outView.counts.commandCount, std::memory_order_relaxed);
	return true;
}

bool CUI2DRenderer::ConsumeNext(uint64 displayContext, TUIFrameHandle& outHandle,
	CUI2DFramePool::SReadView& outView)
{
	if (!m_framePool.ConsumeNext(displayContext, outHandle, outView)) return false;
	m_consumedFrames.fetch_add(1, std::memory_order_relaxed);
	m_vertices.fetch_add(outView.counts.vertexCount, std::memory_order_relaxed);
	m_indices.fetch_add(outView.counts.indexCount, std::memory_order_relaxed);
	m_drawCommands.fetch_add(outView.counts.commandCount, std::memory_order_relaxed);
	return true;
}

void CUI2DRenderer::ReleaseFrame(TUIFrameHandle frame)
{
	m_framePool.ReleaseFrame(frame);
}

void CUI2DRenderer::ConsumeTextureChanges(
	std::vector<CUI2DFramePool::STextureSnapshot>& outDirty,
	std::vector<TUITextureHandle>& outDestroyed)
{
	m_framePool.ConsumeTextureChanges(outDirty, outDestroyed);
}

void CUI2DRenderer::ConsumeRenderTargetChanges(
	std::vector<CUI2DFramePool::SRenderTargetSnapshot>& outCreated,
	std::vector<TUIRenderTargetHandle>& outDestroyed)
{
	m_framePool.ConsumeRenderTargetChanges(outCreated, outDestroyed);
}

void CUI2DRenderer::OnDeviceReset()
{
	m_framePool.OnDeviceReset();
}

CUI2DRenderer::SStats CUI2DRenderer::GetStats() const
{
	SStats stats;
	stats.submittedFrames = m_submittedFrames.load(std::memory_order_relaxed);
	stats.consumedFrames = m_consumedFrames.load(std::memory_order_relaxed);
	stats.droppedFrames = m_droppedFrames.load(std::memory_order_relaxed);
	stats.vertices = m_vertices.load(std::memory_order_relaxed);
	stats.indices = m_indices.load(std::memory_order_relaxed);
	stats.drawCommands = m_drawCommands.load(std::memory_order_relaxed);
	return stats;
}
