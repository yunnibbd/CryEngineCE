#pragma clang diagnostic ignored "-Wunused-variable"

#include <metal_stdlib>
#include <simd/simd.h>
#include <metal_atomic>

using namespace metal;

struct type_g_particleParameters
{
    float4x4 c_viewProjection;
    float4 c_emitterOrientation;
    packed_float3 c_emitterPosition;
    float c_deltaTime;
    packed_float3 c_physAccel;
    float c_currentTime;
    packed_float3 c_physWind;
    float c_farToNearDistance;
    packed_float3 c_cameraPosition;
    float c_minDrawAngle;
    float c_lifeTime;
    int c_numParticles;
    int c_numNewBorns;
    int c_numKilled;
    int c_sortMode;
    int c_managerSlot;
};

struct SDefaultParticleData
{
    packed_float3 position;
    uint color;
    packed_float3 velocity;
    uint auxData;
};

struct type_RWStructuredBuffer_SDefaultParticleData
{
    SDefaultParticleData _m0[1];
};

struct type_RWStructuredBuffer_int
{
    int _m0[1];
};

struct type_RWStructuredBuffer_uint
{
    uint _m0[1];
};

struct SReadbackData
{
    int _min[3];
    int _max[3];
};

struct type_RWStructuredBuffer_SReadbackData
{
    SReadbackData _m0[1];
};

kernel void FillKillListCS(constant type_g_particleParameters& g_particleParameters [[buffer(0)]], device type_RWStructuredBuffer_SDefaultParticleData& defaultParticleData [[buffer(1)]], device type_RWStructuredBuffer_int& killList [[buffer(2)]], device type_RWStructuredBuffer_uint& counter [[buffer(3)]], device type_RWStructuredBuffer_SReadbackData& readback [[buffer(4)]], uint3 gl_GlobalInvocationID [[thread_position_in_grid]])
{
    int _52 = int(gl_GlobalInvocationID.x);
    if (_52 < g_particleParameters.c_numParticles)
    {
        if ((defaultParticleData._m0[uint(_52)].auxData & 1u) != 0u)
        {
            uint _69 = atomic_fetch_add_explicit((device atomic_uint*)&counter._m0[uint(g_particleParameters.c_managerSlot)], 1u, memory_order_relaxed);
            killList._m0[_69] = _52;
        }
    }
    if (_52 == 0)
    {
        uint _76 = uint(g_particleParameters.c_managerSlot);
        readback._m0[_76]._min[0] = 200000000;
        readback._m0[_76]._max[0] = -200000000;
        readback._m0[_76]._min[1] = 200000000;
        readback._m0[_76]._max[1] = -200000000;
        readback._m0[_76]._min[2] = 200000000;
        readback._m0[_76]._max[2] = -200000000;
    }
}

