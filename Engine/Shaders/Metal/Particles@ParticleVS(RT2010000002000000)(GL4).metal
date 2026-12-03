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

constant float3 _90 = {};
constant float4 _91 = {};

constant spvUnsafeArray<float2, 8> _87 = spvUnsafeArray<float2, 8>({ float2(0.2939999997615814208984375, 0.0), float2(0.70599997043609619140625, 0.0), float2(0.0, 0.2939999997615814208984375), float2(1.0, 0.2939999997615814208984375), float2(0.0, 0.70599997043609619140625), float2(1.0, 0.70599997043609619140625), float2(0.2939999997615814208984375, 1.0), float2(0.70599997043609619140625, 1.0) });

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
    float4 _100 = in.in_var_TEXCOORD.zyxw;
    float4 _118;
    if (in.in_var_TEXCOORD.z != 0.0)
    {
        _118 = float4(_87[gl_VertexIndex].x, _87[gl_VertexIndex].y, in.in_var_TEXCOORD.x, in.in_var_TEXCOORD.w);
    }
    else
    {
        _100.x = float(gl_VertexIndex & 1u);
        _100.y = float(int((gl_VertexIndex & 2u) != 0u));
        _118 = _100;
    }
    float2 _121 = (_118.xy * 2.0) - float2(1.0);
    float2 _125 = _121 * abs(ParticleParamsCB.particleParams.expansion);
    float2 _127 = _121 * fast::clamp(ParticleParamsCB.particleParams.expansion, float2(0.0), float2(1.0));
    float3 _132 = CBPerViewGlobal.CV_WorldViewPosition.xyz - in.in_var_POSITION.xyz;
    float3 _138 = in.in_var_POSITION.xyz + ((in.in_var_AXIS0 * _125.x) + (in.in_var_AXIS1 * _125.y));
    float4 _139 = float4(_138.x, _138.y, _138.z, in.in_var_POSITION.w);
    float3 _140 = CBPerViewGlobal.CV_WorldViewPosition.xyz - _138;
    float3 _141 = cross(in.in_var_AXIS1, in.in_var_AXIS0);
    float3 _146 = _141 * float(int(sign(dot(_140, _141))));
    float4 _226;
    float3 _227;
    float4 _228;
    float4 _229;
    float4 _230;
    if (dot(_127, _127) != 0.0)
    {
        float4 _189;
        float4 _190;
        if (ParticleParamsCB.particleParams.sphericalApproximation != 0.0)
        {
            float _156 = length(in.in_var_AXIS0);
            float _157 = length(in.in_var_AXIS1);
            float _158 = precise::min(_156, _157);
            float3 _167 = (in.in_var_AXIS0 * ((_127.x * _158) / _156)) + (in.in_var_AXIS1 * ((_127.y * _158) / _157));
            float _168 = dot(_167, _167);
            float _171 = _168 / precise::max(_168, dot(_132, _132));
            float3 _180 = _138.xyz + (((_132 * _171) + (_167 * (1.0 - sqrt(1.0 - _171)))) * ParticleParamsCB.particleParams.sphericalApproximation);
            float4 _188;
            _188.w = in.in_var_COLOR.w * mix(1.0, fast::clamp(2.0 - (_171 * 2.5), 0.0, 1.0), ParticleParamsCB.particleParams.sphericalApproximation);
            _189 = _188;
            _190 = float4(_180.x, _180.y, _180.z, in.in_var_POSITION.w);
        }
        else
        {
            _189 = in.in_var_COLOR.zyxw;
            _190 = _139;
        }
        float3 _223;
        float4 _224;
        float4 _225;
        if (ParticleParamsCB.particleParams.curvature != 0.0)
        {
            float3 _200 = (in.in_var_AXIS0 * _127.x) + (in.in_var_AXIS1 * _127.y);
            float3 _205 = (_200 * dot(_140, _140)) - (_140 * dot(_140, _200));
            float3 _211 = mix(_146 * length(_205), _205 * length(_146), float3(ParticleParamsCB.particleParams.curvature));
            float3 _213 = _211.xyz;
            float3 _214 = cross(_146, _213);
            float _215 = dot(_146, _213);
            float3 _218 = (in.in_var_AXIS0 * _215) + cross(_214, in.in_var_AXIS0);
            _223 = (in.in_var_AXIS1 * _215) + cross(_214, in.in_var_AXIS1);
            _224 = float4(_218.x, _218.y, _218.z, float4(0.0).w);
            _225 = float4(_211.x, _211.y, _211.z, float4(0.0).w);
        }
        else
        {
            _223 = _90;
            _224 = float4(0.0);
            _225 = float4(0.0);
        }
        _226 = _189;
        _227 = _223;
        _228 = _224;
        _229 = _225;
        _230 = _190;
    }
    else
    {
        _226 = in.in_var_COLOR.zyxw;
        _227 = _90;
        _228 = float4(0.0);
        _229 = float4(0.0);
        _230 = _139;
    }
    bool _234 = !(ParticleParamsCB.particleParams.curvature != 0.0);
    float4 _245;
    float4 _246;
    if (_234)
    {
        float3 _242;
        if (dot(_146, _132) < 0.0)
        {
            _242 = -_146;
        }
        else
        {
            _242 = _146;
        }
        _245 = float4(in.in_var_AXIS0.x, in.in_var_AXIS0.y, in.in_var_AXIS0.z, _228.w);
        _246 = float4(_242.x, _242.y, _242.z, _229.w);
    }
    else
    {
        _245 = _228;
        _246 = _229;
    }
    float3 _250 = fast::normalize(_246.xyz);
    float4 _251 = float4(_250.x, _250.y, _250.z, _246.w);
    float3 _253 = fast::normalize(_245.xyz);
    float4 _254 = float4(_253.x, _253.y, _253.z, _245.w);
    float3 _255 = fast::normalize(select(_227, in.in_var_AXIS1, bool3(_234)));
    _251.w = _255.x;
    _254.w = _255.y;
    float4 _261;
    _261.w = _255.z;
    float4 _265 = _230 * CBPerViewGlobal.CV_ViewProjMatr;
    float2 _268 = _118.xy * ParticleParamsCB.particleParams.tileSize;
    float4 _269 = float4(_268.x, _268.y, _118.x, _118.y);
    float _274 = (_118.z * 255.0) * ParticleParamsCB.particleParams.tileSize.x;
    _269.x = _268.x + fract(_274);
    _269.y = (_268.y + (floor(_274) * ParticleParamsCB.particleParams.tileSize.y)) * ParticleParamsCB.particleParams.textureFrequency;
    float3 _297 = ParticleParamsCB.particleParams.alphaTestMin.xyz + (ParticleParamsCB.particleParams.alphaTestMax.xyz * _226.www);
    float4 _298 = float4(_297.x, _297.y, _297.z, float4(0.0).w);
    float _303 = precise::max(precise::min(_297.z, 1.0 - _297.y), 0.001000000047497451305389404296875);
    _298.z = _303;
    _298.x = _297.x / _303;
    float3 _313 = CBPerViewGlobal.CV_SunColor.xyz * 1.0;
    float _320 = dot(_313, float3(1.0));
    float4 _325 = float4(0.0, 0.0, 0.0, 9.9999997473787516355514526367188e-06) + float4(_313, _320);
    float3 _326 = float3(CBPerViewGlobal.CV_SunLightDir.xyz) * _320;
    float _328 = length(float4(_326.x, _326.y, _326.z, float4(0.0, 0.0, 0.0, 9.9999997473787516355514526367188e-06).w));
    float _331 = _328 * (1.0 / _325.w);
    out.gl_Position = _265;
    out.out_var_TEXCOORD0 = _269;
    out.out_var_TEXCOORD1 = _298;
    out.out_var_TEXCOORD2 = float4(_230.x, _230.y, _230.z, _261.w);
    out.out_var_TEXCOORD3 = _254;
    out.out_var_TEXCOORD4 = _251;
    out.out_var_TEXCOORD5 = mix(float4(1.0, 1.0, 0.0, 1.0), float4(0.3499999940395355224609375, 0.3499999940395355224609375, 0.3499999940395355224609375, 1.0), float4(fast::clamp(_265.w * 0.00999999977648258209228515625, 0.0, 1.0)));
    out.out_var_TEXCOORD6 = float4((_325 * _331).xyz, 1.0);
    out.out_var_TEXCOORD7 = float4((_326.xyz * (1.0 - ParticleParamsCB.particleParams.backLighting)) * (1.0 / _328), (1.0 - _331) * 0.25);
    return out;
}

