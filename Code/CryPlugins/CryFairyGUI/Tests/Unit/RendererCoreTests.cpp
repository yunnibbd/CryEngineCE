#include "UI2DFramePool.h"

#include "TestHarness.h"

#include <array>
#include <cstdint>
#include <cstring>

namespace Cry::FairyGUI::Tests
{
namespace
{
SUIFrameCounts TriangleCounts()
{
	SUIFrameCounts counts;
	counts.vertexCount = 3;
	counts.indexCount = 3;
	counts.commandCount = 1;
	counts.textureReferenceCount = 1;
	return counts;
}

bool WriteTriangle(CUI2DFramePool& pool, uint64 frameId, uint64 displayContext,
	TUIFrameHandle& outHandle, TUITextureHandle texture = 42,
	TUIRenderTargetHandle renderTarget = 0)
{
	SUIFrameDesc desc;
	desc.frameId = frameId;
	desc.displayContext = displayContext;
	desc.viewportWidth = 1280;
	desc.viewportHeight = 720;
	desc.safeArea = { 11.0f, 22.0f, 33.0f, 44.0f };
	desc.colorSpace = EUIColorSpace::Hdr10;
	desc.renderTarget = renderTarget;
	SUIFrameWriteView view;
	if (!pool.AcquireFrame(desc, TriangleCounts(), outHandle, view)) return false;
	view.pVertices[0].position = Vec2(0.0f, 0.0f);
	view.pVertices[1].position = Vec2(10.0f, 0.0f);
	view.pVertices[2].position = Vec2(0.0f, 10.0f);
	view.pIndices[0] = 0;
	view.pIndices[1] = 1;
	view.pIndices[2] = 2;
	view.pCommands[0].indexCount = 3;
	view.pTextureReferences[0] = texture;
	return true;
}

FGUI_TEST(UIFramePoolIsStrictlyTripleBuffered)
{
	CUI2DFramePool pool;
	TUIFrameHandle frames[4] = {};
	FGUI_REQUIRE(WriteTriangle(pool, 1, 0, frames[0]));
	FGUI_REQUIRE(WriteTriangle(pool, 2, 0, frames[1]));
	FGUI_REQUIRE(WriteTriangle(pool, 3, 0, frames[2]));
	FGUI_CHECK(!WriteTriangle(pool, 4, 0, frames[3]));
	pool.CancelFrame(frames[1]);
	FGUI_REQUIRE(WriteTriangle(pool, 5, 0, frames[3]));
	pool.CancelFrame(frames[0]);
	pool.CancelFrame(frames[2]);
	pool.CancelFrame(frames[3]);
}
}

FGUI_TEST(PlatformAlignedAllocationRoundTripsAcrossReallocation)
{
	constexpr size_t alignment = 64;
	constexpr size_t initialSize = 31;
	void* memory = CryModuleMemalign(initialSize, alignment);
	FGUI_REQUIRE(memory != nullptr);
	FGUI_CHECK(reinterpret_cast<uintptr_t>(memory) % alignment == 0);
	std::memset(memory, 0x5a, initialSize);

	memory = CryModuleReallocAlign(memory, 128, alignment);
	FGUI_REQUIRE(memory != nullptr);
	FGUI_CHECK(reinterpret_cast<uintptr_t>(memory) % alignment == 0);
	const uint8_t* bytes = static_cast<const uint8_t*>(memory);
	for (size_t i = 0; i < initialSize; ++i)
	{
		FGUI_CHECK(bytes[i] == 0x5a);
	}
	CryModuleMemalignFree(memory);
}

FGUI_TEST(UIFramePoolRoundTripsImmutableFrame)
{
	CUI2DFramePool pool;
	TUIFrameHandle frame = 0;
	FGUI_CHECK(!pool.HasPendingFrames(3));
	FGUI_REQUIRE(WriteTriangle(pool, 7, 3, frame));
	pool.SubmitFrame(frame);
	FGUI_CHECK(pool.SubmittedCount() == 1);
	FGUI_CHECK(pool.HasPendingFrames(3));
	FGUI_CHECK(!pool.HasPendingFrames(4));

	TUIFrameHandle consumed = 0;
	CUI2DFramePool::SReadView view;
	FGUI_REQUIRE(pool.ConsumeLatest(3, consumed, view));
	FGUI_CHECK(!pool.HasPendingFrames(3));
	FGUI_CHECK(consumed == frame);
	FGUI_CHECK(view.desc.frameId == 7);
	FGUI_CHECK(view.desc.safeArea.left == 11.0f);
	FGUI_CHECK(view.desc.safeArea.bottom == 44.0f);
	FGUI_CHECK(view.desc.colorSpace == EUIColorSpace::Hdr10);
	FGUI_CHECK(view.counts.vertexCount == 3);
	FGUI_CHECK(view.pIndices[2] == 2);
	FGUI_CHECK(view.pCommands[0].indexCount == 3);
	FGUI_CHECK(view.pTextureReferences[0] == 42);
	pool.ReleaseFrame(consumed);
	FGUI_CHECK(!pool.ConsumeLatest(3, consumed, view));
}

FGUI_TEST(UIFramePoolRoundTripsPerCommandConstantsWithoutAliasing)
{
	CUI2DFramePool pool;
	SUIFrameDesc desc;
	desc.frameId = 8;
	desc.displayContext = 4;
	desc.viewportWidth = 320;
	desc.viewportHeight = 200;
	SUIFrameCounts counts = TriangleCounts();
	counts.textureReferenceCount = 0;
	counts.constantsSize = sizeof(SUICommandConstants);
	TUIFrameHandle frame = 0;
	SUIFrameWriteView write;
	FGUI_REQUIRE(pool.AcquireFrame(desc, counts, frame, write));
	write.pIndices[0] = 0;
	write.pIndices[1] = 1;
	write.pIndices[2] = 2;
	write.pCommands[0].indexCount = 3;
	write.pCommands[0].constantsOffset = 0;
	SUICommandConstants expected;
	expected.softClipRectangle = Vec4(1.0f, 2.0f, 101.0f, 52.0f);
	expected.softClipSoftness = Vec4(3.0f, 4.0f, 5.0f, 6.0f);
	std::memcpy(write.pConstants, &expected, sizeof(expected));
	pool.SubmitFrame(frame);

	TUIFrameHandle consumed = 0;
	CUI2DFramePool::SReadView read;
	FGUI_REQUIRE(pool.ConsumeLatest(4, consumed, read));
	FGUI_CHECK(read.counts.constantsSize == sizeof(SUICommandConstants));
	SUICommandConstants actual;
	std::memcpy(&actual, read.pConstants + read.pCommands[0].constantsOffset, sizeof(actual));
	FGUI_CHECK(actual.softClipRectangle.x == 1.0f);
	FGUI_CHECK(actual.softClipRectangle.w == 52.0f);
	FGUI_CHECK(actual.softClipSoftness.x == 3.0f);
	FGUI_CHECK(actual.softClipSoftness.w == 6.0f);
	pool.ReleaseFrame(consumed);
}

FGUI_TEST(UIFramePoolKeepsLatestFramePerDisplayContext)
{
	CUI2DFramePool pool;
	TUIFrameHandle first = 0;
	TUIFrameHandle second = 0;
	FGUI_REQUIRE(WriteTriangle(pool, 1, 9, first));
	pool.SubmitFrame(first);
	FGUI_REQUIRE(WriteTriangle(pool, 2, 9, second));
	pool.SubmitFrame(second);
	FGUI_CHECK(pool.SubmittedCount() == 1);

	TUIFrameHandle consumed = 0;
	CUI2DFramePool::SReadView view;
	FGUI_REQUIRE(pool.ConsumeLatest(9, consumed, view));
	FGUI_CHECK(view.desc.frameId == 2);
	pool.ReleaseFrame(consumed);
}

FGUI_TEST(UIFramePoolKeepsIndependentRenderRoutesAndConsumesScreenLast)
{
	CUI2DFramePool pool;
	SUIRenderTargetDesc targetDesc;
	targetDesc.width = 64;
	targetDesc.height = 64;
	TUITextureHandle firstTexture = 0;
	TUITextureHandle secondTexture = 0;
	const TUIRenderTargetHandle firstTarget = pool.CreateRenderTarget(targetDesc, firstTexture);
	const TUIRenderTargetHandle secondTarget = pool.CreateRenderTarget(targetDesc, secondTexture);
	FGUI_REQUIRE(firstTarget != 0 && secondTarget != 0);

	TUIFrameHandle screen = 0;
	TUIFrameHandle first = 0;
	TUIFrameHandle second = 0;
	TUIFrameHandle firstReplacement = 0;
	FGUI_REQUIRE(WriteTriangle(pool, 1, 12, screen));
	pool.SubmitFrame(screen);
	FGUI_REQUIRE(WriteTriangle(pool, 2, 12, first, firstTexture, firstTarget));
	pool.SubmitFrame(first);
	FGUI_REQUIRE(WriteTriangle(pool, 3, 12, second, secondTexture, secondTarget));
	pool.SubmitFrame(second);
	FGUI_REQUIRE(WriteTriangle(pool, 4, 12, firstReplacement, firstTexture, firstTarget));
	pool.SubmitFrame(firstReplacement);
	FGUI_CHECK(pool.SubmittedCount() == 3);
	FGUI_CHECK(pool.HasPendingFrames(12));

	TUIFrameHandle consumed = 0;
	CUI2DFramePool::SReadView view;
	FGUI_REQUIRE(pool.ConsumeNext(12, consumed, view));
	FGUI_CHECK(view.desc.renderTarget == secondTarget);
	FGUI_CHECK(view.desc.frameId == 3);
	pool.ReleaseFrame(consumed);
	FGUI_CHECK(pool.HasPendingFrames(12));
	FGUI_REQUIRE(pool.ConsumeNext(12, consumed, view));
	FGUI_CHECK(view.desc.renderTarget == firstTarget);
	FGUI_CHECK(view.desc.frameId == 4);
	pool.ReleaseFrame(consumed);
	FGUI_REQUIRE(pool.ConsumeNext(12, consumed, view));
	FGUI_CHECK(view.desc.renderTarget == 0);
	FGUI_CHECK(view.desc.frameId == 1);
	pool.ReleaseFrame(consumed);
	FGUI_CHECK(!pool.HasPendingFrames(12));
	FGUI_CHECK(!pool.ConsumeNext(12, consumed, view));
}

FGUI_TEST(UIFramePoolRejectsFramesAcrossDeviceReset)
{
	CUI2DFramePool pool;
	TUIFrameHandle frame = 0;
	FGUI_REQUIRE(WriteTriangle(pool, 11, 0, frame));
	pool.SubmitFrame(frame);
	const uint32 generation = pool.GetDeviceGeneration();
	pool.OnDeviceReset();
	FGUI_CHECK(pool.GetDeviceGeneration() != generation);
	FGUI_CHECK(!pool.HasPendingFrames(0));

	TUIFrameHandle consumed = 0;
	CUI2DFramePool::SReadView view;
	FGUI_CHECK(!pool.ConsumeLatest(0, consumed, view));
	pool.CancelFrame(frame);
}

FGUI_TEST(UIFramePoolTextureHandlesAreGenerationSafe)
{
	CUI2DFramePool pool;
	const std::array<uint8, 16> pixels = {
		255, 0, 0, 255, 0, 255, 0, 255,
		0, 0, 255, 255, 255, 255, 255, 255
	};
	SUITextureDesc desc;
	desc.width = 2;
	desc.height = 2;
	SUITextureUpload upload;
	upload.pData = pixels.data();
	upload.dataSize = static_cast<uint32>(pixels.size());
	upload.rowPitch = 8;
	upload.width = 2;
	upload.height = 2;
	const TUITextureHandle first = pool.CreateTexture(desc, upload);
	FGUI_REQUIRE(first != 0);
	pool.DestroyTexture(first);
	const TUITextureHandle second = pool.CreateTexture(desc, upload);
	FGUI_REQUIRE(second != 0);
	FGUI_CHECK(first != second);
	pool.UpdateTextureRegion(first, upload);
	pool.DestroyTexture(second);
}

FGUI_TEST(UIFramePoolPublishesIncrementalTextureRegionsAndFullResetSnapshots)
{
	CUI2DFramePool pool;
	std::array<uint8, 64> pixels = {};
	SUITextureDesc desc;
	desc.width = 4;
	desc.height = 4;
	SUITextureUpload initial;
	initial.pData = pixels.data();
	initial.dataSize = static_cast<uint32>(pixels.size());
	initial.rowPitch = 16;
	initial.width = 4;
	initial.height = 4;
	const TUITextureHandle texture = pool.CreateTexture(desc, initial);
	FGUI_REQUIRE(texture != 0);
	std::vector<CUI2DFramePool::STextureSnapshot> dirty;
	std::vector<TUITextureHandle> destroyed;
	pool.ConsumeTextureChanges(dirty, destroyed);
	FGUI_REQUIRE(dirty.size() == 1);
	FGUI_CHECK(dirty[0].fullUpload);
	FGUI_CHECK(dirty[0].pixels.size() == 64);

	const std::array<uint8, 8> region = { 1, 2, 3, 4, 5, 6, 7, 8 };
	SUITextureUpload update;
	update.pData = region.data();
	update.dataSize = static_cast<uint32>(region.size());
	update.rowPitch = 4;
	update.x = 1;
	update.y = 1;
	update.width = 1;
	update.height = 2;
	pool.UpdateTextureRegion(texture, update);
	pool.ConsumeTextureChanges(dirty, destroyed);
	FGUI_REQUIRE(dirty.size() == 1);
	FGUI_CHECK(!dirty[0].fullUpload);
	FGUI_CHECK(dirty[0].x == 1 && dirty[0].y == 1);
	FGUI_CHECK(dirty[0].width == 1 && dirty[0].height == 2);
	FGUI_CHECK(dirty[0].pixels.size() == 8);
	FGUI_CHECK(dirty[0].pixels[0] == 1 && dirty[0].pixels[4] == 5);

	pool.OnDeviceReset();
	pool.ConsumeTextureChanges(dirty, destroyed);
	FGUI_REQUIRE(dirty.size() == 1);
	FGUI_CHECK(dirty[0].fullUpload);
	FGUI_CHECK(dirty[0].pixels.size() == 64);
}

FGUI_TEST(UIFramePoolDefersTextureDestructionUntilReferencingFrameIsReleased)
{
	CUI2DFramePool pool;
	const std::array<uint8, 4> pixel = { 1, 2, 3, 4 };
	SUITextureDesc desc;
	desc.width = 1;
	desc.height = 1;
	SUITextureUpload upload;
	upload.pData = pixel.data();
	upload.dataSize = static_cast<uint32>(pixel.size());
	upload.rowPitch = 4;
	upload.width = 1;
	upload.height = 1;
	const TUITextureHandle texture = pool.CreateTexture(desc, upload);
	FGUI_REQUIRE(texture != 0);
	std::vector<CUI2DFramePool::STextureSnapshot> dirty;
	std::vector<TUITextureHandle> destroyed;
	pool.ConsumeTextureChanges(dirty, destroyed);

	TUIFrameHandle frame = 0;
	FGUI_REQUIRE(WriteTriangle(pool, 1, 0, frame, texture));
	pool.SubmitFrame(frame);
	pool.DestroyTexture(texture);
	pool.ConsumeTextureChanges(dirty, destroyed);
	FGUI_CHECK(destroyed.empty());

	TUIFrameHandle consumed = 0;
	CUI2DFramePool::SReadView view;
	FGUI_REQUIRE(pool.ConsumeLatest(0, consumed, view));
	FGUI_CHECK(view.pTextureReferences[0] == texture);
	pool.ReleaseFrame(consumed);
	pool.ConsumeTextureChanges(dirty, destroyed);
	FGUI_REQUIRE(destroyed.size() == 1);
	FGUI_CHECK(destroyed[0] == texture);
	const TUITextureHandle replacement = pool.CreateTexture(desc, upload);
	FGUI_CHECK(replacement != 0 && replacement != texture);
}

FGUI_TEST(UIFramePoolRenderTargetsPublishSampleViewsAndRetireAfterFrameRelease)
{
	CUI2DFramePool pool;
	SUIRenderTargetDesc desc;
	desc.width = 512;
	desc.height = 256;
	desc.colorSpace = EUIColorSpace::Hdr10;
	TUITextureHandle texture = 0;
	const TUIRenderTargetHandle target = pool.CreateRenderTarget(desc, texture);
	FGUI_REQUIRE(target != 0);
	FGUI_REQUIRE(texture != 0);
	std::vector<CUI2DFramePool::SRenderTargetSnapshot> created;
	std::vector<TUIRenderTargetHandle> destroyed;
	pool.ConsumeRenderTargetChanges(created, destroyed);
	FGUI_REQUIRE(created.size() == 1);
	FGUI_CHECK(created[0].handle == target);
	FGUI_CHECK(created[0].texture == texture);
	FGUI_CHECK(created[0].desc.width == 512);
	FGUI_CHECK(created[0].desc.colorSpace == EUIColorSpace::Hdr10);

	TUIFrameHandle frame = 0;
	FGUI_REQUIRE(WriteTriangle(pool, 1, 0, frame, texture, target));
	pool.SubmitFrame(frame);
	pool.DestroyTexture(texture); // A target's sampled view cannot be destroyed independently.
	pool.DestroyRenderTarget(target);
	pool.ConsumeRenderTargetChanges(created, destroyed);
	FGUI_CHECK(destroyed.empty());

	TUIFrameHandle consumed = 0;
	CUI2DFramePool::SReadView view;
	FGUI_REQUIRE(pool.ConsumeLatest(0, consumed, view));
	FGUI_CHECK(view.desc.renderTarget == target);
	pool.ReleaseFrame(consumed);
	pool.ConsumeRenderTargetChanges(created, destroyed);
	FGUI_REQUIRE(destroyed.size() == 1);
	FGUI_CHECK(destroyed[0] == target);

	TUITextureHandle replacementTexture = 0;
	const TUIRenderTargetHandle replacement = pool.CreateRenderTarget(desc, replacementTexture);
	FGUI_CHECK(replacement != 0 && replacement != target);
	FGUI_CHECK(replacementTexture != 0 && replacementTexture != texture);
}

FGUI_TEST(UIFramePoolRepublishesRenderTargetsAfterDeviceReset)
{
	CUI2DFramePool pool;
	SUIRenderTargetDesc desc;
	desc.width = 64;
	desc.height = 64;
	TUITextureHandle texture = 0;
	const TUIRenderTargetHandle target = pool.CreateRenderTarget(desc, texture);
	FGUI_REQUIRE(target != 0 && texture != 0);
	std::vector<CUI2DFramePool::SRenderTargetSnapshot> created;
	std::vector<TUIRenderTargetHandle> destroyed;
	pool.ConsumeRenderTargetChanges(created, destroyed);
	FGUI_REQUIRE(created.size() == 1);
	pool.OnDeviceReset();
	pool.ConsumeRenderTargetChanges(created, destroyed);
	FGUI_REQUIRE(created.size() == 1);
	FGUI_CHECK(created[0].handle == target);
	FGUI_CHECK(created[0].texture == texture);
}

FGUI_TEST(UIFramePoolHonorsExplicitRenderTargetReferenceTable)
{
	CUI2DFramePool pool;
	SUIRenderTargetDesc targetDesc;
	targetDesc.width = 32;
	targetDesc.height = 32;
	TUITextureHandle texture = 0;
	const TUIRenderTargetHandle target = pool.CreateRenderTarget(targetDesc, texture);
	FGUI_REQUIRE(target != 0 && texture != 0);
	std::vector<CUI2DFramePool::SRenderTargetSnapshot> created;
	std::vector<TUIRenderTargetHandle> destroyed;
	pool.ConsumeRenderTargetChanges(created, destroyed);

	SUIFrameDesc frameDesc;
	frameDesc.displayContext = 4;
	frameDesc.viewportWidth = 32;
	frameDesc.viewportHeight = 32;
	SUIFrameCounts counts = TriangleCounts();
	counts.textureReferenceCount = 0;
	counts.renderTargetReferenceCount = 1;
	TUIFrameHandle frame = 0;
	SUIFrameWriteView write;
	FGUI_REQUIRE(pool.AcquireFrame(frameDesc, counts, frame, write));
	write.pIndices[0] = 0;
	write.pIndices[1] = 1;
	write.pIndices[2] = 2;
	write.pCommands[0].indexCount = 3;
	write.pRenderTargetReferences[0] = target;
	pool.SubmitFrame(frame);
	pool.DestroyRenderTarget(target);
	pool.ConsumeRenderTargetChanges(created, destroyed);
	FGUI_CHECK(destroyed.empty());

	TUIFrameHandle consumed = 0;
	CUI2DFramePool::SReadView read;
	FGUI_REQUIRE(pool.ConsumeLatest(4, consumed, read));
	FGUI_CHECK(read.pRenderTargetReferences[0] == target);
	pool.ReleaseFrame(consumed);
	pool.ConsumeRenderTargetChanges(created, destroyed);
	FGUI_REQUIRE(destroyed.size() == 1);
	FGUI_CHECK(destroyed[0] == target);
}

FGUI_TEST(UIFramePoolDiscardAllFramesReleasesPendingResources)
{
	CUI2DFramePool pool;
	const std::array<uint8, 4> pixel = { 255, 255, 255, 255 };
	SUITextureDesc desc;
	desc.width = 1;
	desc.height = 1;
	SUITextureUpload upload;
	upload.pData = pixel.data();
	upload.dataSize = static_cast<uint32>(pixel.size());
	upload.rowPitch = 4;
	upload.width = 1;
	upload.height = 1;
	const TUITextureHandle texture = pool.CreateTexture(desc, upload);
	FGUI_REQUIRE(texture != 0);
	std::vector<CUI2DFramePool::STextureSnapshot> dirty;
	std::vector<TUITextureHandle> destroyed;
	pool.ConsumeTextureChanges(dirty, destroyed);
	TUIFrameHandle frame = 0;
	FGUI_REQUIRE(WriteTriangle(pool, 1, 7, frame, texture));
	pool.SubmitFrame(frame);
	pool.DestroyTexture(texture);
	pool.DiscardAllFrames();
	FGUI_CHECK(pool.SubmittedCount() == 0);
	pool.ConsumeTextureChanges(dirty, destroyed);
	FGUI_REQUIRE(destroyed.size() == 1);
	FGUI_CHECK(destroyed[0] == texture);
}
}
