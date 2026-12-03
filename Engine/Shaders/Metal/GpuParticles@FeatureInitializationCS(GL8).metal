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
    int _77 = int(gl_GlobalInvocationID.x);
    if (_77 < g_particleParameters.c_numNewBorns)
    {
        uint _87 = uint(_77);
        uint _89 = newBornIndices._m0[_87];
        SInitialData _91 = parentData._m0[_89];
        float3 _102 = float3(_91.positionZVelocityX.y, _91.velocityYZ);
        float _106 = float(_77);
        float _108 = _106 / float(g_particleParameters.c_numNewBorns);
        float3 _133 = float3(_91.positionXY, _91.positionZVelocityX.x) + ((_102 * g_particleParameters.c_deltaTime) * _108);
        uint _141 = uint((_133.x + ((_106 + g_particleParameters.c_currentTime) * 0.00999999977648258209228515625)) * 1048576.0);
        uint _142 = _141 + 1u;
        uint _144 = _142 ^ (_142 << 13u);
        uint _146 = _144 ^ (_144 >> 17u);
        uint _148 = _146 ^ (_146 << 5u);
        uint _152 = ((_148 ^ 61u) ^ (_148 >> 16u)) * 9u;
        uint _155 = (_152 ^ (_152 >> 4u)) * 668265261u;
        uint _164 = _141 + 2u;
        uint _166 = _164 ^ (_164 << 13u);
        uint _168 = _166 ^ (_166 >> 17u);
        uint _170 = _168 ^ (_168 << 5u);
        uint _174 = ((_170 ^ 61u) ^ (_170 >> 16u)) * 9u;
        uint _177 = (_174 ^ (_174 >> 4u)) * 668265261u;
        uint _186 = _141 + 3u;
        uint _188 = _186 ^ (_186 << 13u);
        uint _190 = _188 ^ (_188 >> 17u);
        uint _192 = _190 ^ (_190 << 5u);
        uint _196 = ((_192 ^ 61u) ^ (_192 >> 16u)) * 9u;
        uint _199 = (_196 ^ (_196 >> 4u)) * 668265261u;
        uint _213 = uint((g_particleParameters.c_numParticles - g_particleParameters.c_numNewBorns) + _77);
        defaultParticleData._m0[_213].position = _133 + (float3(((float(_155 ^ (_155 >> 15u)) * 4.656612873077392578125e-10) - 1.0) * g_initializationParameters.c_init_box[0], ((float(_177 ^ (_177 >> 15u)) * 4.656612873077392578125e-10) - 1.0) * g_initializationParameters.c_init_box[1], ((float(_199 ^ (_199 >> 15u)) * 4.656612873077392578125e-10) - 1.0) * g_initializationParameters.c_init_box[2]) * g_initializationParameters.c_init_scale[0]);
        defaultParticleData._m0[_213].velocity = _102 * g_initializationParameters.c_init_velocityScale;
        defaultParticleData._m0[_213].auxData = (uint((precise::min(1.0, _108 - 1.0) + 1.0) * 524288.0) << 12u) | (uint(precise::min(1.0, g_initializationParameters.c_init_size) * 2047.989990234375) << 1u);
        defaultParticleData._m0[_213].color = ((uint(g_initializationParameters.c_init_color[2] * 255.0) | (uint(g_initializationParameters.c_init_color[1] * 255.0) << 8u)) | (uint(g_initializationParameters.c_init_color[0] * 255.0) << 16u)) | (uint(g_initializationParameters.c_init_opacity * 255.0) << 24u);
    }
}

