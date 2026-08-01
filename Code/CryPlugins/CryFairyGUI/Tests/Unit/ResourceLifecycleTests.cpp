#include "Resources/AssetPath.h"
#include "Resources/AsyncLoadQueue.h"
#include "Resources/DeferredReleaseQueue.h"
#include "Resources/PackageLifetimeTracker.h"
#include "Resources/TextureCache.h"
#include "Package/PackageRegistry.h"

#include "TestHarness.h"

#include <functional>
#include <string>
#include <utility>
#include <vector>

namespace Cry::FairyGUI::Tests
{
namespace
{
class CControlledJobDispatcher final : public IJobDispatcher
{
public:
	void Dispatch(std::function<void()> work, std::function<void()> completion) override
	{
		m_jobs.push_back({ std::move(work), std::move(completion) });
	}
	void RunWork(size_t index) { m_jobs[index].work(); }
	void RunCompletion(size_t index) { m_jobs[index].completion(); }
	size_t Count() const { return m_jobs.size(); }

private:
	struct FJob
	{
		std::function<void()> work;
		std::function<void()> completion;
	};
	std::vector<FJob> m_jobs;
};

class CFakeTextureProvider final : public ITextureProvider
{
public:
	FTextureHandle RequestTexture(const FTextureRequest& request) override
	{
		lastPath = request.path;
		++requests;
		return nextHandle++;
	}
	void ReleaseTexture(FTextureHandle) override { ++releases; }
	std::string lastPath;
	uint32_t requests = 0;
	uint32_t releases = 0;
	FTextureHandle nextHandle = 100;
};
}

FGUI_TEST(AssetPathNormalizesLogicalPathsAndRejectsTraversal)
{
	std::string path;
	FGUI_REQUIRE(CAssetPath::Normalize("ui\\menus//./main.fui", path));
	FGUI_CHECK(path == "ui/menus/main.fui");
	FGUI_CHECK(!CAssetPath::Normalize("ui/../secret.fui", path));
	FGUI_CHECK(!CAssetPath::Normalize("C:/absolute.fui", path));
	FGUI_CHECK(!CAssetPath::Normalize("/absolute.fui", path));
}

FGUI_TEST(AsyncLoadQueueDeliversOnlyCurrentOwnerGeneration)
{
	CControlledJobDispatcher jobs;
	CAsyncLoadQueue queue(&jobs);
	const FResourceOwnerHandle owner = queue.RegisterOwner();
	int completionCount = 0;
	const FResourceRequestHandle request = queue.Queue(owner,
		[](std::string&) { return true; },
		[&completionCount](EResourceState state, const std::string&)
		{
			FGUI_CHECK(state == EResourceState::Ready);
			++completionCount;
		});
	FGUI_REQUIRE(request.IsValid());
	FGUI_CHECK(queue.GetState(request) == EResourceState::Queued);
	jobs.RunWork(0);
	FGUI_CHECK(queue.GetState(request) == EResourceState::Ready);
	jobs.RunCompletion(0);
	FGUI_CHECK(completionCount == 1);
	queue.ReleaseRequest(request);
	FGUI_CHECK(queue.GetState(request) == EResourceState::Unloaded);

	const FResourceRequestHandle stale = queue.Queue(owner,
		[](std::string&) { return true; },
		[&completionCount](EResourceState, const std::string&) { ++completionCount; });
	FGUI_REQUIRE(stale.IsValid());
	jobs.RunWork(1);
	queue.InvalidateOwner(owner);
	FGUI_CHECK(queue.GetState(stale) == EResourceState::Cancelled);
	jobs.RunCompletion(1);
	FGUI_CHECK(queue.GetState(stale) == EResourceState::Unloaded);
	FGUI_CHECK(completionCount == 1);
}

FGUI_TEST(AsyncLoadQueueCancellationSuppressesCallbackAndReclaimsRequest)
{
	CControlledJobDispatcher jobs;
	CAsyncLoadQueue queue(&jobs);
	const FResourceOwnerHandle owner = queue.RegisterOwner();
	int completionCount = 0;
	const FResourceRequestHandle queued = queue.Queue(owner,
		[](std::string&) { return true; },
		[&completionCount](EResourceState, const std::string&) { ++completionCount; });
	FGUI_REQUIRE(queued.IsValid());
	queue.Cancel(queued);
	FGUI_CHECK(queue.GetState(queued) == EResourceState::Cancelled);
	jobs.RunWork(0);
	jobs.RunCompletion(0);
	FGUI_CHECK(queue.GetState(queued) == EResourceState::Unloaded);
	FGUI_CHECK(completionCount == 0);

	const FResourceRequestHandle ready = queue.Queue(owner,
		[](std::string&) { return true; },
		[&completionCount](EResourceState, const std::string&) { ++completionCount; });
	FGUI_REQUIRE(ready.IsValid());
	jobs.RunWork(1);
	FGUI_CHECK(queue.GetState(ready) == EResourceState::Ready);
	queue.Cancel(ready);
	FGUI_CHECK(queue.GetState(ready) == EResourceState::Cancelled);
	jobs.RunCompletion(1);
	FGUI_CHECK(queue.GetState(ready) == EResourceState::Unloaded);
	FGUI_CHECK(completionCount == 0);
}

FGUI_TEST(AsyncLoadQueueShutdownMakesOutstandingCallbacksHarmless)
{
	CControlledJobDispatcher jobs;
	int completionCount = 0;
	{
		CAsyncLoadQueue queue(&jobs);
		const FResourceOwnerHandle owner = queue.RegisterOwner();
		FGUI_REQUIRE(queue.Queue(owner, [](std::string&) { return true; },
			[&completionCount](EResourceState, const std::string&) { ++completionCount; }).IsValid());
		FGUI_CHECK(queue.PendingCount() == 1);
	}
	jobs.RunWork(0);
	jobs.RunCompletion(0);
	FGUI_CHECK(completionCount == 0);
}

FGUI_TEST(DeferredReleaseQueueHonorsFenceValues)
{
	CDeferredReleaseQueue queue;
	int released = 0;
	queue.Enqueue(8, [&released]() { released += 8; });
	queue.Enqueue(3, [&released]() { released += 3; });
	FGUI_CHECK(queue.ReleaseCompleted(4) == 1);
	FGUI_CHECK(released == 3);
	FGUI_CHECK(queue.PendingCount() == 1);
	queue.Flush();
	FGUI_CHECK(released == 11);
	FGUI_CHECK(queue.PendingCount() == 0);
}

FGUI_TEST(PackageLifetimeRetiresOnlyAfterAllReferenceKindsRelease)
{
	CPackageLifetimeTracker tracker;
	const FPackageLifetimeHandle package = tracker.Register();
	FPackageReference instance = tracker.Acquire(package, EPackageReferenceKind::Instance);
	FPackageReference io = tracker.Acquire(package, EPackageReferenceKind::AsyncRequest);
	FPackageReference frame = tracker.Acquire(package, EPackageReferenceKind::RenderFrame);
	FGUI_CHECK(instance.valid && io.valid && frame.valid);
	FGUI_CHECK(tracker.ReferenceCount(package) == 3);
	FGUI_REQUIRE(tracker.BeginRetire(package));
	FGUI_CHECK(!tracker.CanIssueRequests(package));
	FGUI_CHECK(!tracker.Acquire(package, EPackageReferenceKind::Instance).valid);
	FGUI_CHECK(!tracker.CompleteRetire(package));
	tracker.Release(instance);
	tracker.Release(io);
	tracker.Release(frame);
	FGUI_CHECK(tracker.ReferenceCount(package) == 0);
	FGUI_CHECK(tracker.CompleteRetire(package));
	FGUI_CHECK(tracker.GetState(package) == EResourceState::Unloaded);
}

FGUI_TEST(PackageRegistryRetainsMetadataForExistingInstancesAfterUnload)
{
	CPackageRegistry registry;
	Format::FPackageData data;
	data.header.id = "PKG00001";
	data.header.name = "Lifecycle";
	const SFairyGuiPackageHandle handle = registry.Add("ui/lifecycle.fui", std::move(data));
	FGUI_REQUIRE(handle.IsValid());
	std::shared_ptr<CUIPackage> instanceReference = registry.Acquire(handle);
	FGUI_REQUIRE(instanceReference != nullptr);
	std::weak_ptr<CUIPackage> lifetime = instanceReference;
	FGUI_REQUIRE(registry.Remove(handle));
	FGUI_CHECK(registry.Resolve(handle) == nullptr);
	FGUI_CHECK(instanceReference->Name() == "Lifecycle");
	FGUI_CHECK(!lifetime.expired());
	instanceReference.reset();
	FGUI_CHECK(lifetime.expired());
}

FGUI_TEST(TextureCacheDeduplicatesPathsAndInvalidatesReleasedHandles)
{
	CFakeTextureProvider provider;
	CTextureCache cache(&provider);
	FTextureHandle firstTexture = 0;
	FTextureResourceHandle first = cache.Acquire("ui\\atlas.png", true, firstTexture);
	FTextureHandle secondTexture = 0;
	FTextureResourceHandle second = cache.Acquire("ui/atlas.png", true, secondTexture);
	FGUI_REQUIRE(first.IsValid() && second.IsValid());
	FGUI_CHECK(firstTexture == secondTexture);
	FGUI_CHECK(provider.requests == 1);
	FGUI_CHECK(provider.lastPath == "ui/atlas.png");
	cache.Release(first);
	FGUI_CHECK(provider.releases == 0);
	FGUI_CHECK(cache.Resolve(second) == secondTexture);
	const FTextureResourceHandle stale = second;
	cache.Release(second);
	FGUI_CHECK(provider.releases == 1);
	FGUI_CHECK(cache.Resolve(stale) == 0);
	FGUI_CHECK(cache.EntryCount() == 0);
}
}
