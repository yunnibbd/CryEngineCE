#pragma once

#include <CryRenderer/IUIRenderer.h>

#include <cstdint>
#include <mutex>
#include <unordered_map>
#include <unordered_set>
#include <vector>

class CUI2DFramePool final : public IUIRenderer
{
public:
	struct SReadView
	{
		SUIFrameDesc desc;
		const SUIVertex* pVertices = nullptr;
		const uint32* pIndices = nullptr;
		const SUIDrawCommand* pCommands = nullptr;
		const uint8* pConstants = nullptr;
		const TUITextureHandle* pTextureReferences = nullptr;
		const TUIRenderTargetHandle* pRenderTargetReferences = nullptr;
		SUIFrameCounts counts;
	};
	struct STextureSnapshot
	{
		TUITextureHandle handle = 0;
		SUITextureDesc desc;
		std::vector<uint8> pixels;
		uint32 x = 0;
		uint32 y = 0;
		uint32 width = 0;
		uint32 height = 0;
		bool fullUpload = true;
	};
	struct SRenderTargetSnapshot
	{
		TUIRenderTargetHandle handle = 0;
		TUITextureHandle texture = 0;
		SUIRenderTargetDesc desc;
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
	uint32 GetDeviceGeneration() const override;

	bool ConsumeLatest(uint64 displayContext, TUIFrameHandle& outHandle, SReadView& outView);
	void ReleaseFrame(TUIFrameHandle frame);
	void OnDeviceReset();
	size_t SubmittedCount() const;
	void ConsumeTextureChanges(std::vector<STextureSnapshot>& outDirty,
		std::vector<TUITextureHandle>& outDestroyed);
	void ConsumeRenderTargetChanges(std::vector<SRenderTargetSnapshot>& outCreated,
		std::vector<TUIRenderTargetHandle>& outDestroyed);

private:
	enum class EFrameState : uint8 { Free, Writing, Submitted, InFlight };
	struct SFrameSlot
	{
		SUIFrameDesc desc;
		SUIFrameCounts counts;
		std::vector<SUIVertex> vertices;
		std::vector<uint32> indices;
		std::vector<SUIDrawCommand> commands;
		std::vector<uint8> constants;
		std::vector<TUITextureHandle> textureReferences;
		std::vector<TUIRenderTargetHandle> renderTargetReferences;
		uint32 generation = 1;
		EFrameState state = EFrameState::Free;
		bool holdsTextureReferences = false;
	};
	struct STextureSlot
	{
		SUITextureDesc desc;
		std::vector<uint8> pixels;
		uint32 generation = 1;
		uint32 frameReferences = 0;
		bool active = false;
		bool pendingDestroy = false;
		TUIRenderTargetHandle renderTargetOwner = 0;
	};
	struct SRenderTargetSlot
	{
		SUIRenderTargetDesc desc;
		TUITextureHandle texture = 0;
		uint32 generation = 1;
		uint32 frameReferences = 0;
		bool active = false;
		bool pendingDestroy = false;
	};
	bool ResolveFrame(TUIFrameHandle handle, size_t& outIndex) const;
	bool ResolveTexture(TUITextureHandle handle, size_t& outIndex) const;
	bool ResolveRenderTarget(TUIRenderTargetHandle handle, size_t& outIndex) const;
	void RecycleFrame(size_t index);
	void FinalizeTextureDestroy(size_t index, TUITextureHandle handle, bool publishDestroy = true);
	void TryFinalizeRenderTarget(size_t index, TUIRenderTargetHandle handle);
	void FinalizeRenderTargetDestroy(size_t index, TUIRenderTargetHandle handle);
	static uint32 NextGeneration(uint32 generation);
	static uint64 MakeHandle(size_t index, uint32 generation);
	static size_t HandleIndex(uint64 handle);
	static uint32 HandleGeneration(uint64 handle);
	static uint32 BytesPerPixel(EUITextureFormat format);

	mutable std::mutex m_mutex;
	std::vector<SFrameSlot> m_frames;
	std::vector<STextureSlot> m_textures;
	std::vector<SRenderTargetSlot> m_renderTargets;
	std::unordered_map<uint64, TUIFrameHandle> m_latestFrames;
	std::unordered_set<TUITextureHandle> m_dirtyTextures;
	std::vector<STextureSnapshot> m_textureUpdates;
	std::vector<TUITextureHandle> m_destroyedTextures;
	std::unordered_set<TUIRenderTargetHandle> m_dirtyRenderTargets;
	std::vector<TUIRenderTargetHandle> m_destroyedRenderTargets;
	uint32 m_deviceGeneration = 1;
};
