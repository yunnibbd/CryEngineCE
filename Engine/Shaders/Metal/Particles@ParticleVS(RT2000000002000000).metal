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

constant float3 _86 = {};
constant float4 _87 = {};

constant spvUnsafeArray<float2, 8> _84 = spvUnsafeArray<float2, 8>({ float2(0.2939999997615814208984375, 0.0), float2(0.70599997043609619140625, 0.0), float2(0.0, 0.2939999997615814208984375), float2(1.0, 0.2939999997615814208984375), float2(0.0, 0.70599997043609619140625), float2(1.0, 0.70599997043609619140625), float2(0.2939999997615814208984375, 1.0), float2(0.70599997043609619140625, 1.0) });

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

vertex ParticleVS_out ParticleVS(ParticleVS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], constant type_ParticleParamsCB& ParticleParamsCB [[buffer(1)]], uint gl_VertexIndex [[vertex_id]])
{
    ParticleVS_out out = {};
    float4 _96 = in.in_var_TEXCOORD.zyxw;
    float4 _97 = in.in_var_COLOR.zyxw;
    float4 _114;
    if (in.in_var_TEXCOORD.z != 0.0)
    {
        _114 = float4(_84[gl_VertexIndex].x, _84[gl_VertexIndex].y, in.in_var_TEXCOORD.x, in.in_var_TEXCOORD.w);
    }
    else
    {
        _96.x = float(gl_VertexIndex & 1u);
        _96.y = float(int((gl_VertexIndex & 2u) != 0u));
        _114 = _96;
    }
    float2 _117 = (_114.xy * 2.0) - float2(1.0);
    float2 _121 = _117 * abs(ParticleParamsCB.particleParams.expansion);
    float2 _123 = _117 * fast::clamp(ParticleParamsCB.particleParams.expansion, float2(0.0), float2(1.0));
    float3 _128 = CBPerViewGlobal.CV_WorldViewPosition.xyz - in.in_var_POSITION.xyz;
    float3 _134 = in.in_var_POSITION.xyz + ((in.in_var_AXIS0 * _121.x) + (in.in_var_AXIS1 * _121.y));
    float4 _135 = float4(_134.x, _134.y, _134.z, in.in_var_POSITION.w);
    float3 _136 = CBPerViewGlobal.CV_WorldViewPosition.xyz - _134;
    float3 _137 = cross(in.in_var_AXIS1, in.in_var_AXIS0);
    float3 _142 = _137 * float(int(sign(dot(_136, _137))));
    float4 _222;
    float3 _223;
    float4 _224;
    float4 _225;
    float4 _226;
    if (dot(_123, _123) != 0.0)
    {
        float4 _185;
        float4 _186;
        if (ParticleParamsCB.particleParams.sphericalApproximation != 0.0)
        {
            float _152 = length(in.in_var_AXIS0);
            float _153 = length(in.in_var_AXIS1);
            float _154 = precise::min(_152, _153);
            float3 _163 = (in.in_var_AXIS0 * ((_123.x * _154) / _152)) + (in.in_var_AXIS1 * ((_123.y * _154) / _153));
            float _164 = dot(_163, _163);
            float _167 = _164 / precise::max(_164, dot(_128, _128));
            float3 _176 = _134.xyz + (((_128 * _167) + (_163 * (1.0 - sqrt(1.0 - _167)))) * ParticleParamsCB.particleParams.sphericalApproximation);
            float4 _184 = _97;
            _184.w = in.in_var_COLOR.w * mix(1.0, fast::clamp(2.0 - (_167 * 2.5), 0.0, 1.0), ParticleParamsCB.particleParams.sphericalApproximation);
            _185 = _184;
            _186 = float4(_176.x, _176.y, _176.z, in.in_var_POSITION.w);
        }
        else
        {
            _185 = _97;
            _186 = _135;
        }
        float3 _219;
        float4 _220;
        float4 _221;
        if (ParticleParamsCB.particleParams.curvature != 0.0)
        {
            float3 _196 = (in.in_var_AXIS0 * _123.x) + (in.in_var_AXIS1 * _123.y);
            float3 _201 = (_196 * dot(_136, _136)) - (_136 * dot(_136, _196));
            float3 _207 = mix(_142 * length(_201), _201 * length(_142), float3(ParticleParamsCB.particleParams.curvature));
            float3 _209 = _207.xyz;
            float3 _210 = cross(_142, _209);
            float _211 = dot(_142, _209);
            float3 _214 = (in.in_var_AXIS0 * _211) + cross(_210, in.in_var_AXIS0);
            _219 = (in.in_var_AXIS1 * _211) + cross(_210, in.in_var_AXIS1);
            _220 = float4(_214.x, _214.y, _214.z, float4(0.0).w);
            _221 = float4(_207.x, _207.y, _207.z, float4(0.0).w);
        }
        else
        {
            _219 = _86;
            _220 = float4(0.0);
            _221 = float4(0.0);
        }
        _222 = _185;
        _223 = _219;
        _224 = _220;
        _225 = _221;
        _226 = _186;
    }
    else
    {
        _222 = _97;
        _223 = _86;
        _224 = float4(0.0);
        _225 = float4(0.0);
        _226 = _135;
    }
    bool _230 = !(ParticleParamsCB.particleParams.curvature != 0.0);
    float4 _241;
    float4 _242;
    if (_230)
    {
        float3 _238;
        if (dot(_142, _128) < 0.0)
        {
            _238 = -_142;
        }
        else
        {
            _238 = _142;
        }
        _241 = float4(in.in_var_AXIS0.x, in.in_var_AXIS0.y, in.in_var_AXIS0.z, _224.w);
        _242 = float4(_238.x, _238.y, _238.z, _225.w);
    }
    else
    {
        _241 = _224;
        _242 = _225;
    }
    float3 _246 = fast::normalize(_242.xyz);
    float4 _247 = float4(_246.x, _246.y, _246.z, _242.w);
    float3 _249 = fast::normalize(_241.xyz);
    float4 _250 = float4(_249.x, _249.y, _249.z, _241.w);
    float3 _251 = fast::normalize(select(_223, in.in_var_AXIS1, bool3(_230)));
    _247.w = _251.x;
    _250.w = _251.y;
    float4 _257;
    _257.w = _251.z;
    float2 _264 = _114.xy * ParticleParamsCB.particleParams.tileSize;
    float4 _265 = float4(_264.x, _264.y, _114.x, _114.y);
    float _270 = (_114.z * 255.0) * ParticleParamsCB.particleParams.tileSize.x;
    _265.x = _264.x + fract(_270);
    _265.y = (_264.y + (floor(_270) * ParticleParamsCB.particleParams.tileSize.y)) * ParticleParamsCB.particleParams.textureFrequency;
    float3 _293 = ParticleParamsCB.particleParams.alphaTestMin.xyz + (ParticleParamsCB.particleParams.alphaTestMax.xyz * _222.www);
    float4 _294 = float4(_293.x, _293.y, _293.z, float4(0.0).w);
    float _299 = precise::max(precise::min(_293.z, 1.0 - _293.y), 0.001000000047497451305389404296875);
    _294.z = _299;
    _294.x = _293.x / _299;
    float3 _309 = CBPerViewGlobal.CV_SunColor.xyz * 1.0;
    float _316 = dot(_309, float3(1.0));
    float4 _321 = float4(0.0, 0.0, 0.0, 9.9999997473787516355514526367188e-06) + float4(_309, _316);
    float3 _322 = float3(CBPerViewGlobal.CV_SunLightDir.xyz) * _316;
    float _324 = length(float4(_322.x, _322.y, _322.z, float4(0.0, 0.0, 0.0, 9.9999997473787516355514526367188e-06).w));
    float _327 = _324 * (1.0 / _321.w);
    out.gl_Position = _226 * CBPerViewGlobal.CV_ViewProjMatr;
    out.out_var_TEXCOORD0 = _265;
    out.out_var_TEXCOORD1 = _294;
    out.out_var_TEXCOORD2 = float4(_226.x, _226.y, _226.z, _257.w);
    out.out_var_TEXCOORD3 = _250;
    out.out_var_TEXCOORD4 = _247;
    out.out_var_TEXCOORD5 = _222;
    out.out_var_TEXCOORD6 = float4((_321 * _327).xyz, 1.0);
    out.out_var_TEXCOORD7 = float4((_322.xyz * (1.0 - ParticleParamsCB.particleParams.backLighting)) * (1.0 / _324), (1.0 - _327) * 0.25);
    return out;
}

