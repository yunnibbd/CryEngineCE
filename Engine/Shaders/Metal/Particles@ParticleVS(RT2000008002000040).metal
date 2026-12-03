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

constant float3 _105 = {};
constant float4 _106 = {};

constant spvUnsafeArray<float2, 8> _102 = spvUnsafeArray<float2, 8>({ float2(0.2939999997615814208984375, 0.0), float2(0.70599997043609619140625, 0.0), float2(0.0, 0.2939999997615814208984375), float2(1.0, 0.2939999997615814208984375), float2(0.0, 0.70599997043609619140625), float2(1.0, 0.70599997043609619140625), float2(0.2939999997615814208984375, 1.0), float2(0.70599997043609619140625, 1.0) });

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
    float4 _115 = in.in_var_TEXCOORD.zyxw;
    float4 _116 = in.in_var_COLOR.zyxw;
    float4 _133;
    if (in.in_var_TEXCOORD.z != 0.0)
    {
        _133 = float4(_102[gl_VertexIndex].x, _102[gl_VertexIndex].y, in.in_var_TEXCOORD.x, in.in_var_TEXCOORD.w);
    }
    else
    {
        _115.x = float(gl_VertexIndex & 1u);
        _115.y = float(int((gl_VertexIndex & 2u) != 0u));
        _133 = _115;
    }
    float2 _136 = (_133.xy * 2.0) - float2(1.0);
    float2 _140 = _136 * abs(ParticleParamsCB.particleParams.expansion);
    float2 _142 = _136 * fast::clamp(ParticleParamsCB.particleParams.expansion, float2(0.0), float2(1.0));
    float3 _147 = CBPerViewGlobal.CV_WorldViewPosition.xyz - in.in_var_POSITION.xyz;
    float3 _153 = in.in_var_POSITION.xyz + ((in.in_var_AXIS0 * _140.x) + (in.in_var_AXIS1 * _140.y));
    float4 _154 = float4(_153.x, _153.y, _153.z, in.in_var_POSITION.w);
    float3 _155 = CBPerViewGlobal.CV_WorldViewPosition.xyz - _153;
    float3 _156 = cross(in.in_var_AXIS1, in.in_var_AXIS0);
    float3 _161 = _156 * float(int(sign(dot(_155, _156))));
    float4 _241;
    float3 _242;
    float4 _243;
    float4 _244;
    float4 _245;
    if (dot(_142, _142) != 0.0)
    {
        float4 _204;
        float4 _205;
        if (ParticleParamsCB.particleParams.sphericalApproximation != 0.0)
        {
            float _171 = length(in.in_var_AXIS0);
            float _172 = length(in.in_var_AXIS1);
            float _173 = precise::min(_171, _172);
            float3 _182 = (in.in_var_AXIS0 * ((_142.x * _173) / _171)) + (in.in_var_AXIS1 * ((_142.y * _173) / _172));
            float _183 = dot(_182, _182);
            float _186 = _183 / precise::max(_183, dot(_147, _147));
            float3 _195 = _153.xyz + (((_147 * _186) + (_182 * (1.0 - sqrt(1.0 - _186)))) * ParticleParamsCB.particleParams.sphericalApproximation);
            float4 _203 = _116;
            _203.w = in.in_var_COLOR.w * mix(1.0, fast::clamp(2.0 - (_186 * 2.5), 0.0, 1.0), ParticleParamsCB.particleParams.sphericalApproximation);
            _204 = _203;
            _205 = float4(_195.x, _195.y, _195.z, in.in_var_POSITION.w);
        }
        else
        {
            _204 = _116;
            _205 = _154;
        }
        float3 _238;
        float4 _239;
        float4 _240;
        if (ParticleParamsCB.particleParams.curvature != 0.0)
        {
            float3 _215 = (in.in_var_AXIS0 * _142.x) + (in.in_var_AXIS1 * _142.y);
            float3 _220 = (_215 * dot(_155, _155)) - (_155 * dot(_155, _215));
            float3 _226 = mix(_161 * length(_220), _220 * length(_161), float3(ParticleParamsCB.particleParams.curvature));
            float3 _228 = _226.xyz;
            float3 _229 = cross(_161, _228);
            float _230 = dot(_161, _228);
            float3 _233 = (in.in_var_AXIS0 * _230) + cross(_229, in.in_var_AXIS0);
            _238 = (in.in_var_AXIS1 * _230) + cross(_229, in.in_var_AXIS1);
            _239 = float4(_233.x, _233.y, _233.z, float4(0.0).w);
            _240 = float4(_226.x, _226.y, _226.z, float4(0.0).w);
        }
        else
        {
            _238 = _105;
            _239 = float4(0.0);
            _240 = float4(0.0);
        }
        _241 = _204;
        _242 = _238;
        _243 = _239;
        _244 = _240;
        _245 = _205;
    }
    else
    {
        _241 = _116;
        _242 = _105;
        _243 = float4(0.0);
        _244 = float4(0.0);
        _245 = _154;
    }
    bool _249 = !(ParticleParamsCB.particleParams.curvature != 0.0);
    float4 _260;
    float4 _261;
    if (_249)
    {
        float3 _257;
        if (dot(_161, _147) < 0.0)
        {
            _257 = -_161;
        }
        else
        {
            _257 = _161;
        }
        _260 = float4(in.in_var_AXIS0.x, in.in_var_AXIS0.y, in.in_var_AXIS0.z, _243.w);
        _261 = float4(_257.x, _257.y, _257.z, _244.w);
    }
    else
    {
        _260 = _243;
        _261 = _244;
    }
    float3 _265 = fast::normalize(_261.xyz);
    float4 _266 = float4(_265.x, _265.y, _265.z, _261.w);
    float3 _268 = fast::normalize(_260.xyz);
    float4 _269 = float4(_268.x, _268.y, _268.z, _260.w);
    float3 _270 = fast::normalize(select(_242, in.in_var_AXIS1, bool3(_249)));
    _266.w = _270.x;
    _269.w = _270.y;
    float4 _276;
    _276.w = _270.z;
    float3 _286 = _245.xyz - float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
    float2 _293 = _133.xy * ParticleParamsCB.particleParams.tileSize;
    float4 _294 = float4(_293.x, _293.y, _133.x, _133.y);
    float _299 = (_133.z * 255.0) * ParticleParamsCB.particleParams.tileSize.x;
    _294.x = _293.x + fract(_299);
    _294.y = (_293.y + (floor(_299) * ParticleParamsCB.particleParams.tileSize.y)) * ParticleParamsCB.particleParams.textureFrequency;
    float3 _322 = ParticleParamsCB.particleParams.alphaTestMin.xyz + (ParticleParamsCB.particleParams.alphaTestMax.xyz * _241.www);
    float4 _323 = float4(_322.x, _322.y, _322.z, float4(0.0).w);
    float _328 = precise::max(precise::min(_322.z, 1.0 - _322.y), 0.001000000047497451305389404296875);
    _323.z = _328;
    _323.x = _322.x / _328;
    float4 _343;
    float4 _346;
    _343 = float4(0.0, 0.0, 0.0, 9.9999997473787516355514526367188e-06);
    _346 = float4(0.0, 0.0, 0.0, 9.9999997473787516355514526367188e-06);
    float4 _344;
    float4 _347;
    for (uint _348 = lightVolumeRanges._m0[ParticleInstance.particleInstance.lightVolumeId].begin; _348 < lightVolumeRanges._m0[ParticleInstance.particleInstance.lightVolumeId].end; _343 = _344, _346 = _347, _348++)
    {
        float3 _361 = float3(lightVolumeInfos._m0[_348].wPosition) - _245.xyz;
        float _362 = length(_361);
        float _366 = fast::clamp((lightVolumeInfos._m0[_348].radius - _362) * (5.0 / lightVolumeInfos._m0[_348].radius), 0.0, 1.0);
        float _370 = 1.0 + (precise::max(_362 - lightVolumeInfos._m0[_348].bulbRadius, 0.0) / lightVolumeInfos._m0[_348].bulbRadius);
        float _373 = (_366 * _366) / (_370 * _370);
        float3 _374 = fast::normalize(_361);
        float _387;
        if (lightVolumeInfos._m0[_348].projectorCosAngle > 0.0)
        {
            _387 = _373 * fast::clamp((fast::clamp(dot(-_374, float3(lightVolumeInfos._m0[_348].wProjectorDirection)), 0.0, 1.0) - lightVolumeInfos._m0[_348].projectorCosAngle) / fast::clamp(1.0 - lightVolumeInfos._m0[_348].projectorCosAngle, 0.0, 1.0), 0.0, 1.0);
        }
        else
        {
            _387 = _373;
        }
        float3 _388 = float3(lightVolumeInfos._m0[_348].cColor) * _387;
        float _389 = dot(_388, float3(1.0));
        _344 = _343 + float4(_388, _389);
        float3 _396 = _346.xyz + (_374 * _389);
        _347 = float4(_396.x, _396.y, _396.z, _346.w);
    }
    float3 _400 = CBPerViewGlobal.CV_SunColor.xyz * 1.0;
    float _407 = dot(_400, float3(1.0));
    float4 _412 = _343 + float4(_400, _407);
    float3 _415 = _346.xyz + (float3(CBPerViewGlobal.CV_SunLightDir.xyz) * _407);
    float _417 = length(float4(_415.x, _415.y, _415.z, _346.w));
    float _420 = _417 * (1.0 / _412.w);
    out.gl_Position = float4(_286.x, _286.y, _286.z, _245.w) * CBPerViewGlobal.CV_ViewProjNearestMatr;
    out.out_var_TEXCOORD0 = _294;
    out.out_var_TEXCOORD1 = _323;
    out.out_var_TEXCOORD2 = float4(_245.x, _245.y, _245.z, _276.w);
    out.out_var_TEXCOORD3 = _269;
    out.out_var_TEXCOORD4 = _266;
    out.out_var_TEXCOORD5 = _241;
    out.out_var_TEXCOORD6 = float4((_412 * _420).xyz, 1.0);
    out.out_var_TEXCOORD7 = float4((_415.xyz * (1.0 - ParticleParamsCB.particleParams.backLighting)) * (1.0 / _417), (1.0 - _420) * 0.25);
    return out;
}

