#pragma clang diagnostic ignored "-Wmissing-prototypes"
#pragma clang diagnostic ignored "-Wmissing-braces"

#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

template<typename T, size_t Num>
struct spvUnsafeArray
{
    T elements[Num ? Num : 1];
    
    thread T& operator [] (size_t pos) thread
    {
        return elements[pos];
    }
    constexpr const thread T& operator [] (size_t pos) const thread
    {
        return elements[pos];
    }
    
    device T& operator [] (size_t pos) device
    {
        return elements[pos];
    }
    constexpr const device T& operator [] (size_t pos) const device
    {
        return elements[pos];
    }
    
    constexpr const constant T& operator [] (size_t pos) const constant
    {
        return elements[pos];
    }
    
    threadgroup T& operator [] (size_t pos) threadgroup
    {
        return elements[pos];
    }
    constexpr const threadgroup T& operator [] (size_t pos) const threadgroup
    {
        return elements[pos];
    }
};

struct type_CBPerViewGlobal
{
    float4x4 CV_ViewProjZeroMatr;
    float4 CV_AnimGenParams;
    float4x4 CV_ViewProjMatr;
    float4x4 CV_ViewProjNearestMatr;
    float4x4 CV_InvViewProj;
    float4x4 CV_PrevViewProjMatr;
    float4x4 CV_PrevViewProjNearestMatr;
    float3x4 CV_ScreenToWorldBasis;
    float4 CV_TessInfo;
    float4 CV_WorldViewPosition;
    float4 CV_CameraRightVector;
    float4 CV_CameraFrontVector;
    float4 CV_CameraUpVector;
    float4 CV_ScreenSize;
    float4 CV_HPosScale;
    float4 CV_ProjRatio;
    float4 CV_NearestScaled;
    float4 CV_NearFarClipDist;
    float4 CV_SunLightDir;
    float4 CV_SunColor;
    float4 CV_SkyColor;
    float4 CV_FogColor;
    float4 CV_TerrainInfo;
    float4 CV_DecalZFightingRemedy;
    float4x4 CV_FrustumPlaneEquation;
    float4 CV_WindGridOffset;
    float4x4 CV_ViewMatr;
    float4x4 CV_InvViewMatr;
    float4x4 CV_ProjMatr;
    float4x4 CV_ProjMatrUnjittered;
};

struct anon_particleInstance
{
    float4 avgFogVolumeContrib;
    float4 glowParams;
    uint vertexOffset;
    uint lightVolumeId;
    uint envCubemapIndex;
};

struct type_ParticleInstance
{
    anon_particleInstance particleInstance;
};

struct anon_particleParams
{
    float2 expansion;
    float curvature;
    float textureFrequency;
    float2 tileSize;
    float frameCount;
    float firstTile;
    float4 alphaTestMin;
    float4 alphaTestMax;
    float softnessMultiplier;
    float sphericalApproximation;
    float thickness;
    float axisScale;
    float diffuseLighting;
    float emissiveLighting;
    float backLighting;
};

struct type_ParticleParamsCB
{
    anon_particleParams particleParams;
};

struct SLightVolumeInfo
{
    packed_float3 wPosition;
    float radius;
    packed_float3 cColor;
    float bulbRadius;
    packed_float3 wProjectorDirection;
    float projectorCosAngle;
};

struct type_StructuredBuffer_SLightVolumeInfo
{
    SLightVolumeInfo _m0[1];
};

struct SLightVolumeRange
{
    uint begin;
    uint end;
};

struct type_StructuredBuffer_SLightVolumeRange
{
    SLightVolumeRange _m0[1];
};

constant float3 _107 = {};
constant float4 _108 = {};

constant spvUnsafeArray<float2, 8> _104 = spvUnsafeArray<float2, 8>({ float2(0.2939999997615814208984375, 0.0), float2(0.70599997043609619140625, 0.0), float2(0.0, 0.2939999997615814208984375), float2(1.0, 0.2939999997615814208984375), float2(0.0, 0.70599997043609619140625), float2(1.0, 0.70599997043609619140625), float2(0.2939999997615814208984375, 1.0), float2(0.70599997043609619140625, 1.0) });

struct ParticleVS_out
{
    float4 out_var_TEXCOORD0 [[user(locn0)]];
    float4 out_var_TEXCOORD1 [[user(locn1)]];
    float4 out_var_TEXCOORD2 [[user(locn2)]];
    float4 out_var_TEXCOORD3 [[user(locn3)]];
    float4 out_var_TEXCOORD4 [[user(locn4)]];
    float4 out_var_TEXCOORD5 [[user(locn5)]];
    float4 out_var_TEXCOORD6 [[user(locn6)]];
    float4 out_var_TEXCOORD7 [[user(locn7)]];
    float4 gl_Position [[position]];
};

struct ParticleVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
    float4 in_var_COLOR [[attribute(1)]];
    float4 in_var_TEXCOORD [[attribute(2)]];
    float3 in_var_AXIS0 [[attribute(3)]];
    float3 in_var_AXIS1 [[attribute(4)]];
};

vertex ParticleVS_out ParticleVS(ParticleVS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], constant type_ParticleInstance& ParticleInstance [[buffer(1)]], constant type_ParticleParamsCB& ParticleParamsCB [[buffer(2)]], const device type_StructuredBuffer_SLightVolumeInfo& lightVolumeInfos [[buffer(3)]], const device type_StructuredBuffer_SLightVolumeRange& lightVolumeRanges [[buffer(4)]], uint gl_VertexIndex [[vertex_id]])
{
    ParticleVS_out out = {};
    float4 _111 = in.in_var_POSITION;
    float4 _117 = in.in_var_TEXCOORD.zyxw;
    float4 _118 = in.in_var_COLOR.zyxw;
    float3 _123 = (in.in_var_AXIS0 + in.in_var_AXIS1) * (0.5 * ParticleParamsCB.particleParams.softnessMultiplier);
    float _124 = dot(_123, _123);
    _111.w = 3.4028234663852885981170418348452e+38;
    float4 _131;
    if (_124 > 0.0)
    {
        float4 _130 = _111;
        _130.w = 1.0 / _124;
        _131 = _130;
    }
    else
    {
        _131 = _111;
    }
    float4 _148;
    if (in.in_var_TEXCOORD.z != 0.0)
    {
        _148 = float4(_104[gl_VertexIndex].x, _104[gl_VertexIndex].y, in.in_var_TEXCOORD.x, in.in_var_TEXCOORD.w);
    }
    else
    {
        _117.x = float(gl_VertexIndex & 1u);
        _117.y = float(int((gl_VertexIndex & 2u) != 0u));
        _148 = _117;
    }
    float4 _150 = _131;
    _150.w = 1.0;
    float2 _153 = (_148.xy * 2.0) - float2(1.0);
    float2 _157 = _153 * abs(ParticleParamsCB.particleParams.expansion);
    float2 _159 = _153 * fast::clamp(ParticleParamsCB.particleParams.expansion, float2(0.0), float2(1.0));
    float3 _164 = CBPerViewGlobal.CV_WorldViewPosition.xyz - _150.xyz;
    float3 _170 = _150.xyz + ((in.in_var_AXIS0 * _157.x) + (in.in_var_AXIS1 * _157.y));
    float4 _171 = float4(_170.x, _170.y, _170.z, _150.w);
    float3 _172 = CBPerViewGlobal.CV_WorldViewPosition.xyz - _170;
    float3 _173 = cross(in.in_var_AXIS1, in.in_var_AXIS0);
    float3 _178 = _173 * float(int(sign(dot(_172, _173))));
    float4 _258;
    float4 _259;
    float3 _260;
    float4 _261;
    float4 _262;
    if (dot(_159, _159) != 0.0)
    {
        float4 _221;
        float4 _222;
        if (ParticleParamsCB.particleParams.sphericalApproximation != 0.0)
        {
            float _188 = length(in.in_var_AXIS0);
            float _189 = length(in.in_var_AXIS1);
            float _190 = precise::min(_188, _189);
            float3 _199 = (in.in_var_AXIS0 * ((_159.x * _190) / _188)) + (in.in_var_AXIS1 * ((_159.y * _190) / _189));
            float _200 = dot(_199, _199);
            float _203 = _200 / precise::max(_200, dot(_164, _164));
            float3 _212 = _170.xyz + (((_164 * _203) + (_199 * (1.0 - sqrt(1.0 - _203)))) * ParticleParamsCB.particleParams.sphericalApproximation);
            float4 _220 = _118;
            _220.w = in.in_var_COLOR.w * mix(1.0, fast::clamp(2.0 - (_203 * 2.5), 0.0, 1.0), ParticleParamsCB.particleParams.sphericalApproximation);
            _221 = _220;
            _222 = float4(_212.x, _212.y, _212.z, _150.w);
        }
        else
        {
            _221 = _118;
            _222 = _171;
        }
        float3 _255;
        float4 _256;
        float4 _257;
        if (ParticleParamsCB.particleParams.curvature != 0.0)
        {
            float3 _232 = (in.in_var_AXIS0 * _159.x) + (in.in_var_AXIS1 * _159.y);
            float3 _237 = (_232 * dot(_172, _172)) - (_172 * dot(_172, _232));
            float3 _243 = mix(_178 * length(_237), _237 * length(_178), float3(ParticleParamsCB.particleParams.curvature));
            float3 _245 = _243.xyz;
            float3 _246 = cross(_178, _245);
            float _247 = dot(_178, _245);
            float3 _250 = (in.in_var_AXIS0 * _247) + cross(_246, in.in_var_AXIS0);
            _255 = (in.in_var_AXIS1 * _247) + cross(_246, in.in_var_AXIS1);
            _256 = float4(_250.x, _250.y, _250.z, float4(0.0).w);
            _257 = float4(_243.x, _243.y, _243.z, float4(0.0).w);
        }
        else
        {
            _255 = _107;
            _256 = float4(0.0);
            _257 = float4(0.0);
        }
        _258 = _221;
        _259 = _222;
        _260 = _255;
        _261 = _256;
        _262 = _257;
    }
    else
    {
        _258 = _118;
        _259 = _171;
        _260 = _107;
        _261 = float4(0.0);
        _262 = float4(0.0);
    }
    bool _266 = !(ParticleParamsCB.particleParams.curvature != 0.0);
    float4 _277;
    float4 _278;
    if (_266)
    {
        float3 _274;
        if (dot(_178, _164) < 0.0)
        {
            _274 = -_178;
        }
        else
        {
            _274 = _178;
        }
        _277 = float4(in.in_var_AXIS0.x, in.in_var_AXIS0.y, in.in_var_AXIS0.z, _261.w);
        _278 = float4(_274.x, _274.y, _274.z, _262.w);
    }
    else
    {
        _277 = _261;
        _278 = _262;
    }
    float3 _282 = fast::normalize(_278.xyz);
    float4 _283 = float4(_282.x, _282.y, _282.z, _278.w);
    float3 _285 = fast::normalize(_277.xyz);
    float4 _286 = float4(_285.x, _285.y, _285.z, _277.w);
    float3 _287 = fast::normalize(select(_260, in.in_var_AXIS1, bool3(_266)));
    _283.w = _287.x;
    _286.w = _287.y;
    float4 _293;
    _293.w = _287.z;
    float2 _300 = _148.xy * ParticleParamsCB.particleParams.tileSize;
    float4 _301 = float4(_300.x, _300.y, _148.x, _148.y);
    float _306 = (_148.z * 255.0) * ParticleParamsCB.particleParams.tileSize.x;
    _301.x = _300.x + fract(_306);
    _301.y = (_300.y + (floor(_306) * ParticleParamsCB.particleParams.tileSize.y)) * ParticleParamsCB.particleParams.textureFrequency;
    float3 _329 = ParticleParamsCB.particleParams.alphaTestMin.xyz + (ParticleParamsCB.particleParams.alphaTestMax.xyz * _258.www);
    float4 _330 = float4(_329.x, _329.y, _329.z, float4(0.0).w);
    float _335 = precise::max(precise::min(_329.z, 1.0 - _329.y), 0.001000000047497451305389404296875);
    _330.z = _335;
    _330.x = _329.x / _335;
    float4 _350;
    float4 _353;
    _350 = float4(0.0, 0.0, 0.0, 9.9999997473787516355514526367188e-06);
    _353 = float4(0.0, 0.0, 0.0, 9.9999997473787516355514526367188e-06);
    float4 _351;
    float4 _354;
    for (uint _355 = lightVolumeRanges._m0[ParticleInstance.particleInstance.lightVolumeId].begin; _355 < lightVolumeRanges._m0[ParticleInstance.particleInstance.lightVolumeId].end; _350 = _351, _353 = _354, _355++)
    {
        float3 _368 = float3(lightVolumeInfos._m0[_355].wPosition) - _259.xyz;
        float _369 = length(_368);
        float _373 = fast::clamp((lightVolumeInfos._m0[_355].radius - _369) * (5.0 / lightVolumeInfos._m0[_355].radius), 0.0, 1.0);
        float _377 = 1.0 + (precise::max(_369 - lightVolumeInfos._m0[_355].bulbRadius, 0.0) / lightVolumeInfos._m0[_355].bulbRadius);
        float _380 = (_373 * _373) / (_377 * _377);
        float3 _381 = fast::normalize(_368);
        float _394;
        if (lightVolumeInfos._m0[_355].projectorCosAngle > 0.0)
        {
            _394 = _380 * fast::clamp((fast::clamp(dot(-_381, float3(lightVolumeInfos._m0[_355].wProjectorDirection)), 0.0, 1.0) - lightVolumeInfos._m0[_355].projectorCosAngle) / fast::clamp(1.0 - lightVolumeInfos._m0[_355].projectorCosAngle, 0.0, 1.0), 0.0, 1.0);
        }
        else
        {
            _394 = _380;
        }
        float3 _395 = float3(lightVolumeInfos._m0[_355].cColor) * _394;
        float _396 = dot(_395, float3(1.0));
        _351 = _350 + float4(_395, _396);
        float3 _403 = _353.xyz + (_381 * _396);
        _354 = float4(_403.x, _403.y, _403.z, _353.w);
    }
    float3 _407 = CBPerViewGlobal.CV_SunColor.xyz * 1.0;
    float _414 = dot(_407, float3(1.0));
    float4 _419 = _350 + float4(_407, _414);
    float3 _422 = _353.xyz + (float3(CBPerViewGlobal.CV_SunLightDir.xyz) * _414);
    float _424 = length(float4(_422.x, _422.y, _422.z, _353.w));
    float _427 = _424 * (1.0 / _419.w);
    _330.w = _131.w;
    out.gl_Position = _259 * CBPerViewGlobal.CV_ViewProjMatr;
    out.out_var_TEXCOORD0 = _301;
    out.out_var_TEXCOORD1 = _330;
    out.out_var_TEXCOORD2 = float4(_259.x, _259.y, _259.z, _293.w);
    out.out_var_TEXCOORD3 = _286;
    out.out_var_TEXCOORD4 = _283;
    out.out_var_TEXCOORD5 = _258;
    out.out_var_TEXCOORD6 = float4((_419 * _427).xyz, 1.0);
    out.out_var_TEXCOORD7 = float4((_422.xyz * (1.0 - ParticleParamsCB.particleParams.backLighting)) * (1.0 / _424), (1.0 - _427) * 0.25);
    return out;
}

