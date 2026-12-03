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

struct type_RWStructuredBuffer_SMergeSortItem
{
    SMergeSortItem _m0[1];
};

kernel void PrepareSortCS(constant type_g_particleParameters& g_particleParameters [[buffer(0)]], device type_RWStructuredBuffer_SDefaultParticleData& defaultParticleData [[buffer(1)]], device type_RWStructuredBuffer_SMergeSortItem& sortItems [[buffer(2)]], uint3 gl_GlobalInvocationID [[thread_position_in_grid]])
{
    int _46 = int(gl_GlobalInvocationID.x);
    uint _47 = uint(_46);
    sortItems._m0[_47].payload = _47;
    if (_46 < g_particleParameters.c_numParticles)
    {
        float _74;
        if (g_particleParameters.c_sortMode <= 2)
        {
            float3 _65 = float3(defaultParticleData._m0[_47].position) - float3(g_particleParameters.c_cameraPosition);
            _74 = dot(_65, _65);
        }
        else
        {
            _74 = (float((defaultParticleData._m0[_47].auxData >> 12u) & 16777215u) * 1.9073486328125e-06) - 1.0;
        }
        float _81;
        if ((g_particleParameters.c_sortMode == 1) || (g_particleParameters.c_sortMode == 3))
        {
            _81 = 1.0 / _74;
        }
        else
        {
            _81 = _74;
        }
        sortItems._m0[_47].key = as_type<uint>(_81) + 1u;
    }
    else
    {
        sortItems._m0[_47].key = 4294967294u;
    }
}

