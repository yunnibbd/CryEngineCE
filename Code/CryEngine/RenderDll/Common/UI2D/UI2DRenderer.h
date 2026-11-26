#pragma once

#include "UI2DFramePool.h"

#include <atomic>

struct SRenderThread;

class CUI2DRenderer final : public IUIRenderer
{
public:
	using FActiveDisplayContextProvider = bool (*)(const void* pOwner,
		SUIDisplayContext& outContext);

	struct SStats
	{
		uint64 submittedFrames = 0;
		uint64 consumedFrames = 0;
		uint64 droppedFrames = 0;
		uint64 vertices = 0;
		uint64 indices = 0;
		uint64 drawCommands = 0;
	};

	bool AcquireFrame(const SUIFrameDesc& desc, const SUIFrameCounts& counts,
		TUIFrameHandle& outHandle, SUIFrameWriteView& outView) override;
	void SubmitFrame(TUIFrameHandle frame) override;
	void CancelFrame(TUIFrameHandle frame) override;
	TUITextureHandle CreateTexture(const SUITextureDesc& desc,
		const SUITextureUpload& initialData) override;
	void UpdateTextureRegion(TUITextureHandle texture, const SUITextureUpload& data) override;
	void DestroyTexture(TUITextureHandle texture) override;
	TUIRenderTargetHandle CreateRenderTarget(const SUIRenderTargetDesc& desc,
		TUITextureHandle& outTexture) override;
	void DestroyRenderTarget(TUIRenderTargetHandle renderTarget) override;
	void DiscardAllFrames() override;
	uint32 GetDeviceGeneration() const override { return m_framePool.GetDeviceGeneration(); }
	bool HasPendingFrames(uint64 displayContext) const override
	{
		return m_framePool.HasPendingFrames(displayContext);
	}
	bool GetActiveDisplayContext(SUIDisplayContext& outContext) const override;

	bool ConsumeLatest(uint64 displayContext, TUIFrameHandle& outHandle,
		CUI2DFramePool::SReadView& outView);
	bool ConsumeNext(uint64 displayContext, TUIFrameHandle& outHandle,
		CUI2DFramePool::SReadView& outView);
	void RT_SubmitFrame(TUIFrameHandle frame);
	void ReleaseFrame(TUIFrameHandle frame);
	void ConsumeTextureChanges(std::vector<CUI2DFramePool::STextureSnapshot>& outDirty,
		std::vector<TUITextureHandle>& outDestroyed);
	void ConsumeRenderTargetChanges(
		std::vector<CUI2DFramePool::SRenderTargetSnapshot>& outCreated,
		std::vector<TUIRenderTargetHandle>& outDestroyed);
	void OnDeviceReset();
	SStats GetStats() const;
	void SetRenderThread(SRenderThread* pRenderThread)
	{
		m_pRenderThread.store(pRenderThread, std::memory_order_release);
	}
	void SetActiveDisplayContextProvider(const void* pOwner,
		FActiveDisplayContextProvider provider)
	{
		m_pDisplayContextOwner.store(pOwner, std::memory_order_release);
		m_displayContextProvider.store(provider, std::memory_order_release);
	}

private:
	CUI2DFramePool m_framePool;
	std::atomic<SRenderThread*> m_pRenderThread{ nullptr };
	std::atomic<const void*> m_pDisplayContextOwner{ nullptr };
	std::atomic<FActiveDisplayContextProvider> m_displayContextProvider{ nullptr };
	std::atomic<uint64> m_submittedFrames{ 0 };
	std::atomic<uint64> m_consumedFrames{ 0 };
	std::atomic<uint64> m_droppedFrames{ 0 };
	std::atomic<uint64> m_vertices{ 0 };
	std::atomic<uint64> m_indices{ 0 };
	std::atomic<uint64> m_drawCommands{ 0 };
};
