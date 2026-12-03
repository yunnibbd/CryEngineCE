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

kernel void SwapToEndCS(constant type_g_particleParameters& g_particleParameters [[buffer(0)]], device type_RWStructuredBuffer_SDefaultParticleData& defaultParticleData [[buffer(1)]], device type_RWStructuredBuffer_int& killList [[buffer(2)]], device type_RWStructuredBuffer_uint& counter [[buffer(3)]], uint3 gl_GlobalInvocationID [[thread_position_in_grid]])
{
    int _44 = int(gl_GlobalInvocationID.x);
    if (_44 < g_particleParameters.c_numKilled)
    {
        uint _50 = uint(_44);
        int _52 = killList._m0[_50];
        if (_52 < (g_particleParameters.c_numParticles - g_particleParameters.c_numKilled))
        {
            uint _61 = uint(g_particleParameters.c_managerSlot);
            uint _63 = atomic_fetch_add_explicit((device atomic_uint*)&counter._m0[_61], 1u, memory_order_relaxed);
            int _64 = int(_63);
            int _66;
            _66 = _64;
            uint _71;
            for (;;)
            {
                int _70 = (g_particleParameters.c_numParticles - 1) - _66;
                _71 = uint(_70);
                if ((defaultParticleData._m0[_71].auxData & 1u) != 0u)
                {
                    uint _77 = atomic_fetch_add_explicit((device atomic_uint*)&counter._m0[_61], 1u, memory_order_relaxed);
                    _66 = int(_77);
                    continue;
                }
                else
                {
                    break;
                }
            }
            defaultParticleData._m0[uint(_52)] = defaultParticleData._m0[_71];
        }
    }
}

