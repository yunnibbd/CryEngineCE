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

struct type_g_motionParameters
{
    packed_float3 c_uniformAcceleration;
    float g_motionParameters_pad0;
    packed_float3 c_uniformWind;
    float g_motionParameters_pad1;
    float c_gravity;
    float c_drag;
    float c_windMultiplier;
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

struct type_g_collisionParameters
{
    float c_collision_offset;
    float c_collision_radius;
    float c_collision_restitution;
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

kernel void FeatureUpdateCS(constant type_g_particleParameters& g_particleParameters [[buffer(0)]], constant type_g_motionParameters& g_motionParameters [[buffer(1)]], constant type_g_pixelSizeParameters& g_pixelSizeParameters [[buffer(2)]], constant type_g_collisionParameters& g_collisionParameters [[buffer(3)]], device type_RWStructuredBuffer_SDefaultParticleData& defaultParticleData [[buffer(4)]], const device type_StructuredBuffer_float& sizeTable [[buffer(5)]], const device type_StructuredBuffer_v3float& colorTable [[buffer(6)]], const device type_StructuredBuffer_float& opacityTable [[buffer(7)]], texture2d<float> depthMapTexture [[texture(0)]], sampler textureSampler [[sampler(0)]], sampler texturePointSampler [[sampler(1)]], uint3 gl_GlobalInvocationID [[thread_position_in_grid]])
{
    int _97 = int(gl_GlobalInvocationID.x);
    if (_97 < g_particleParameters.c_numParticles)
    {
        uint _103 = uint(_97);
        uint _105 = defaultParticleData._m0[_103].auxData;
        float _110 = (float((_105 >> 12u) & 16777215u) * 1.9073486328125e-06) - 1.0;
        float _117 = (_110 >= 0.0) ? g_particleParameters.c_deltaTime : (-(_110 * g_particleParameters.c_deltaTime));
        float _119 = precise::min(1.0, precise::max(0.0, _110));
        float _120 = _119 * 15.0;
        int _121 = int(_120);
        float _125 = _120 - float(_121);
        float _126 = 1.0 - _125;
        uint _127 = uint(_121);
        float _129 = opacityTable._m0[_127];
        uint _131 = uint(min((_121 + 1), 15));
        float _133 = opacityTable._m0[_131];
        float3 _137 = colorTable._m0[_127];
        float3 _140 = colorTable._m0[_131];
        float3 _142 = (_137 * _126) + (_140 * _125);
        float _144 = sizeTable._m0[_127];
        float _147 = sizeTable._m0[_131];
        float _149 = (_126 * _144) + (_125 * _147);
        float3 _164 = float3(defaultParticleData._m0[_103].position);
        float3 _167 = _164 - float3(g_particleParameters.c_cameraPosition);
        float3 _182 = float3(defaultParticleData._m0[_103].position);
        float _189 = precise::max(0.0009765625, dot(g_pixelSizeParameters.c_pixelsize_projectionPlane.xyz, _182) + g_pixelSizeParameters.c_pixelsize_projectionPlane.w);
        float4 _211 = g_particleParameters.c_viewProjection * float4(defaultParticleData._m0[_103].position[0], defaultParticleData._m0[_103].position[1], defaultParticleData._m0[_103].position[2], 1.0);
        float3 _215 = _211.xyz / float3(_211.w);
        float2 _218 = (_215.xy * 0.5) + float2(0.5);
        float _227 = g_particleParameters.c_viewProjection[3].z / (_215.z - g_particleParameters.c_viewProjection[2].z);
        float3 _372;
        if (abs((_227 - (depthMapTexture.sample(texturePointSampler, float3(_218.x, 1.0 - _218.y, _227).xy, level(0.0)).x * g_particleParameters.c_farToNearDistance)) - g_collisionParameters.c_collision_offset) < g_collisionParameters.c_collision_radius)
        {
            float4 _252 = g_particleParameters.c_viewProjection * float4(defaultParticleData._m0[_103].position[0], defaultParticleData._m0[_103].position[1], defaultParticleData._m0[_103].position[2], 1.0);
            float3 _256 = _252.xyz / float3(_252.w);
            float2 _259 = (_256.xy * 0.5) + float2(0.5);
            float _264 = g_particleParameters.c_viewProjection[3].z / (_256.z - g_particleParameters.c_viewProjection[2].z);
            float _275 = abs(_264 - (depthMapTexture.sample(textureSampler, float3(_259.x, 1.0 - _259.y, _264).xy, level(0.0)).x * g_particleParameters.c_farToNearDistance));
            float4 _281 = g_particleParameters.c_viewProjection * float4(float3(defaultParticleData._m0[_103].position) + float3(0.00999999977648258209228515625, 0.0, 0.0), 1.0);
            float3 _285 = _281.xyz / float3(_281.w);
            float2 _288 = (_285.xy * 0.5) + float2(0.5);
            float _293 = g_particleParameters.c_viewProjection[3].z / (_285.z - g_particleParameters.c_viewProjection[2].z);
            float4 _310 = g_particleParameters.c_viewProjection * float4(float3(defaultParticleData._m0[_103].position) + float3(0.0, 0.00999999977648258209228515625, 0.0), 1.0);
            float3 _314 = _310.xyz / float3(_310.w);
            float2 _317 = (_314.xy * 0.5) + float2(0.5);
            float _322 = g_particleParameters.c_viewProjection[3].z / (_314.z - g_particleParameters.c_viewProjection[2].z);
            float4 _339 = g_particleParameters.c_viewProjection * float4(float3(defaultParticleData._m0[_103].position) + float3(0.0, 0.0, 0.00999999977648258209228515625), 1.0);
            float3 _343 = _339.xyz / float3(_339.w);
            float2 _346 = (_343.xy * 0.5) + float2(0.5);
            float _351 = g_particleParameters.c_viewProjection[3].z / (_343.z - g_particleParameters.c_viewProjection[2].z);
            _372 = reflect(float3(defaultParticleData._m0[_103].velocity), fast::normalize(float3(abs(_293 - (depthMapTexture.sample(textureSampler, float3(_288.x, 1.0 - _288.y, _293).xy, level(0.0)).x * g_particleParameters.c_farToNearDistance)) - _275, abs(_322 - (depthMapTexture.sample(textureSampler, float3(_317.x, 1.0 - _317.y, _322).xy, level(0.0)).x * g_particleParameters.c_farToNearDistance)) - _275, abs(_351 - (depthMapTexture.sample(textureSampler, float3(_346.x, 1.0 - _346.y, _351).xy, level(0.0)).x * g_particleParameters.c_farToNearDistance)) - _275))) * g_collisionParameters.c_collision_restitution;
        }
        else
        {
            _372 = float3(defaultParticleData._m0[_103].velocity);
        }
        float3 _383 = ((((float3(g_particleParameters.c_physWind) * g_motionParameters.c_windMultiplier) + float3(g_motionParameters.c_uniformWind)) - _372) * g_motionParameters.c_drag) + ((float3(g_particleParameters.c_physAccel) * g_motionParameters.c_gravity) + float3(g_motionParameters.c_uniformAcceleration));
        defaultParticleData._m0[_103].position = ((_383 * ((_117 * _117) * 0.5)) + (_372 * _117)) + float3(defaultParticleData._m0[_103].position);
        defaultParticleData._m0[_103].velocity = (_383 * _117) + _372;
        float _396 = (_117 * (1.0 / g_particleParameters.c_lifeTime)) + _119;
        defaultParticleData._m0[_103].color = ((uint(_142.z * 255.0) | (uint(_142.y * 255.0) << 8u)) | (uint(_142.x * 255.0) << 16u)) | (uint((((_126 * _129) + (_125 * _133)) * fast::clamp(((((_149 * _149) * 4.0) * (1.0 / (((dot(_167, _167) + 0.001000000047497451305389404296875) * g_particleParameters.c_minDrawAngle) * g_particleParameters.c_minDrawAngle))) - 1.0) * 4.0, 0.0, 1.0)) * 255.0) << 24u);
        defaultParticleData._m0[_103].auxData = ((uint((precise::min(1.0, _396) + 1.0) * 524288.0) << 12u) | (uint(precise::min(1.0, (fast::clamp((1.0 / (_189 * g_pixelSizeParameters.c_pixelsize_minDrawPixels)) * _149, g_pixelSizeParameters.c_pixelsize_min, g_pixelSizeParameters.c_pixelsize_max) * _189) * g_pixelSizeParameters.c_pixelsize_minDrawPixels) * 2047.989990234375) << 1u)) | uint(int((_396 >= 1.0) ? true : false) & 1);
    }
}

