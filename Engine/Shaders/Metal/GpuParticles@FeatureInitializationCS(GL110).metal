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
    int _79 = int(gl_GlobalInvocationID.x);
    if (_79 < g_particleParameters.c_numNewBorns)
    {
        uint _89 = uint(_79);
        float3 _104 = float3(parentData._m0[newBornIndices._m0[_89]].positionZVelocityX.y, parentData._m0[newBornIndices._m0[_89]].velocityYZ);
        float3 _107 = _104 * g_initializationParameters.c_init_velocityScale;
        float _108 = float(_79);
        float _110 = _108 / float(g_particleParameters.c_numNewBorns);
        float3 _135 = float3(parentData._m0[newBornIndices._m0[_89]].positionXY, parentData._m0[newBornIndices._m0[_89]].positionZVelocityX.x) + ((_104 * g_particleParameters.c_deltaTime) * _110);
        uint _143 = uint((_135.x + ((_108 + g_particleParameters.c_currentTime) * 0.00999999977648258209228515625)) * 1048576.0);
        uint _144 = _143 + 1u;
        uint _146 = _144 ^ (_144 << 13u);
        uint _148 = _146 ^ (_146 >> 17u);
        uint _150 = _148 ^ (_148 << 5u);
        uint _154 = ((_150 ^ 61u) ^ (_150 >> 16u)) * 9u;
        uint _157 = (_154 ^ (_154 >> 4u)) * 668265261u;
        float _162 = (float(_157 ^ (_157 >> 15u)) * 4.656612873077392578125e-10) - 1.0;
        uint _163 = _143 + 2u;
        uint _165 = _163 ^ (_163 << 13u);
        uint _167 = _165 ^ (_165 >> 17u);
        uint _169 = _167 ^ (_167 << 5u);
        uint _173 = ((_169 ^ 61u) ^ (_169 >> 16u)) * 9u;
        uint _176 = (_173 ^ (_173 >> 4u)) * 668265261u;
        float _182 = ((float(_176 ^ (_176 >> 15u)) * 4.656612873077392578125e-10) - 1.0) * 3.141499996185302734375;
        float _185 = sqrt(1.0 - (_162 * _162));
        float3 _199 = float3((cos(_182) * _185) * g_initializationParameters.c_init_scale[0], (sin(_182) * _185) * g_initializationParameters.c_init_scale[1], _162 * g_initializationParameters.c_init_scale[2]);
        float3 _207;
        if (g_initializationParameters.c_init_radius > 0.00048828125)
        {
            _207 = _135 + (_199 * g_initializationParameters.c_init_radius);
        }
        else
        {
            _207 = _135;
        }
        float3 _215;
        if (g_initializationParameters.c_init_velocity > 0.00048828125)
        {
            _215 = _107 + (_199 * g_initializationParameters.c_init_velocity);
        }
        else
        {
            _215 = _107;
        }
        uint _216 = _143 + 3u;
        uint _218 = _216 ^ (_216 << 13u);
        uint _220 = _218 ^ (_218 >> 17u);
        uint _222 = _220 ^ (_220 << 5u);
        uint _226 = ((_222 ^ 61u) ^ (_222 >> 16u)) * 9u;
        uint _229 = (_226 ^ (_226 >> 4u)) * 668265261u;
        float _234 = (float(_229 ^ (_229 >> 15u)) * 4.656612873077392578125e-10) - 1.0;
        uint _235 = _143 + 4u;
        uint _237 = _235 ^ (_235 << 13u);
        uint _239 = _237 ^ (_237 >> 17u);
        uint _241 = _239 ^ (_239 << 5u);
        uint _245 = ((_241 ^ 61u) ^ (_241 >> 16u)) * 9u;
        uint _248 = (_245 ^ (_245 >> 4u)) * 668265261u;
        float _254 = ((float(_248 ^ (_248 >> 15u)) * 4.656612873077392578125e-10) - 1.0) * 3.141499996185302734375;
        float _257 = sqrt(1.0 - (_234 * _234));
        uint _267 = uint((g_particleParameters.c_numParticles - g_particleParameters.c_numNewBorns) + _79);
        defaultParticleData._m0[_267].position = _207;
        defaultParticleData._m0[_267].velocity = _215 + (float3(cos(_254) * _257, sin(_254) * _257, _234) * g_initializationParameters.c_init_omniVelocity);
        defaultParticleData._m0[_267].auxData = (uint((precise::min(1.0, _110 - 1.0) + 1.0) * 524288.0) << 12u) | (uint(precise::min(1.0, g_initializationParameters.c_init_size) * 2047.989990234375) << 1u);
        defaultParticleData._m0[_267].color = ((uint(g_initializationParameters.c_init_color[2] * 255.0) | (uint(g_initializationParameters.c_init_color[1] * 255.0) << 8u)) | (uint(g_initializationParameters.c_init_color[0] * 255.0) << 16u)) | (uint(g_initializationParameters.c_init_opacity * 255.0) << 24u);
    }
}

