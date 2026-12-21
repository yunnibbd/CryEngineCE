// Runtime construction and posing of characters from imported mesh data.
#pragma once

#include <CryAnimation/ICryAnimation.h>

namespace CryAnimation
{
struct SRuntimeJoint
{
	const char* name = nullptr;
	int32 parent = -1;
	QuatT bindAbsolute = QuatT(IDENTITY);
	float ikWeight = 1.f;
};

struct SRuntimeSkinVertex
{
	Vec3 position = ZERO;
	Vec3 normal = Vec3(0, 0, 1);
	Vec2 uv = ZERO;
	uint16 joints[8] = {};
	float weights[8] = {};
};

struct SRuntimeMorphDelta
{
	uint32 vertex;
	Vec3 displacement;
};

struct SRuntimeMorph
{
	const char* name;
	const SRuntimeMorphDelta* deltas;
	uint32 count;
};

struct SRuntimeSkin
{
	const char* name;
	IMaterial* material;
	const SRuntimeSkinVertex* vertices;
	uint32 vertexCount;
	const uint32* indices;
	uint32 indexCount;
	const SRuntimeMorph* morphs;
	uint32 morphCount;
};

struct SRuntimeCharacterDesc
{
	const char* name;
	const SRuntimeJoint* joints;
	uint32 jointCount;
	const SRuntimeSkin* skins;
	uint32 skinCount;
	bool computeSkinning = true;
};

// All transforms and targets use character space. The caller specifies the
// movable chain's highest joint, so locked branches and props are preserved.
struct SRuntimeIKEffector
{
	uint32 joint;
	uint32 chainRoot;
	Vec3 position;
	Quat orientation = Quat(IDENTITY);
	float positionWeight = 1.f;
	float orientationWeight = 0.f;
};

struct SRuntimeRetargetJoint
{
	uint32 source;
	uint32 target;
	bool transferTranslation = false;
};

struct IRuntimeCharacter
{
	static constexpr uint32 InterfaceVersion = 1;
	virtual ~IRuntimeCharacter() = default;

	// Main thread only. All descriptor data is copied. Return one reference to
	// a regular character instance, released by ICharacterInstance::Release.
	// jointRemap receives the imported-to-native joint indices when provided.
	virtual ICharacterInstance* Create(const SRuntimeCharacterDesc& desc, uint32* jointRemap) = 0;
	// Persists through normal animation jobs until SetPose(nullptr, 0) clears
	// the external override. Synchronized before changing the stored pose.
	virtual bool SetPose(ICharacterInstance& character, const QuatT* absolute, uint32 count) = 0;
	virtual bool SetMorph(ICharacterInstance& character, const char* name, float weight) = 0;

	// Local motion relative to the source bind pose is transferred to the target
	// bind axes. Root translation, or an explicitly selected motion joint's
	// translation, is scaled by rootMotionScale. Unmapped joints retain the
	// supplied local pose.
	virtual bool Retarget(const SRuntimeJoint* source, uint32 sourceCount, const QuatT* sourceAbsolute,
	                      const SRuntimeJoint* target, uint32 targetCount, QuatT* targetAbsolute,
	                      const SRuntimeRetargetJoint* mapping, uint32 mappingCount, float rootMotionScale,
	                      float weight) = 0;
	virtual bool SolveIK(const SRuntimeJoint* joints, uint32 count, QuatT* absolute,
	                     const SRuntimeIKEffector* effectors, uint32 effectorCount, uint32 iterations,
	                     float* maxPositionError) = 0;
};

using RuntimeCharacterQuery = IRuntimeCharacter* (*)(uint32 version);
} // namespace CryAnimation
