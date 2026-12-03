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

constant float3 _91 = {};
constant float4 _92 = {};

constant spvUnsafeArray<float2, 8> _88 = spvUnsafeArray<float2, 8>({ float2(0.2939999997615814208984375, 0.0), float2(0.70599997043609619140625, 0.0), float2(0.0, 0.2939999997615814208984375), float2(1.0, 0.2939999997615814208984375), float2(0.0, 0.70599997043609619140625), float2(1.0, 0.70599997043609619140625), float2(0.2939999997615814208984375, 1.0), float2(0.70599997043609619140625, 1.0) });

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
    float4 _101 = in.in_var_TEXCOORD.zyxw;
    float4 _119;
    if (in.in_var_TEXCOORD.z != 0.0)
    {
        _119 = float4(_88[gl_VertexIndex].x, _88[gl_VertexIndex].y, in.in_var_TEXCOORD.x, in.in_var_TEXCOORD.w);
    }
    else
    {
        _101.x = float(gl_VertexIndex & 1u);
        _101.y = float(int((gl_VertexIndex & 2u) != 0u));
        _119 = _101;
    }
    float2 _122 = (_119.xy * 2.0) - float2(1.0);
    float2 _126 = _122 * abs(ParticleParamsCB.particleParams.expansion);
    float2 _128 = _122 * fast::clamp(ParticleParamsCB.particleParams.expansion, float2(0.0), float2(1.0));
    float3 _133 = CBPerViewGlobal.CV_WorldViewPosition.xyz - in.in_var_POSITION.xyz;
    float3 _139 = in.in_var_POSITION.xyz + ((in.in_var_AXIS0 * _126.x) + (in.in_var_AXIS1 * _126.y));
    float4 _140 = float4(_139.x, _139.y, _139.z, in.in_var_POSITION.w);
    float3 _141 = CBPerViewGlobal.CV_WorldViewPosition.xyz - _139;
    float3 _142 = cross(in.in_var_AXIS1, in.in_var_AXIS0);
    float3 _147 = _142 * float(int(sign(dot(_141, _142))));
    float4 _227;
    float3 _228;
    float4 _229;
    float4 _230;
    float4 _231;
    if (dot(_128, _128) != 0.0)
    {
        float4 _190;
        float4 _191;
        if (ParticleParamsCB.particleParams.sphericalApproximation != 0.0)
        {
            float _157 = length(in.in_var_AXIS0);
            float _158 = length(in.in_var_AXIS1);
            float _159 = precise::min(_157, _158);
            float3 _168 = (in.in_var_AXIS0 * ((_128.x * _159) / _157)) + (in.in_var_AXIS1 * ((_128.y * _159) / _158));
            float _169 = dot(_168, _168);
            float _172 = _169 / precise::max(_169, dot(_133, _133));
            float3 _181 = _139.xyz + (((_133 * _172) + (_168 * (1.0 - sqrt(1.0 - _172)))) * ParticleParamsCB.particleParams.sphericalApproximation);
            float4 _189;
            _189.w = in.in_var_COLOR.w * mix(1.0, fast::clamp(2.0 - (_172 * 2.5), 0.0, 1.0), ParticleParamsCB.particleParams.sphericalApproximation);
            _190 = _189;
            _191 = float4(_181.x, _181.y, _181.z, in.in_var_POSITION.w);
        }
        else
        {
            _190 = in.in_var_COLOR.zyxw;
            _191 = _140;
        }
        float3 _224;
        float4 _225;
        float4 _226;
        if (ParticleParamsCB.particleParams.curvature != 0.0)
        {
            float3 _201 = (in.in_var_AXIS0 * _128.x) + (in.in_var_AXIS1 * _128.y);
            float3 _206 = (_201 * dot(_141, _141)) - (_141 * dot(_141, _201));
            float3 _212 = mix(_147 * length(_206), _206 * length(_147), float3(ParticleParamsCB.particleParams.curvature));
            float3 _214 = _212.xyz;
            float3 _215 = cross(_147, _214);
            float _216 = dot(_147, _214);
            float3 _219 = (in.in_var_AXIS0 * _216) + cross(_215, in.in_var_AXIS0);
            _224 = (in.in_var_AXIS1 * _216) + cross(_215, in.in_var_AXIS1);
            _225 = float4(_219.x, _219.y, _219.z, float4(0.0).w);
            _226 = float4(_212.x, _212.y, _212.z, float4(0.0).w);
        }
        else
        {
            _224 = _91;
            _225 = float4(0.0);
            _226 = float4(0.0);
        }
        _227 = _190;
        _228 = _224;
        _229 = _225;
        _230 = _226;
        _231 = _191;
    }
    else
    {
        _227 = in.in_var_COLOR.zyxw;
        _228 = _91;
        _229 = float4(0.0);
        _230 = float4(0.0);
        _231 = _140;
    }
    bool _235 = !(ParticleParamsCB.particleParams.curvature != 0.0);
    float4 _246;
    float4 _247;
    if (_235)
    {
        float3 _243;
        if (dot(_147, _133) < 0.0)
        {
            _243 = -_147;
        }
        else
        {
            _243 = _147;
        }
        _246 = float4(in.in_var_AXIS0.x, in.in_var_AXIS0.y, in.in_var_AXIS0.z, _229.w);
        _247 = float4(_243.x, _243.y, _243.z, _230.w);
    }
    else
    {
        _246 = _229;
        _247 = _230;
    }
    float3 _251 = fast::normalize(_247.xyz);
    float4 _252 = float4(_251.x, _251.y, _251.z, _247.w);
    float3 _254 = fast::normalize(_246.xyz);
    float4 _255 = float4(_254.x, _254.y, _254.z, _246.w);
    float3 _256 = fast::normalize(select(_228, in.in_var_AXIS1, bool3(_235)));
    _252.w = _256.x;
    _255.w = _256.y;
    float4 _262;
    _262.w = _256.z;
    float3 _272 = _231.xyz - float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
    float4 _276 = float4(_272.x, _272.y, _272.z, _231.w) * CBPerViewGlobal.CV_ViewProjNearestMatr;
    float2 _279 = _119.xy * ParticleParamsCB.particleParams.tileSize;
    float4 _280 = float4(_279.x, _279.y, _119.x, _119.y);
    float _285 = (_119.z * 255.0) * ParticleParamsCB.particleParams.tileSize.x;
    _280.x = _279.x + fract(_285);
    _280.y = (_279.y + (floor(_285) * ParticleParamsCB.particleParams.tileSize.y)) * ParticleParamsCB.particleParams.textureFrequency;
    float3 _308 = ParticleParamsCB.particleParams.alphaTestMin.xyz + (ParticleParamsCB.particleParams.alphaTestMax.xyz * _227.www);
    float4 _309 = float4(_308.x, _308.y, _308.z, float4(0.0).w);
    float _314 = precise::max(precise::min(_308.z, 1.0 - _308.y), 0.001000000047497451305389404296875);
    _309.z = _314;
    _309.x = _308.x / _314;
    float3 _324 = CBPerViewGlobal.CV_SunColor.xyz * 1.0;
    float _331 = dot(_324, float3(1.0));
    float4 _336 = float4(0.0, 0.0, 0.0, 9.9999997473787516355514526367188e-06) + float4(_324, _331);
    float3 _337 = float3(CBPerViewGlobal.CV_SunLightDir.xyz) * _331;
    float _339 = length(float4(_337.x, _337.y, _337.z, float4(0.0, 0.0, 0.0, 9.9999997473787516355514526367188e-06).w));
    float _342 = _339 * (1.0 / _336.w);
    out.gl_Position = _276;
    out.out_var_TEXCOORD0 = _280;
    out.out_var_TEXCOORD1 = _309;
    out.out_var_TEXCOORD2 = float4(_231.x, _231.y, _231.z, _262.w);
    out.out_var_TEXCOORD3 = _255;
    out.out_var_TEXCOORD4 = _252;
    out.out_var_TEXCOORD5 = mix(float4(1.0, 1.0, 0.0, 1.0), float4(0.3499999940395355224609375, 0.3499999940395355224609375, 0.3499999940395355224609375, 1.0), float4(fast::clamp(_276.w * 0.00999999977648258209228515625, 0.0, 1.0)));
    out.out_var_TEXCOORD6 = float4((_336 * _342).xyz, 1.0);
    out.out_var_TEXCOORD7 = float4((_337.xyz * (1.0 - ParticleParamsCB.particleParams.backLighting)) * (1.0 / _339), (1.0 - _342) * 0.25);
    return out;
}

