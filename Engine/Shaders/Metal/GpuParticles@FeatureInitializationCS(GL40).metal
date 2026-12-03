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
    int _76 = int(gl_GlobalInvocationID.x);
    if (_76 < g_particleParameters.c_numNewBorns)
    {
        uint _86 = uint(_76);
        uint _88 = newBornIndices._m0[_86];
        SInitialData _90 = parentData._m0[_88];
        float3 _101 = float3(_90.positionZVelocityX.y, _90.velocityYZ);
        float _105 = float(_76);
        float _107 = _105 / float(g_particleParameters.c_numNewBorns);
        float3 _132 = float3(_90.positionXY, _90.positionZVelocityX.x) + ((_101 * g_particleParameters.c_deltaTime) * _107);
        uint _141 = uint((_132.x + ((_105 + g_particleParameters.c_currentTime) * 0.00999999977648258209228515625)) * 1048576.0) + 1u;
        uint _143 = _141 ^ (_141 << 13u);
        uint _145 = _143 ^ (_143 >> 17u);
        uint _147 = _145 ^ (_145 << 5u);
        uint _151 = ((_147 ^ 61u) ^ (_147 >> 16u)) * 9u;
        uint _154 = (_151 ^ (_151 >> 4u)) * 668265261u;
        float _158 = float(_154 ^ (_154 >> 15u)) * 1.4628749323009060390177182853222e-09;
        float _163 = sin(g_initializationParameters.c_init_angle);
        float3 _170 = float3(cos(_158) * _163, sin(_158) * _163, cos(g_initializationParameters.c_init_angle)) * g_initializationParameters.c_init_velocity;
        float _183 = ((g_particleParameters.c_emitterOrientation.y * _170.z) - (g_particleParameters.c_emitterOrientation.z * _170.y)) + (g_particleParameters.c_emitterOrientation.w * _170.x);
        float _189 = ((g_particleParameters.c_emitterOrientation.z * _170.x) - (g_particleParameters.c_emitterOrientation.x * _170.z)) + (g_particleParameters.c_emitterOrientation.w * _170.y);
        float _194 = ((g_particleParameters.c_emitterOrientation.x * _170.y) - (g_particleParameters.c_emitterOrientation.y * _170.x)) + (g_particleParameters.c_emitterOrientation.w * _170.z);
        float _197 = (_194 * g_particleParameters.c_emitterOrientation.y) - (_189 * g_particleParameters.c_emitterOrientation.z);
        float _202 = (_183 * g_particleParameters.c_emitterOrientation.z) - (_194 * g_particleParameters.c_emitterOrientation.x);
        float _207 = (_189 * g_particleParameters.c_emitterOrientation.x) - (_183 * g_particleParameters.c_emitterOrientation.y);
        float3 _208 = float3(_197 + (_197 + _170.x), _202 + (_202 + _170.y), _207);
        _208.z = _207 + (_207 + _170.z);
        uint _213 = uint((g_particleParameters.c_numParticles - g_particleParameters.c_numNewBorns) + _76);
        defaultParticleData._m0[_213].position = _132;
        defaultParticleData._m0[_213].velocity = (_101 * g_initializationParameters.c_init_velocityScale) + _208;
        defaultParticleData._m0[_213].auxData = (uint((precise::min(1.0, _107 - 1.0) + 1.0) * 524288.0) << 12u) | (uint(precise::min(1.0, g_initializationParameters.c_init_size) * 2047.989990234375) << 1u);
        defaultParticleData._m0[_213].color = ((uint(g_initializationParameters.c_init_color[2] * 255.0) | (uint(g_initializationParameters.c_init_color[1] * 255.0) << 8u)) | (uint(g_initializationParameters.c_init_color[0] * 255.0) << 16u)) | (uint(g_initializationParameters.c_init_opacity * 255.0) << 24u);
    }
}

