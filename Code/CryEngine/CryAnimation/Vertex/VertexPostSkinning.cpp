#include "stdafx.h"
#include "VertexPostSkinning.h"
#include "VertexCommand.h"
#include "VertexCommandBuffer.h"
#include <atomic>
#include <unordered_map>
#ifdef CRY_TESTING
#include <CrySystem/Testing/CryTest.h>
#endif

extern "C" DLL_EXPORT uint32 CryGetVertexPostSkinningVersion()
{
	return IVertexPostSkinningBinding::InterfaceVersion;
}

namespace VertexPostSkinning
{
namespace
{
class Binding;

struct Registry
{
	CryCriticalSection lock;
	std::unordered_map<uint64, VertexPostSkinningBindingPtr> bindings;
	uint64 nextId = 1;
};

Registry& GetRegistry()
{
	static Registry registry;
	return registry;
}

// The queued command contains a handle and a copied frame, never a project
// pointer. A disconnected/destroyed attachment cannot be found by an old job.
class Binding final : public IVertexPostSkinningBinding
{
public:
	Binding(uint64 id, IVertexPostSkinningModifier& modifier, uint32 phase)
		: m_id(id), m_phase(phase), m_modifier(&modifier) {}

	uint32 GetPhase() const { return m_phase; }

	void AddRef() override { ++m_refs; }
	void Release() override
	{
		if (--m_refs == 0)
			delete this;
	}

	bool SetFrameData(const void* data, uint32 size) override
	{
		if (size > MaxFrameBytes || (size && !data))
			return false;
		CryAutoLock<CryCriticalSection> guard(m_lock);
		if (!m_modifier)
			return false;
		if (size)
			memcpy(m_frame, data, size);
		m_frameSize = size;
		m_ready = true;
		return true;
	}

	bool IsConnected() const override
	{
		return m_connected.load();
	}

	void Disconnect() override
	{
		// Keep the binding alive even if the registry held its last reference.
		VertexPostSkinningBindingPtr keepAlive(this);
		m_connected.store(false);
		auto& registry = GetRegistry();
		{
			CryAutoLock<CryCriticalSection> guard(registry.lock);
			registry.bindings.erase(m_id);
		}
		// A worker which already obtained a reference either completes before
		// this call returns, or observes the cleared modifier.
		CryAutoLock<CryCriticalSection> guard(m_lock);
		m_modifier = nullptr;
		m_ready = false;
	}

	uint64 Capture(uint8* frame, uint32& size) const
	{
		CryAutoLock<CryCriticalSection> guard(m_lock);
		if (!m_modifier || !m_ready)
			return 0;
		size = m_frameSize;
		memcpy(frame, m_frame, size);
		return m_id;
	}

	void Execute(CVertexData& data, const void* frame, uint32 size, uint32 skinningFrameId)
	{
		CryAutoLock<CryCriticalSection> guard(m_lock);
		if (!m_modifier)
			return;
		SVertexPostSkinningMesh mesh;
		mesh.positions = data.GetPositions();
		mesh.previousPositions = data.GetPreviousPositions();
		mesh.texCoords = data.GetCoords();
		mesh.indices = data.GetIndices();
		mesh.vertexCount = data.GetVertexCount();
		mesh.indexCount = data.GetIndexCount();
		mesh.skinningFrameId = skinningFrameId;
		if (!mesh.positions || !mesh.indices || !mesh.vertexCount || !m_modifier->Modify(mesh, frame, size))
			return;
		// The source velocity was computed before this modifier. Derive the
		// final velocity from the same previous vertex stream as skinning.
		auto velocities = data.GetVelocities();
		if (velocities)
		{
			for (uint32 i = 0; i < mesh.vertexCount; ++i)
				velocities[i] = mesh.previousPositions ? mesh.previousPositions[i] - mesh.positions[i] : Vec3(ZERO);
		}
	}

private:
	std::atomic<int> m_refs{0};
	std::atomic<bool> m_connected{true};
	const uint64 m_id;
	const uint32 m_phase;
	mutable CryCriticalSection m_lock;
	IVertexPostSkinningModifier* m_modifier = nullptr;
	uint8 m_frame[MaxFrameBytes]{};
	uint32 m_frameSize = 0;
	bool m_ready = false;
};

VertexPostSkinningBindingPtr Find(uint64 id)
{
	auto& registry = GetRegistry();
	CryAutoLock<CryCriticalSection> guard(registry.lock);
	auto it = registry.bindings.find(id);
	return it == registry.bindings.end() ? VertexPostSkinningBindingPtr() : it->second;
}

struct Command : VertexCommand
{
	uint64 bindingId = 0;
	uint32 frameSize = 0;
	uint32 skinningFrameId = 0;
	uint8 frame[IVertexPostSkinningBinding::MaxFrameBytes]{};

	Command() : VertexCommand(&Execute) {}

	static void Execute(VertexCommand& command, CVertexData& data)
	{
		const auto& postSkin = static_cast<const Command&>(command);
		if (!postSkin.bindingId)
			return;
		auto binding = Find(postSkin.bindingId);
		if (binding)
			static_cast<Binding*>(binding.get())->Execute(data, postSkin.frame, postSkin.frameSize, postSkin.skinningFrameId);
	}
};

static_assert(sizeof(Command) < 256, "Vertex command length must fit in uint8");
}

VertexPostSkinningBindingPtr Bind(IVertexPostSkinningModifier& modifier, uint32 phase)
{
	auto& registry = GetRegistry();
	CryAutoLock<CryCriticalSection> guard(registry.lock);
	const uint64 id = registry.nextId++;
	VertexPostSkinningBindingPtr binding(new Binding(id, modifier, phase));
	registry.bindings.emplace(id, binding);
	return binding;
}

uint32 GetPhase(const IVertexPostSkinningBinding& binding)
{
	return static_cast<const Binding&>(binding).GetPhase();
}

void Append(IVertexPostSkinningBinding& binding, CVertexCommandBuffer& buffer, uint32 skinningFrameId)
{
	// Allocation counting deliberately returns nullptr. Capture only during
	// construction of the actual command buffer, using its own frame storage.
	if (auto* command = buffer.AddCommand<Command>())
	{
		command->skinningFrameId = skinningFrameId;
		command->bindingId = static_cast<Binding&>(binding).Capture(command->frame, command->frameSize);
	}
}
}

#ifdef CRY_TESTING
CRY_TEST_SUITE(VertexPostSkinningTests)
{
	struct OffsetModifier final : IVertexPostSkinningModifier
	{
		uint32 calls = 0;
		uint32 frameId = 0;
		bool Modify(SVertexPostSkinningMesh mesh, const void* frameData, uint32 size) noexcept override
		{
			if (size != sizeof(float)) return false;
			float offset;
			memcpy(&offset, frameData, sizeof(offset));
			++calls;
			frameId = mesh.skinningFrameId;
			for (uint32 i = 0; i < mesh.vertexCount; ++i)
				mesh.positions[i].x += offset;
			return true;
		}
	};

	struct TestBinding
	{
		explicit TestBinding(IVertexPostSkinningModifier& modifier, uint32 phase = 0) : binding(VertexPostSkinning::Bind(modifier, phase)) {}
		~TestBinding() { binding->Disconnect(); }
		VertexPostSkinningBindingPtr binding;
	};

	struct QueuedCommand
	{
		explicit QueuedCommand(IVertexPostSkinningBinding& binding) : allocator(storage, sizeof(storage))
		{
			buffer.Initialize(allocator);
			VertexPostSkinning::Append(binding, buffer, 42);
		}
		alignas(16) uint8 storage[256];
		CVertexCommandBufferAllocatorStatic allocator;
		CVertexCommandBuffer buffer;
	};

	CRY_TEST(PostSkinningFrameSnapshotAndDisconnect)
	{
		OffsetModifier a, b;
		TestBinding first(a, 1), second(b, 2);
		CRY_TEST_CHECK_EQUAL(VertexPostSkinning::GetPhase(*first.binding), 1u);
		CRY_TEST_CHECK_EQUAL(VertexPostSkinning::GetPhase(*second.binding), 2u);
		float offset = .1f;
		CRY_TEST_ASSERT(first.binding->SetFrameData(&offset, sizeof(offset)));
		QueuedCommand pending(*first.binding);
		offset = .2f;
		CRY_TEST_ASSERT(first.binding->SetFrameData(&offset, sizeof(offset)));
		CRY_TEST_ASSERT(!first.binding->SetFrameData(nullptr, sizeof(offset)));
		CRY_TEST_ASSERT(!first.binding->SetFrameData(&offset, IVertexPostSkinningBinding::MaxFrameBytes + 1));
		QueuedCommand updated(*first.binding);

		Vec3 position(ZERO), previous(1.f, 0.f, 0.f), velocity(ZERO);
		vtx_idx indices[3] = {0, 0, 0};
		CVertexData data;
		data.pPositions = strided_pointer<Vec3>(&position);
		data.pPreviousPositions = strided_pointer<const Vec3>(&previous);
		data.pVelocities = strided_pointer<Vec3>(&velocity);
		data.pIndices = indices;
		data.m_vertexCount = 1;
		data.m_indexCount = 3;
		pending.buffer.Process(data);
		CRY_TEST_CHECK_CLOSE(position.x, .1f, 1.e-6f);
		CRY_TEST_CHECK_CLOSE(velocity.x, .9f, 1.e-6f);
		CRY_TEST_CHECK_EQUAL(a.calls, 1u);
		CRY_TEST_CHECK_EQUAL(a.frameId, 42u);
		CRY_TEST_CHECK_EQUAL(b.calls, 0u);

		updated.buffer.Process(data);
		CRY_TEST_CHECK_CLOSE(position.x, .3f, 1.e-6f);
		CRY_TEST_CHECK_CLOSE(velocity.x, .7f, 1.e-6f);
		QueuedCommand retired(*first.binding);
		first.binding->Disconnect();
		CRY_TEST_ASSERT(!first.binding->IsConnected());
		CRY_TEST_ASSERT(!first.binding->SetFrameData(&offset, sizeof(offset)));
		TestBinding replacement(a);
		CRY_TEST_ASSERT(replacement.binding->SetFrameData(&offset, sizeof(offset)));
		retired.buffer.Process(data);
		CRY_TEST_CHECK_CLOSE(position.x, .3f, 1.e-6f);
		CRY_TEST_CHECK_EQUAL(a.calls, 2u);

		offset = -.15f;
		CRY_TEST_ASSERT(second.binding->SetFrameData(&offset, sizeof(offset)));
		QueuedCommand independent(*second.binding);
		independent.buffer.Process(data);
		CRY_TEST_CHECK_CLOSE(position.x, .15f, 1.e-6f);
		CRY_TEST_CHECK_CLOSE(velocity.x, .85f, 1.e-6f);
		CRY_TEST_CHECK_EQUAL(b.calls, 1u);
	}
}
#endif
