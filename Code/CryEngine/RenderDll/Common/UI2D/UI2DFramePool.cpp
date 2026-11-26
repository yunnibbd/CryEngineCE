#if !defined(NOT_USE_CRY_MEMORY_MANAGER)
#include "../../StdAfx.h"
#endif

#include "UI2DFramePool.h"

#include <algorithm>
#include <cstring>
#include <limits>

namespace
{
constexpr uint32 MaxVertices = 4u * 1024u * 1024u;
constexpr uint32 MaxIndices = 8u * 1024u * 1024u;
constexpr uint32 MaxCommands = 1024u * 1024u;
constexpr uint32 MaxConstants = 64u * 1024u * 1024u;
constexpr size_t MaxRenderTargets = 256u;
constexpr size_t MaxWritingFrames = 3u;
constexpr size_t MaxFrameSlots = MaxRenderTargets + MaxWritingFrames;
}

uint32 CUI2DFramePool::NextGeneration(uint32 generation)
{
	++generation;
	return generation == 0 ? 1 : generation;
}

uint64 CUI2DFramePool::MakeHandle(size_t index, uint32 generation)
{
	return (static_cast<uint64>(generation) << 32) | static_cast<uint32>(index);
}

size_t CUI2DFramePool::HandleIndex(uint64 handle) { return static_cast<uint32>(handle); }
uint32 CUI2DFramePool::HandleGeneration(uint64 handle) { return static_cast<uint32>(handle >> 32); }

bool CUI2DFramePool::ResolveFrame(TUIFrameHandle handle, size_t& outIndex) const
{
	const size_t index = HandleIndex(handle);
	if (handle == 0 || index >= m_frames.size() || m_frames[index].generation != HandleGeneration(handle)
		|| m_frames[index].state == EFrameState::Free) return false;
	outIndex = index;
	return true;
}

bool CUI2DFramePool::AcquireFrame(const SUIFrameDesc& desc, const SUIFrameCounts& counts,
	TUIFrameHandle& outHandle, SUIFrameWriteView& outView)
{
	outHandle = 0;
	outView = {};
	if (counts.vertexCount > MaxVertices || counts.indexCount > MaxIndices
		|| counts.commandCount > MaxCommands || counts.constantsSize > MaxConstants) return false;
	std::lock_guard<std::mutex> lock(m_mutex);
	size_t writingFrames = 0;
	for (const SFrameSlot& frame : m_frames)
		writingFrames += frame.state == EFrameState::Writing ? 1u : 0u;
	if (writingFrames >= MaxWritingFrames) return false;
	size_t index = 0;
	for (; index < m_frames.size() && m_frames[index].state != EFrameState::Free; ++index) {}
	if (index == m_frames.size())
	{
		if (m_frames.size() >= MaxFrameSlots) return false;
		m_frames.emplace_back();
	}
	SFrameSlot& slot = m_frames[index];
	slot.vertices.resize(counts.vertexCount);
	slot.indices.resize(counts.indexCount);
	slot.commands.resize(counts.commandCount);
	slot.constants.resize(counts.constantsSize);
	slot.textureReferences.resize(counts.textureReferenceCount);
	slot.renderTargetReferences.resize(counts.renderTargetReferenceCount);
	slot.desc = desc;
	slot.desc.deviceGeneration = m_deviceGeneration;
	slot.counts = counts;
	slot.state = EFrameState::Writing;
	slot.holdsTextureReferences = false;
	outHandle = MakeHandle(index, slot.generation);
	outView.pVertices = slot.vertices.data();
	outView.pIndices = slot.indices.data();
	outView.pCommands = slot.commands.data();
	outView.pConstants = slot.constants.data();
	outView.pTextureReferences = slot.textureReferences.data();
	outView.pRenderTargetReferences = slot.renderTargetReferences.data();
	return true;
}

void CUI2DFramePool::SubmitFrame(TUIFrameHandle frame)
{
	std::lock_guard<std::mutex> lock(m_mutex);
	size_t index = 0;
	if (!ResolveFrame(frame, index) || m_frames[index].state != EFrameState::Writing) return;
	SFrameSlot& slot = m_frames[index];
	for (const TUITextureHandle texture : slot.textureReferences)
	{
		size_t textureIndex = 0;
		if (ResolveTexture(texture, textureIndex)) ++m_textures[textureIndex].frameReferences;
	}
	if (slot.desc.renderTarget != 0)
	{
		size_t targetIndex = 0;
		if (ResolveRenderTarget(slot.desc.renderTarget, targetIndex))
			++m_renderTargets[targetIndex].frameReferences;
	}
	for (size_t reference = 0; reference < slot.renderTargetReferences.size(); ++reference)
	{
		const TUIRenderTargetHandle target = slot.renderTargetReferences[reference];
		if (target == slot.desc.renderTarget) continue;
		bool alreadyReferenced = false;
		for (size_t previous = 0; previous < reference; ++previous)
			alreadyReferenced |= slot.renderTargetReferences[previous] == target;
		if (alreadyReferenced) continue;
		size_t targetIndex = 0;
		if (ResolveRenderTarget(target, targetIndex)) ++m_renderTargets[targetIndex].frameReferences;
	}
	slot.holdsTextureReferences = true;
	const SFrameRoute route{ slot.desc.displayContext, slot.desc.renderTarget };
	const auto previous = m_latestFrames.find(route);
	if (previous != m_latestFrames.end())
	{
		size_t previousIndex = 0;
		if (ResolveFrame(previous->second, previousIndex)
			&& m_frames[previousIndex].state == EFrameState::Submitted) RecycleFrame(previousIndex);
	}
	slot.state = EFrameState::Submitted;
	slot.submitOrder = m_nextSubmitOrder++;
	if (m_nextSubmitOrder == 0) m_nextSubmitOrder = 1;
	if (previous == m_latestFrames.end())
		++m_pendingRoutesByDisplayContext[route.displayContext];
	m_latestFrames[route] = frame;
}

void CUI2DFramePool::CancelFrame(TUIFrameHandle frame)
{
	std::lock_guard<std::mutex> lock(m_mutex);
	size_t index = 0;
	if (ResolveFrame(frame, index) && m_frames[index].state == EFrameState::Writing) RecycleFrame(index);
}

bool CUI2DFramePool::ConsumeLatest(uint64 displayContext, TUIFrameHandle& outHandle, SReadView& outView)
{
	// Preserve the historical API for storage tests and older render stages. The
	// screen route is preferred; if it does not exist, consume the earliest
	// submitted off-screen route for this display context.
	SFrameRoute selected{ displayContext, 0 };
	bool foundRoute = false;
	{
		std::lock_guard<std::mutex> lock(m_mutex);
		if (m_latestFrames.find(selected) != m_latestFrames.end())
		{
			foundRoute = true;
		}
		else
		{
			uint64 order = std::numeric_limits<uint64>::max();
			for (const auto& entry : m_latestFrames)
			{
				if (entry.first.displayContext != displayContext) continue;
				size_t index = 0;
				if (!ResolveFrame(entry.second, index)) continue;
				if (m_frames[index].submitOrder < order)
				{
					order = m_frames[index].submitOrder;
					selected = entry.first;
					foundRoute = true;
				}
			}
		}
	}
	if (!foundRoute)
	{
		outHandle = 0;
		outView = {};
		return false;
	}
	return ConsumeRoute(selected, outHandle, outView);
}

bool CUI2DFramePool::ConsumeLatest(uint64 displayContext,
	TUIRenderTargetHandle renderTarget, TUIFrameHandle& outHandle, SReadView& outView)
{
	return ConsumeRoute({ displayContext, renderTarget }, outHandle, outView);
}

bool CUI2DFramePool::ConsumeNext(uint64 displayContext, TUIFrameHandle& outHandle,
	SReadView& outView)
{
	SFrameRoute selected;
	bool foundRoute = false;
	uint64 selectedOrder = std::numeric_limits<uint64>::max();
	{
		std::lock_guard<std::mutex> lock(m_mutex);
		for (const auto& entry : m_latestFrames)
		{
			if (entry.first.displayContext != displayContext) continue;
			size_t index = 0;
			if (!ResolveFrame(entry.second, index)
				|| m_frames[index].state != EFrameState::Submitted) continue;
			const bool isScreen = entry.first.renderTarget == 0;
			const bool selectedIsScreen = foundRoute && selected.renderTarget == 0;
			if (!foundRoute || (selectedIsScreen && !isScreen)
				|| (selectedIsScreen == isScreen && m_frames[index].submitOrder < selectedOrder))
			{
				selected = entry.first;
				selectedOrder = m_frames[index].submitOrder;
				foundRoute = true;
			}
		}
	}
	if (!foundRoute)
	{
		outHandle = 0;
		outView = {};
		return false;
	}
	return ConsumeRoute(selected, outHandle, outView);
}

bool CUI2DFramePool::ConsumeRoute(const SFrameRoute& route,
	TUIFrameHandle& outHandle, SReadView& outView)
{
	outHandle = 0;
	outView = {};
	std::lock_guard<std::mutex> lock(m_mutex);
	const auto found = m_latestFrames.find(route);
	if (found == m_latestFrames.end()) return false;
	size_t index = 0;
	if (!ResolveFrame(found->second, index) || m_frames[index].state != EFrameState::Submitted)
	{
		RemovePendingRoute(route.displayContext);
		m_latestFrames.erase(found);
		return false;
	}
	SFrameSlot& slot = m_frames[index];
	if (slot.desc.deviceGeneration != m_deviceGeneration)
	{
		RecycleFrame(index);
		RemovePendingRoute(route.displayContext);
		m_latestFrames.erase(found);
		return false;
	}
	slot.state = EFrameState::InFlight;
	outHandle = found->second;
	PopulateReadView(slot, outView);
	RemovePendingRoute(route.displayContext);
	m_latestFrames.erase(found);
	return true;
}

void CUI2DFramePool::RemovePendingRoute(uint64 displayContext)
{
	const auto found = m_pendingRoutesByDisplayContext.find(displayContext);
	if (found == m_pendingRoutesByDisplayContext.end()) return;
	if (found->second > 1)
		--found->second;
	else
		m_pendingRoutesByDisplayContext.erase(found);
}

void CUI2DFramePool::PopulateReadView(SFrameSlot& slot, SReadView& outView) const
{
	outView.desc = slot.desc;
	outView.counts = slot.counts;
	outView.pVertices = slot.vertices.data();
	outView.pIndices = slot.indices.data();
	outView.pCommands = slot.commands.data();
	outView.pConstants = slot.constants.data();
	outView.pTextureReferences = slot.textureReferences.data();
	outView.pRenderTargetReferences = slot.renderTargetReferences.data();
}

void CUI2DFramePool::ReleaseFrame(TUIFrameHandle frame)
{
	std::lock_guard<std::mutex> lock(m_mutex);
	size_t index = 0;
	if (ResolveFrame(frame, index) && m_frames[index].state == EFrameState::InFlight) RecycleFrame(index);
}

void CUI2DFramePool::RecycleFrame(size_t index)
{
	SFrameSlot& slot = m_frames[index];
	if (slot.holdsTextureReferences)
	{
		for (const TUITextureHandle texture : slot.textureReferences)
		{
			size_t textureIndex = 0;
			if (!ResolveTexture(texture, textureIndex)) continue;
			STextureSlot& textureSlot = m_textures[textureIndex];
			if (textureSlot.frameReferences > 0) --textureSlot.frameReferences;
			const TUIRenderTargetHandle targetOwner = textureSlot.renderTargetOwner;
			if (targetOwner != 0)
			{
				size_t targetIndex = 0;
				if (ResolveRenderTarget(targetOwner, targetIndex))
					TryFinalizeRenderTarget(targetIndex, targetOwner);
			}
			else if (textureSlot.frameReferences == 0 && textureSlot.pendingDestroy)
				FinalizeTextureDestroy(textureIndex, texture);
		}
		if (slot.desc.renderTarget != 0)
		{
			size_t targetIndex = 0;
			if (ResolveRenderTarget(slot.desc.renderTarget, targetIndex))
			{
				SRenderTargetSlot& targetSlot = m_renderTargets[targetIndex];
				if (targetSlot.frameReferences > 0) --targetSlot.frameReferences;
				TryFinalizeRenderTarget(targetIndex, slot.desc.renderTarget);
			}
		}
		for (size_t reference = 0; reference < slot.renderTargetReferences.size(); ++reference)
		{
			const TUIRenderTargetHandle target = slot.renderTargetReferences[reference];
			if (target == slot.desc.renderTarget) continue;
			bool alreadyReferenced = false;
			for (size_t previous = 0; previous < reference; ++previous)
				alreadyReferenced |= slot.renderTargetReferences[previous] == target;
			if (alreadyReferenced) continue;
			size_t targetIndex = 0;
			if (!ResolveRenderTarget(target, targetIndex)) continue;
			SRenderTargetSlot& targetSlot = m_renderTargets[targetIndex];
			if (targetSlot.frameReferences > 0) --targetSlot.frameReferences;
			TryFinalizeRenderTarget(targetIndex, target);
		}
		slot.holdsTextureReferences = false;
	}
	slot.state = EFrameState::Free;
	slot.generation = NextGeneration(slot.generation);
}

uint32 CUI2DFramePool::GetDeviceGeneration() const
{
	std::lock_guard<std::mutex> lock(m_mutex);
	return m_deviceGeneration;
}

uint32 CUI2DFramePool::BytesPerPixel(EUITextureFormat format)
{
	return format == EUITextureFormat::R8 ? 1u : 4u;
}

TUITextureHandle CUI2DFramePool::CreateTexture(const SUITextureDesc& desc,
	const SUITextureUpload& initialData)
{
	if (desc.width == 0 || desc.height == 0) return 0;
	const uint64 byteCount = static_cast<uint64>(desc.width) * desc.height * BytesPerPixel(desc.format);
	if (byteCount > 512u * 1024u * 1024u) return 0;
	TUITextureHandle handle = 0;
	{
		std::lock_guard<std::mutex> lock(m_mutex);
		size_t index = 0;
		for (; index < m_textures.size() && m_textures[index].active; ++index) {}
		if (index == m_textures.size()) m_textures.emplace_back();
		STextureSlot& slot = m_textures[index];
		slot.desc = desc;
		slot.pixels.assign(static_cast<size_t>(byteCount), 0);
		slot.frameReferences = 0;
		slot.active = true;
		slot.pendingDestroy = false;
		slot.renderTargetOwner = 0;
		handle = MakeHandle(index, slot.generation);
		m_dirtyTextures.insert(handle);
	}
	if (initialData.pData != nullptr) UpdateTextureRegion(handle, initialData);
	return handle;
}

bool CUI2DFramePool::ResolveTexture(TUITextureHandle handle, size_t& outIndex) const
{
	const size_t index = HandleIndex(handle);
	if (handle == 0 || index >= m_textures.size() || !m_textures[index].active
		|| m_textures[index].generation != HandleGeneration(handle)) return false;
	outIndex = index;
	return true;
}

bool CUI2DFramePool::ResolveRenderTarget(TUIRenderTargetHandle handle, size_t& outIndex) const
{
	const size_t index = HandleIndex(handle);
	if (handle == 0 || index >= m_renderTargets.size() || !m_renderTargets[index].active
		|| m_renderTargets[index].generation != HandleGeneration(handle)) return false;
	outIndex = index;
	return true;
}

TUIRenderTargetHandle CUI2DFramePool::CreateRenderTarget(const SUIRenderTargetDesc& desc,
	TUITextureHandle& outTexture)
{
	outTexture = 0;
	if (desc.width == 0 || desc.height == 0 || desc.width > 16384 || desc.height > 16384)
		return 0;
	std::lock_guard<std::mutex> lock(m_mutex);
	size_t targetIndex = 0;
	for (; targetIndex < m_renderTargets.size() && m_renderTargets[targetIndex].active; ++targetIndex) {}
	if (targetIndex == m_renderTargets.size())
	{
		if (m_renderTargets.size() >= MaxRenderTargets) return 0;
		m_renderTargets.emplace_back();
	}
	size_t textureIndex = 0;
	for (; textureIndex < m_textures.size() && m_textures[textureIndex].active; ++textureIndex) {}
	if (textureIndex == m_textures.size()) m_textures.emplace_back();

	SRenderTargetSlot& targetSlot = m_renderTargets[targetIndex];
	const TUIRenderTargetHandle target = MakeHandle(targetIndex, targetSlot.generation);
	STextureSlot& textureSlot = m_textures[textureIndex];
	outTexture = MakeHandle(textureIndex, textureSlot.generation);
	textureSlot.desc.width = desc.width;
	textureSlot.desc.height = desc.height;
	textureSlot.desc.format = EUITextureFormat::Rgba8;
	textureSlot.desc.srgb = desc.colorSpace == EUIColorSpace::Srgb;
	textureSlot.desc.premultipliedAlpha = true;
	textureSlot.pixels.clear();
	textureSlot.frameReferences = 0;
	textureSlot.active = true;
	textureSlot.pendingDestroy = false;
	textureSlot.renderTargetOwner = target;

	targetSlot.desc = desc;
	targetSlot.texture = outTexture;
	targetSlot.frameReferences = 0;
	targetSlot.active = true;
	targetSlot.pendingDestroy = false;
	m_dirtyRenderTargets.insert(target);
	return target;
}

void CUI2DFramePool::UpdateTextureRegion(TUITextureHandle texture, const SUITextureUpload& data)
{
	std::lock_guard<std::mutex> lock(m_mutex);
	size_t index = 0;
	if (!ResolveTexture(texture, index) || m_textures[index].pendingDestroy
		|| data.pData == nullptr) return;
	STextureSlot& slot = m_textures[index];
	if (data.x > slot.desc.width || data.y > slot.desc.height
		|| data.width > slot.desc.width - data.x || data.height > slot.desc.height - data.y) return;
	const uint32 bytes = BytesPerPixel(slot.desc.format);
	const uint64 rowBytes = static_cast<uint64>(data.width) * bytes;
	const uint64 sourcePitch = data.rowPitch != 0 ? data.rowPitch : rowBytes;
	const uint64 requiredBytes = data.height == 0 ? 0
		: sourcePitch * (static_cast<uint64>(data.height) - 1) + rowBytes;
	if (sourcePitch < rowBytes || requiredBytes > data.dataSize) return;
	for (uint32 row = 0; row < data.height; ++row)
	{
		const size_t destination = (static_cast<size_t>(data.y + row) * slot.desc.width + data.x) * bytes;
		std::memcpy(slot.pixels.data() + destination,
			static_cast<const uint8*>(data.pData) + static_cast<size_t>(row * sourcePitch),
			static_cast<size_t>(data.width) * bytes);
	}
	if (m_dirtyTextures.find(texture) == m_dirtyTextures.end() && data.width != 0 && data.height != 0)
	{
		STextureSnapshot update;
		update.handle = texture;
		update.desc = slot.desc;
		update.x = data.x;
		update.y = data.y;
		update.width = data.width;
		update.height = data.height;
		update.fullUpload = false;
		update.pixels.resize(static_cast<size_t>(data.width) * data.height * bytes);
		for (uint32 row = 0; row < data.height; ++row)
		{
			const size_t source = (static_cast<size_t>(data.y + row) * slot.desc.width + data.x) * bytes;
			std::memcpy(update.pixels.data() + static_cast<size_t>(row) * data.width * bytes,
				slot.pixels.data() + source, static_cast<size_t>(data.width) * bytes);
		}
		m_textureUpdates.emplace_back(std::move(update));
	}
}

void CUI2DFramePool::DestroyTexture(TUITextureHandle texture)
{
	std::lock_guard<std::mutex> lock(m_mutex);
	size_t index = 0;
	if (!ResolveTexture(texture, index)) return;
	STextureSlot& slot = m_textures[index];
	// The sampled view of a render target is owned by the target. Destroying the
	// view independently would break target/texture lifetime atomicity.
	if (slot.renderTargetOwner != 0) return;
	if (slot.pendingDestroy) return;
	slot.pendingDestroy = true;
	if (slot.frameReferences != 0) return;
	FinalizeTextureDestroy(index, texture);
}

void CUI2DFramePool::FinalizeTextureDestroy(size_t index, TUITextureHandle texture,
	bool publishDestroy)
{
	STextureSlot& slot = m_textures[index];
	m_dirtyTextures.erase(texture);
	m_textureUpdates.erase(std::remove_if(m_textureUpdates.begin(), m_textureUpdates.end(),
		[texture](const STextureSnapshot& update) { return update.handle == texture; }),
		m_textureUpdates.end());
	if (publishDestroy) m_destroyedTextures.push_back(texture);
	slot.pixels.clear();
	slot.frameReferences = 0;
	slot.active = false;
	slot.pendingDestroy = false;
	slot.renderTargetOwner = 0;
	slot.generation = NextGeneration(slot.generation);
}

void CUI2DFramePool::DestroyRenderTarget(TUIRenderTargetHandle renderTarget)
{
	std::lock_guard<std::mutex> lock(m_mutex);
	size_t index = 0;
	if (!ResolveRenderTarget(renderTarget, index)) return;
	SRenderTargetSlot& slot = m_renderTargets[index];
	if (slot.pendingDestroy) return;
	slot.pendingDestroy = true;
	size_t textureIndex = 0;
	if (ResolveTexture(slot.texture, textureIndex)) m_textures[textureIndex].pendingDestroy = true;
	TryFinalizeRenderTarget(index, renderTarget);
}

void CUI2DFramePool::TryFinalizeRenderTarget(size_t index, TUIRenderTargetHandle handle)
{
	SRenderTargetSlot& slot = m_renderTargets[index];
	if (!slot.pendingDestroy || slot.frameReferences != 0) return;
	size_t textureIndex = 0;
	if (ResolveTexture(slot.texture, textureIndex) && m_textures[textureIndex].frameReferences != 0)
		return;
	FinalizeRenderTargetDestroy(index, handle);
}

void CUI2DFramePool::FinalizeRenderTargetDestroy(size_t index, TUIRenderTargetHandle handle)
{
	SRenderTargetSlot& slot = m_renderTargets[index];
	m_dirtyRenderTargets.erase(handle);
	m_destroyedRenderTargets.push_back(handle);
	size_t textureIndex = 0;
	if (ResolveTexture(slot.texture, textureIndex))
		FinalizeTextureDestroy(textureIndex, slot.texture, false);
	slot.texture = 0;
	slot.frameReferences = 0;
	slot.active = false;
	slot.pendingDestroy = false;
	slot.generation = NextGeneration(slot.generation);
}

void CUI2DFramePool::OnDeviceReset()
{
	std::lock_guard<std::mutex> lock(m_mutex);
	m_deviceGeneration = NextGeneration(m_deviceGeneration);
	m_latestFrames.clear();
	m_pendingRoutesByDisplayContext.clear();
	for (size_t index = 0; index < m_frames.size(); ++index)
	{
		if (m_frames[index].state != EFrameState::Free) RecycleFrame(index);
	}
	for (size_t index = 0; index < m_textures.size(); ++index)
	{
		if (m_textures[index].active && m_textures[index].renderTargetOwner == 0)
			m_dirtyTextures.insert(MakeHandle(index, m_textures[index].generation));
	}
	m_dirtyRenderTargets.clear();
	for (size_t index = 0; index < m_renderTargets.size(); ++index)
	{
		if (m_renderTargets[index].active)
			m_dirtyRenderTargets.insert(MakeHandle(index, m_renderTargets[index].generation));
	}
	m_textureUpdates.clear();
	m_destroyedTextures.clear();
	m_destroyedRenderTargets.clear();
}

void CUI2DFramePool::DiscardAllFrames()
{
	std::lock_guard<std::mutex> lock(m_mutex);
	m_latestFrames.clear();
	m_pendingRoutesByDisplayContext.clear();
	for (size_t index = 0; index < m_frames.size(); ++index)
	{
		if (m_frames[index].state != EFrameState::Free) RecycleFrame(index);
	}
}

size_t CUI2DFramePool::SubmittedCount() const
{
	std::lock_guard<std::mutex> lock(m_mutex);
	return m_latestFrames.size();
}

bool CUI2DFramePool::HasPendingFrames(uint64 displayContext) const
{
	std::lock_guard<std::mutex> lock(m_mutex);
	const auto found = m_pendingRoutesByDisplayContext.find(displayContext);
	return found != m_pendingRoutesByDisplayContext.end() && found->second != 0;
}

void CUI2DFramePool::ConsumeTextureChanges(std::vector<STextureSnapshot>& outDirty,
	std::vector<TUITextureHandle>& outDestroyed)
{
	outDirty.clear();
	outDestroyed.clear();
	std::lock_guard<std::mutex> lock(m_mutex);
	outDirty.reserve(m_dirtyTextures.size());
	for (const TUITextureHandle handle : m_dirtyTextures)
	{
		size_t index = 0;
		if (!ResolveTexture(handle, index)) continue;
		const STextureSlot& slot = m_textures[index];
		STextureSnapshot snapshot;
		snapshot.handle = handle;
		snapshot.desc = slot.desc;
		snapshot.pixels = slot.pixels;
		snapshot.width = slot.desc.width;
		snapshot.height = slot.desc.height;
		snapshot.fullUpload = true;
		outDirty.emplace_back(std::move(snapshot));
	}
	for (STextureSnapshot& update : m_textureUpdates)
		outDirty.emplace_back(std::move(update));
	m_dirtyTextures.clear();
	m_textureUpdates.clear();
	outDestroyed.swap(m_destroyedTextures);
}

void CUI2DFramePool::ConsumeRenderTargetChanges(
	std::vector<SRenderTargetSnapshot>& outCreated,
	std::vector<TUIRenderTargetHandle>& outDestroyed)
{
	outCreated.clear();
	outDestroyed.clear();
	std::lock_guard<std::mutex> lock(m_mutex);
	outCreated.reserve(m_dirtyRenderTargets.size());
	for (const TUIRenderTargetHandle handle : m_dirtyRenderTargets)
	{
		size_t index = 0;
		if (!ResolveRenderTarget(handle, index)) continue;
		const SRenderTargetSlot& slot = m_renderTargets[index];
		outCreated.push_back({ handle, slot.texture, slot.desc });
	}
	m_dirtyRenderTargets.clear();
	outDestroyed.swap(m_destroyedRenderTargets);
}
