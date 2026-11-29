// Copyright 2015-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

namespace gpu_physics
{

enum class EParameterType
{
	Base, Global, ParticleFluid, GridFluid
};

enum ESimulationType
{
	eSimulationType_Base,
	eSimulationType_ParticleFluid,
	eSimulationType_AMOUNT
};

enum class EBodyType
{
	Base, Fluid, Ballstic, FluidParticle
};

struct SBodyBase
{
	static const EBodyType bodyType = EBodyType::Base;
	Vec3                   x;
#if CRY_PLATFORM_WEB
	float                  padX; // WGSL storage vectors start on a 16-byte boundary.
#endif
	Vec3                   v;
#if CRY_PLATFORM_WEB
	float                  padV;
#endif
	Vec3                   xp;
};

struct SFluidBody : SBodyBase
{
	static const EBodyType bodyType = EBodyType::Fluid;
	float                  density;
	float                  densityPredicted;
	float                  alpha;
#if CRY_PLATFORM_WEB
	alignas(16) Vec3       vorticity;
#else
	Vec3                   vorticity;
#endif
	int                    phase;
	float                  lifeTime;
};
#if CRY_PLATFORM_WEB
static_assert(sizeof(SBodyBase) == 44 && sizeof(SFluidBody) == 96, "Fluid body layout must match GpuPhysicsParticleFluid.cfx");
#endif

struct SFluidParticle : SBodyBase
{
	static const EBodyType bodyType = EBodyType::FluidParticle;
	float                  lifeTime;
};

struct SParameterBase
{
	static const EParameterType parameterType = EParameterType::Base;
};

struct SGlobalParameters : SParameterBase
{
	static const EParameterType parameterType = EParameterType::Global;
};

struct SParticleFluidParameters : SParameterBase
{
	static const EParameterType parameterType = EParameterType::ParticleFluid;
	float                       deltaTime;
	float                       stiffness;
	float                       gravityConstant;
	float                       h;
	float                       r0;
	float                       mass;
	float                       maxVelocity;
	float                       maxForce;
	float                       atmosphericDrag;
	float                       cohesion;
	float                       baroclinity;
	float                       worldOffsetX;
	float                       worldOffsetY;
	float                       worldOffsetZ;
	float                       particleInfluence;
	float                       pad;
	int                         numberOfIterations;
	int                         gridSizeX;
	int                         gridSizeY;
	int                         gridSizeZ;
};

struct SGridFluidParameters : SParameterBase
{
	static const EParameterType parameterType = EParameterType::GridFluid;
	float                       deltaTime;
	float                       cellSize;
	float                       worldOffsetX;
	float                       worldOffsetY;
	float                       worldOffsetZ;
	int                         gridSizeX;
	int                         gridSizeY;
	int                         gridSizeZ;
};

/* an instance of an on-GPU simulation */
class ISimulationInstance : public _reference_target_t
{
public:
	template<typename Parameter>
	void SetParameters(const Parameter* p)
	{
		InternalSetParameters(Parameter::parameterType, p);
	}
	virtual ~ISimulationInstance() {}

	virtual void RenderThreadUpdate(CDeviceCommandListRef RESTRICT_REFERENCE commandList) = 0;

	template<typename Body>
	void InjectBodies(const Body* b, const int numBodies)
	{
		InternalInjectBodies(Body::bodyType, b, numBodies);
	}
protected:
	virtual void InternalSetParameters(const EParameterType type, const SParameterBase* p) = 0;
	virtual void InternalInjectBodies(const EBodyType type, const SBodyBase* b, const int numBodies) = 0;
};
}
