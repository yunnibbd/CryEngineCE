#pragma once

#include <CryRenderer/IUIRenderer.h>

#include <cstdint>
#include <functional>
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
	bool HasPendingFrames(uint64 displayContext) const override;

	bool ConsumeLatest(uint64 displayContext, TUIFrameHandle& outHandle, SReadView& outView);
	bool ConsumeLatest(uint64 displayContext, TUIRenderTargetHandle renderTarget,
		TUIFrameHandle& outHandle, SReadView& outView);
	// Consumes every route for one output deterministically. Off-screen targets
	// are returned in submission order and the screen route is always last so a
	// screen frame can sample render targets produced by the same UI update.
	bool ConsumeNext(uint64 displayContext, TUIFrameHandle& outHandle, SReadView& outView);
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
		uint64 submitOrder = 0;
	};
	struct SFrameRoute
	{
		uint64 displayContext = 0;
		TUIRenderTargetHandle renderTarget = 0;

		bool operator==(const SFrameRoute& other) const
		{
			return displayContext == other.displayContext && renderTarget == other.renderTarget;
		}
	};
	struct SFrameRouteHash
	{
		size_t operator()(const SFrameRoute& route) const
		{
			const size_t first = std::hash<uint64>()(route.displayContext);
			const size_t second = std::hash<TUIRenderTargetHandle>()(route.renderTarget);
			return first ^ (second + static_cast<size_t>(0x9e3779b9u) + (first << 6) + (first >> 2));
		}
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
	bool ConsumeRoute(const SFrameRoute& route, TUIFrameHandle& outHandle,
		SReadView& outView);
	void RemovePendingRoute(uint64 displayContext);
	void PopulateReadView(SFrameSlot& slot, SReadView& outView) const;

	mutable std::mutex m_mutex;
	std::vector<SFrameSlot> m_frames;
	std::vector<STextureSlot> m_textures;
	std::vector<SRenderTargetSlot> m_renderTargets;
	std::unordered_map<SFrameRoute, TUIFrameHandle, SFrameRouteHash> m_latestFrames;
	std::unordered_map<uint64, size_t> m_pendingRoutesByDisplayContext;
	std::unordered_set<TUITextureHandle> m_dirtyTextures;
	std::vector<STextureSnapshot> m_textureUpdates;
	std::vector<TUITextureHandle> m_destroyedTextures;
	std::unordered_set<TUIRenderTargetHandle> m_dirtyRenderTargets;
	std::vector<TUIRenderTargetHandle> m_destroyedRenderTargets;
	uint32 m_deviceGeneration = 1;
	uint64 m_nextSubmitOrder = 1;
};
