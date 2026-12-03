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

struct type_g_pixelSizeParameters
{
    float4 c_pixelsize_projectionPlane;
    float c_pixelsize_min;
    float c_pixelsize_invMin;
    float c_pixelsize_max;
    float c_pixelsize_minDrawPixels;
    int c_pixelsize_affectOpacity;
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

struct type_StructuredBuffer_float
{
    float _m0[1];
};

struct type_StructuredBuffer_v3float
{
    float3 _m0[1];
};

kernel void FeatureUpdateCS(constant type_g_particleParameters& g_particleParameters [[buffer(0)]], constant type_g_pixelSizeParameters& g_pixelSizeParameters [[buffer(1)]], device type_RWStructuredBuffer_SDefaultParticleData& defaultParticleData [[buffer(2)]], const device type_StructuredBuffer_float& sizeTable [[buffer(3)]], const device type_StructuredBuffer_v3float& colorTable [[buffer(4)]], const device type_StructuredBuffer_float& opacityTable [[buffer(5)]], uint3 gl_GlobalInvocationID [[thread_position_in_grid]])
{
    int _71 = int(gl_GlobalInvocationID.x);
    if (_71 < g_particleParameters.c_numParticles)
    {
        uint _77 = uint(_71);
        uint _79 = defaultParticleData._m0[_77].auxData;
        float _84 = (float((_79 >> 12u) & 16777215u) * 1.9073486328125e-06) - 1.0;
        float _91 = (_84 >= 0.0) ? g_particleParameters.c_deltaTime : (-(_84 * g_particleParameters.c_deltaTime));
        float _93 = precise::min(1.0, precise::max(0.0, _84));
        float _94 = _93 * 15.0;
        int _95 = int(_94);
        float _99 = _94 - float(_95);
        float _100 = 1.0 - _99;
        uint _101 = uint(_95);
        float _103 = opacityTable._m0[_101];
        uint _105 = uint(min((_95 + 1), 15));
        float _107 = opacityTable._m0[_105];
        float3 _111 = colorTable._m0[_101];
        float3 _114 = colorTable._m0[_105];
        float3 _116 = (_111 * _100) + (_114 * _99);
        float _118 = sizeTable._m0[_101];
        float _121 = sizeTable._m0[_105];
        float _123 = (_100 * _118) + (_99 * _121);
        defaultParticleData._m0[_77].position = (float3(defaultParticleData._m0[_77].velocity) * _91) + float3(defaultParticleData._m0[_77].position);
        float3 _133 = float3(defaultParticleData._m0[_77].position) - float3(g_particleParameters.c_cameraPosition);
        float3 _148 = float3(defaultParticleData._m0[_77].position);
        float _155 = precise::max(0.0009765625, dot(g_pixelSizeParameters.c_pixelsize_projectionPlane.xyz, _148) + g_pixelSizeParameters.c_pixelsize_projectionPlane.w);
        float _172 = (_91 * (1.0 / g_particleParameters.c_lifeTime)) + _93;
        defaultParticleData._m0[_77].color = ((uint(_116.z * 255.0) | (uint(_116.y * 255.0) << 8u)) | (uint(_116.x * 255.0) << 16u)) | (uint((((_100 * _103) + (_99 * _107)) * fast::clamp(((((_123 * _123) * 4.0) * (1.0 / (((dot(_133, _133) + 0.001000000047497451305389404296875) * g_particleParameters.c_minDrawAngle) * g_particleParameters.c_minDrawAngle))) - 1.0) * 4.0, 0.0, 1.0)) * 255.0) << 24u);
        defaultParticleData._m0[_77].auxData = ((uint((precise::min(1.0, _172) + 1.0) * 524288.0) << 12u) | (uint(precise::min(1.0, (fast::clamp((1.0 / (_155 * g_pixelSizeParameters.c_pixelsize_minDrawPixels)) * _123, g_pixelSizeParameters.c_pixelsize_min, g_pixelSizeParameters.c_pixelsize_max) * _155) * g_pixelSizeParameters.c_pixelsize_minDrawPixels) * 2047.989990234375) << 1u)) | uint(int((_172 >= 1.0) ? true : false) & 1);
    }
}

