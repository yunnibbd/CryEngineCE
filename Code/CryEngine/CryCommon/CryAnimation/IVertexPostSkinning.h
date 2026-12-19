// Runtime deformation of an individual skin attachment after software skinning.
#pragma once

#include <CryCore/Project/ProjectDefines.h>
#include <CryCore/smartptr.h>
#include <CryCore/stridedptr.h>
#include <CryMath/Cry_Math.h>

struct SVertexPostSkinningMesh
{
	strided_pointer<Vec3> positions;                  // Mesh-local, writable for this call only.
	strided_pointer<const Vec3> previousPositions;   // Optional previous final positions.
	strided_pointer<const Vec2> texCoords;
	const vtx_idx* indices = nullptr;
	uint32 vertexCount = 0;
	uint32 indexCount = 0;
	uint32 skinningFrameId = 0;                      // Renderer skinning-pool frame, shared by ordered attachments.
};

struct IVertexPostSkinningModifier
{
	virtual ~IVertexPostSkinningModifier() = default;

	// Called by an animation job on the software-skinned LOD0 mesh, before
	// tangent reconstruction. Return true after modifying positions so that
	// the engine can update motion vectors. A false result leaves positions alone.
	// The modifier must not retain mesh pointers or call engine main-thread APIs.
	virtual bool Modify(SVertexPostSkinningMesh mesh, const void* frameData, uint32 frameSize) noexcept = 0;
};

struct IVertexPostSkinningBinding
{
	// The CryAnimation module exports CryGetVertexPostSkinningVersion. A
	// dynamically loaded client can check it before accessing the new vtable
	// entry on IAttachmentSkin when running against an older engine binary.
	static constexpr uint32 InterfaceVersion = 2;
	// Frame data is copied into the queued command. Keep it trivially copyable;
	// larger immutable data can be owned by the modifier itself.
	static constexpr uint32 MaxFrameBytes = 192;

	virtual ~IVertexPostSkinningBinding() = default;
	virtual void AddRef() = 0;
	virtual void Release() = 0;

	// Submit on the main thread before the next render view is submitted.
	// Invalid sizes leave the previous frame data intact. A zero-size packet
	// is valid and enables a stateless modifier.
	virtual bool SetFrameData(const void* data, uint32 size) = 0;
	virtual bool IsConnected() const = 0;

	// Synchronously stop callbacks. Pending commands become no-ops. The
	// handle is independent of the attachment lifetime and may already be
	// disconnected if the attachment has been destroyed or rebound.
	// Call before destroying the modifier or unloading its module.
	virtual void Disconnect() = 0;
};

using VertexPostSkinningBindingPtr = _smart_ptr<IVertexPostSkinningBinding>;
using VertexPostSkinningVersionQuery = uint32 (*)();
