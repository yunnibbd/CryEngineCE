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

constant float3 _87 = {};
constant float4 _88 = {};

constant spvUnsafeArray<float2, 8> _85 = spvUnsafeArray<float2, 8>({ float2(0.2939999997615814208984375, 0.0), float2(0.70599997043609619140625, 0.0), float2(0.0, 0.2939999997615814208984375), float2(1.0, 0.2939999997615814208984375), float2(0.0, 0.70599997043609619140625), float2(1.0, 0.70599997043609619140625), float2(0.2939999997615814208984375, 1.0), float2(0.70599997043609619140625, 1.0) });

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
    float4 _97 = in.in_var_TEXCOORD.zyxw;
    float4 _98 = in.in_var_COLOR.zyxw;
    float4 _115;
    if (in.in_var_TEXCOORD.z != 0.0)
    {
        _115 = float4(_85[gl_VertexIndex].x, _85[gl_VertexIndex].y, in.in_var_TEXCOORD.x, in.in_var_TEXCOORD.w);
    }
    else
    {
        _97.x = float(gl_VertexIndex & 1u);
        _97.y = float(int((gl_VertexIndex & 2u) != 0u));
        _115 = _97;
    }
    float2 _118 = (_115.xy * 2.0) - float2(1.0);
    float2 _122 = _118 * abs(ParticleParamsCB.particleParams.expansion);
    float2 _124 = _118 * fast::clamp(ParticleParamsCB.particleParams.expansion, float2(0.0), float2(1.0));
    float3 _129 = CBPerViewGlobal.CV_WorldViewPosition.xyz - in.in_var_POSITION.xyz;
    float3 _135 = in.in_var_POSITION.xyz + ((in.in_var_AXIS0 * _122.x) + (in.in_var_AXIS1 * _122.y));
    float4 _136 = float4(_135.x, _135.y, _135.z, in.in_var_POSITION.w);
    float3 _137 = CBPerViewGlobal.CV_WorldViewPosition.xyz - _135;
    float3 _138 = cross(in.in_var_AXIS1, in.in_var_AXIS0);
    float3 _143 = _138 * float(int(sign(dot(_137, _138))));
    float4 _223;
    float3 _224;
    float4 _225;
    float4 _226;
    float4 _227;
    if (dot(_124, _124) != 0.0)
    {
        float4 _186;
        float4 _187;
        if (ParticleParamsCB.particleParams.sphericalApproximation != 0.0)
        {
            float _153 = length(in.in_var_AXIS0);
            float _154 = length(in.in_var_AXIS1);
            float _155 = precise::min(_153, _154);
            float3 _164 = (in.in_var_AXIS0 * ((_124.x * _155) / _153)) + (in.in_var_AXIS1 * ((_124.y * _155) / _154));
            float _165 = dot(_164, _164);
            float _168 = _165 / precise::max(_165, dot(_129, _129));
            float3 _177 = _135.xyz + (((_129 * _168) + (_164 * (1.0 - sqrt(1.0 - _168)))) * ParticleParamsCB.particleParams.sphericalApproximation);
            float4 _185 = _98;
            _185.w = in.in_var_COLOR.w * mix(1.0, fast::clamp(2.0 - (_168 * 2.5), 0.0, 1.0), ParticleParamsCB.particleParams.sphericalApproximation);
            _186 = _185;
            _187 = float4(_177.x, _177.y, _177.z, in.in_var_POSITION.w);
        }
        else
        {
            _186 = _98;
            _187 = _136;
        }
        float3 _220;
        float4 _221;
        float4 _222;
        if (ParticleParamsCB.particleParams.curvature != 0.0)
        {
            float3 _197 = (in.in_var_AXIS0 * _124.x) + (in.in_var_AXIS1 * _124.y);
            float3 _202 = (_197 * dot(_137, _137)) - (_137 * dot(_137, _197));
            float3 _208 = mix(_143 * length(_202), _202 * length(_143), float3(ParticleParamsCB.particleParams.curvature));
            float3 _210 = _208.xyz;
            float3 _211 = cross(_143, _210);
            float _212 = dot(_143, _210);
            float3 _215 = (in.in_var_AXIS0 * _212) + cross(_211, in.in_var_AXIS0);
            _220 = (in.in_var_AXIS1 * _212) + cross(_211, in.in_var_AXIS1);
            _221 = float4(_215.x, _215.y, _215.z, float4(0.0).w);
            _222 = float4(_208.x, _208.y, _208.z, float4(0.0).w);
        }
        else
        {
            _220 = _87;
            _221 = float4(0.0);
            _222 = float4(0.0);
        }
        _223 = _186;
        _224 = _220;
        _225 = _221;
        _226 = _222;
        _227 = _187;
    }
    else
    {
        _223 = _98;
        _224 = _87;
        _225 = float4(0.0);
        _226 = float4(0.0);
        _227 = _136;
    }
    bool _231 = !(ParticleParamsCB.particleParams.curvature != 0.0);
    float4 _242;
    float4 _243;
    if (_231)
    {
        float3 _239;
        if (dot(_143, _129) < 0.0)
        {
            _239 = -_143;
        }
        else
        {
            _239 = _143;
        }
        _242 = float4(in.in_var_AXIS0.x, in.in_var_AXIS0.y, in.in_var_AXIS0.z, _225.w);
        _243 = float4(_239.x, _239.y, _239.z, _226.w);
    }
    else
    {
        _242 = _225;
        _243 = _226;
    }
    float3 _247 = fast::normalize(_243.xyz);
    float4 _248 = float4(_247.x, _247.y, _247.z, _243.w);
    float3 _250 = fast::normalize(_242.xyz);
    float4 _251 = float4(_250.x, _250.y, _250.z, _242.w);
    float3 _252 = fast::normalize(select(_224, in.in_var_AXIS1, bool3(_231)));
    _248.w = _252.x;
    _251.w = _252.y;
    float4 _258;
    _258.w = _252.z;
    float3 _268 = _227.xyz - float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
    float2 _275 = _115.xy * ParticleParamsCB.particleParams.tileSize;
    float4 _276 = float4(_275.x, _275.y, _115.x, _115.y);
    float _281 = (_115.z * 255.0) * ParticleParamsCB.particleParams.tileSize.x;
    _276.x = _275.x + fract(_281);
    _276.y = (_275.y + (floor(_281) * ParticleParamsCB.particleParams.tileSize.y)) * ParticleParamsCB.particleParams.textureFrequency;
    float3 _304 = ParticleParamsCB.particleParams.alphaTestMin.xyz + (ParticleParamsCB.particleParams.alphaTestMax.xyz * _223.www);
    float4 _305 = float4(_304.x, _304.y, _304.z, float4(0.0).w);
    float _310 = precise::max(precise::min(_304.z, 1.0 - _304.y), 0.001000000047497451305389404296875);
    _305.z = _310;
    _305.x = _304.x / _310;
    float3 _320 = CBPerViewGlobal.CV_SunColor.xyz * 1.0;
    float _327 = dot(_320, float3(1.0));
    float4 _332 = float4(0.0, 0.0, 0.0, 9.9999997473787516355514526367188e-06) + float4(_320, _327);
    float3 _333 = float3(CBPerViewGlobal.CV_SunLightDir.xyz) * _327;
    float _335 = length(float4(_333.x, _333.y, _333.z, float4(0.0, 0.0, 0.0, 9.9999997473787516355514526367188e-06).w));
    float _338 = _335 * (1.0 / _332.w);
    out.gl_Position = float4(_268.x, _268.y, _268.z, _227.w) * CBPerViewGlobal.CV_ViewProjNearestMatr;
    out.out_var_TEXCOORD0 = _276;
    out.out_var_TEXCOORD1 = _305;
    out.out_var_TEXCOORD2 = float4(_227.x, _227.y, _227.z, _258.w);
    out.out_var_TEXCOORD3 = _251;
    out.out_var_TEXCOORD4 = _248;
    out.out_var_TEXCOORD5 = _223;
    out.out_var_TEXCOORD6 = float4((_332 * _338).xyz, 1.0);
    out.out_var_TEXCOORD7 = float4((_333.xyz * (1.0 - ParticleParamsCB.particleParams.backLighting)) * (1.0 / _335), (1.0 - _338) * 0.25);
    return out;
}

