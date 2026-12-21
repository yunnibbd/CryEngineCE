// Graphics bridge for the optional OpenXR plugin. Khronos types and loader
// lifetime are confined to the plugin, keeping other renderers independent.
#pragma once

#include <CrySystem/VR/IHMDDevice.h>

namespace CryVR
{
struct SOpenXRQuad
{
	void* texture = nullptr; // D3D11 texture, valid for SubmitFrame only
	QuatTS pose = QuatTS(IDENTITY);
	bool headLocked = false;
	uint32 id = 0;
};
struct SOpenXRHandJoint
{
	QuatT pose = QuatT(IDENTITY);
	float radius = 0.f;
	uint32 statusFlags = 0;
};

// Joint indices match the standard OpenXR hand skeleton (palm, wrist,
// followed by thumb, index, middle, ring and little finger joints).
static constexpr uint32 OpenXRHandJointCount = 26;

struct IOpenXRDevice : IHmdDevice
{
	virtual bool InitializeD3D11(void* device, uint32 width, uint32 height) = 0;
	virtual void ShutdownGraphics() = 0;
	virtual void BeginFrame(uint64 frameId) = 0;
	virtual void SubmitFrame(void* left, void* right, const SOpenXRQuad* quads, uint32 count) = 0;
	virtual bool GetEyeRelativePose(int eye, QuatT& pose) const = 0;
	virtual HmdTrackingState GetAimTrackingState(EHmdController hand) const = 0;
	virtual bool GetHandJoints(EHmdController hand, SOpenXRHandJoint* joints, uint32 count) const = 0;
};
}
