#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_g_simulationParameters
{
    float c_simulationDeltaTime;
    float c_stiffness;
    float c_gravityConstant;
    float c_h;
    float c_r0;
    float c_mass;
    float c_maxVelocity;
    float c_maxForce;
    float c_atmosphericDrag;
    float c_cohesion;
    float c_baroclinity;
    float c_worldOffsetX;
    float c_worldOffsetY;
    float c_worldOffsetZ;
    float c_particleInfluence;
    float c_pad1;
    int c_numberOfIterations;
    int c_gridSizeX;
    int c_gridSizeY;
    int c_gridSizeZ;
    int c_numberOfBodies;
    int c_numberBodiesInject;
    int c_pad3;
    int c_pad4;
};

struct SBody
{
    float3 x;
    float3 v;
    packed_float3 xp;
    float density;
    float densityPredicted;
    float alpha;
    char _m6_pad[8];
    packed_float3 vorticity;
    int phase;
    float lifeTime;
    char _m0_final_padding[12];
};

struct type_RWStructuredBuffer_SBody
{
    SBody _m0[1];
};

struct type_StructuredBuffer_SBody
{
    SBody _m0[1];
};

kernel void BodiesInjectCS(constant type_g_simulationParameters& g_simulationParameters [[buffer(0)]], device type_RWStructuredBuffer_SBody& bodies [[buffer(1)]], const device type_StructuredBuffer_SBody& bodiesInject [[buffer(2)]], uint3 gl_GlobalInvocationID [[thread_position_in_grid]])
{
    int _31 = int(gl_GlobalInvocationID.x);
    if (_31 < g_simulationParameters.c_numberBodiesInject)
    {
        bodies._m0[uint(g_simulationParameters.c_numberOfBodies + _31)] = bodiesInject._m0[uint(_31)];
    }
}

