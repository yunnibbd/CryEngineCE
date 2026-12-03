#include <metal_stdlib>
#include <simd/simd.h>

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

struct SMergeSortItem
{
    uint key;
    uint payload;
};

struct type_StructuredBuffer_SMergeSortItem
{
    SMergeSortItem _m0[1];
};

kernel void ReorderParticlesCS(constant type_g_particleParameters& g_particleParameters [[buffer(0)]], device type_RWStructuredBuffer_SDefaultParticleData& defaultParticleData [[buffer(1)]], device type_RWStructuredBuffer_SDefaultParticleData& defaultParticleDataTemp [[buffer(2)]], const device type_StructuredBuffer_SMergeSortItem& sortItemsRO [[buffer(3)]], uint3 gl_GlobalInvocationID [[thread_position_in_grid]])
{
    int _37 = int(gl_GlobalInvocationID.x);
    if (_37 < g_particleParameters.c_numParticles)
    {
        uint _43 = uint(_37);
        defaultParticleDataTemp._m0[_43] = defaultParticleData._m0[sortItemsRO._m0[_43].payload];
    }
}

