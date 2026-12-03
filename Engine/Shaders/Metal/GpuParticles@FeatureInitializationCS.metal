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

struct type_g_initializationParameters
{
    packed_float3 c_init_offset;
    float c_init_velocity;
    packed_float3 c_init_box;
    float c_init_velocityScale;
    packed_float3 c_init_scale;
    float c_init_radius;
    packed_float3 c_init_color;
    float c_init_size;
    packed_float3 c_init_direction;
    float c_init_opacity;
    float c_init_angle;
    float c_init_directionScale;
    float c_init_omniVelocity;
    float c_init_amplitude;
    float c_init_noiseSize;
    float c_init_rate;
    int c_init_octaves;
};

struct type_StructuredBuffer_uint
{
    uint _m0[1];
};

struct SInitialData
{
    float2 positionXY;
    float2 positionZVelocityX;
    float2 velocityYZ;
};

struct type_StructuredBuffer_SInitialData
{
    SInitialData _m0[1];
};

kernel void FeatureInitializationCS(constant type_g_particleParameters& g_particleParameters [[buffer(0)]], device type_RWStructuredBuffer_SDefaultParticleData& defaultParticleData [[buffer(1)]], constant type_g_initializationParameters& g_initializationParameters [[buffer(2)]], const device type_StructuredBuffer_uint& newBornIndices [[buffer(3)]], const device type_StructuredBuffer_SInitialData& parentData [[buffer(4)]], uint3 gl_GlobalInvocationID [[thread_position_in_grid]])
{
    int _62 = int(gl_GlobalInvocationID.x);
    if (_62 < g_particleParameters.c_numNewBorns)
    {
        uint _72 = uint(_62);
        uint _74 = newBornIndices._m0[_72];
        SInitialData _76 = parentData._m0[_74];
        float3 _87 = float3(_76.positionZVelocityX.y, _76.velocityYZ);
        float _93 = float(_62) / float(g_particleParameters.c_numNewBorns);
        uint _119 = uint((g_particleParameters.c_numParticles - g_particleParameters.c_numNewBorns) + _62);
        defaultParticleData._m0[_119].position = float3(_76.positionXY, _76.positionZVelocityX.x) + ((_87 * g_particleParameters.c_deltaTime) * _93);
        defaultParticleData._m0[_119].velocity = _87 * g_initializationParameters.c_init_velocityScale;
        defaultParticleData._m0[_119].auxData = (uint((precise::min(1.0, _93 - 1.0) + 1.0) * 524288.0) << 12u) | (uint(precise::min(1.0, g_initializationParameters.c_init_size) * 2047.989990234375) << 1u);
        defaultParticleData._m0[_119].color = ((uint(g_initializationParameters.c_init_color[2] * 255.0) | (uint(g_initializationParameters.c_init_color[1] * 255.0) << 8u)) | (uint(g_initializationParameters.c_init_color[0] * 255.0) << 16u)) | (uint(g_initializationParameters.c_init_opacity * 255.0) << 24u);
    }
}

