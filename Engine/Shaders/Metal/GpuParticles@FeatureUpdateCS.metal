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

kernel void FeatureUpdateCS(constant type_g_particleParameters& g_particleParameters [[buffer(0)]], device type_RWStructuredBuffer_SDefaultParticleData& defaultParticleData [[buffer(1)]], uint3 gl_GlobalInvocationID [[thread_position_in_grid]])
{
    int _58 = int(gl_GlobalInvocationID.x);
    if (_58 < g_particleParameters.c_numParticles)
    {
        uint _64 = uint(_58);
        uint _66 = defaultParticleData._m0[_64].auxData;
        float _71 = (float((_66 >> 12u) & 16777215u) * 1.9073486328125e-06) - 1.0;
        float _75 = float((_66 >> 1u) & 2047u) * 0.0004882836365140974521636962890625;
        uint _77 = defaultParticleData._m0[_64].color;
        float _95 = (_71 >= 0.0) ? g_particleParameters.c_deltaTime : (-(_71 * g_particleParameters.c_deltaTime));
        defaultParticleData._m0[_64].position = (float3(defaultParticleData._m0[_64].velocity) * _95) + float3(defaultParticleData._m0[_64].position);
        float3 _107 = float3(defaultParticleData._m0[_64].position) - float3(g_particleParameters.c_cameraPosition);
        float _126 = (_95 * (1.0 / g_particleParameters.c_lifeTime)) + precise::min(1.0, precise::max(0.0, _71));
        defaultParticleData._m0[_64].color = ((uint(float(_77 & 255u)) | (uint(float((_77 >> 8u) & 255u)) << 8u)) | (uint(float((_77 >> 16u) & 255u)) << 16u)) | (uint(((float((_77 >> 24u) & 255u) * 0.0039215688593685626983642578125) * fast::clamp(((((_75 * _75) * 4.0) * (1.0 / (((dot(_107, _107) + 0.001000000047497451305389404296875) * g_particleParameters.c_minDrawAngle) * g_particleParameters.c_minDrawAngle))) - 1.0) * 4.0, 0.0, 1.0)) * 255.0) << 24u);
        defaultParticleData._m0[_64].auxData = ((uint((precise::min(1.0, _126) + 1.0) * 524288.0) << 12u) | (uint(precise::min(1.0, _75) * 2047.989990234375) << 1u)) | uint(int((_126 >= 1.0) ? true : false) & 1);
    }
}

