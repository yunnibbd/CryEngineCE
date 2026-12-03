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

struct anon_cbFog
{
    float4 vfParams;
    float4 vfRampParams;
    float4 vfSunDir;
    packed_float3 vfColGradBase;
    float padding0;
    packed_float3 vfColGradDelta;
    float padding1;
    float4 vfColGradParams;
    float4 vfColGradRadial;
    float4 vfShadowDarkening;
    float4 vfShadowDarkeningSunAmb;
};

struct anon_cbVoxelFog
{
    float4 vfSamplingParams;
    float4 vfDistributionParams;
    float4 vfScatteringParams;
    float4 vfScatteringBlendParams;
    float4 vfScatteringColor;
    float4 vfScatteringSecondaryColor;
    float4 vfHeightDensityParams;
    float4 vfHeightDensityRampParams;
    float4 vfDistanceParams;
    float4 vfGlobalEnvProbeParams0;
    float4 vfGlobalEnvProbeParams1;
};

struct anon_cbShadowSampling
{
    float4x4 TexGen0;
    float4x4 TexGen1;
    float4x4 TexGen2;
    float4x4 TexGen3;
    float4 vInvShadowMapSize;
    float4 fDepthTestBias;
    float4 fOneDivFarDist;
    float4 fKernelRadius;
    float4 CloudShadowParams;
    float4 CloudShadowAnimParams;
    float4 irreg_kernel_2d[8];
};

struct anon_cbClouds
{
    float4 CloudShadingColorSun;
    float4 CloudShadingColorSky;
};

struct anon_cbSVOGI
{
    float4 IntegrationMode;
};

struct type_CBPerPassForward
{
    anon_cbFog cbFog;
    anon_cbVoxelFog cbVoxelFog;
    anon_cbShadowSampling cbShadowSampling;
    anon_cbClouds cbClouds;
    anon_cbSVOGI cbSVOGI;
};

constant float3 _103 = {};
constant float4 _104 = {};

constant spvUnsafeArray<float2, 8> _101 = spvUnsafeArray<float2, 8>({ float2(0.2939999997615814208984375, 0.0), float2(0.70599997043609619140625, 0.0), float2(0.0, 0.2939999997615814208984375), float2(1.0, 0.2939999997615814208984375), float2(0.0, 0.70599997043609619140625), float2(1.0, 0.70599997043609619140625), float2(0.2939999997615814208984375, 1.0), float2(0.70599997043609619140625, 1.0) });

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
    float4 out_var_TEXCOORD8 [[user(locn8)]];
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

vertex ParticleVS_out ParticleVS(ParticleVS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], constant type_ParticleParamsCB& ParticleParamsCB [[buffer(1)]], constant type_CBPerPassForward& CBPerPassForward [[buffer(2)]], uint gl_VertexIndex [[vertex_id]])
{
    ParticleVS_out out = {};
    float4 _107 = in.in_var_POSITION;
    float4 _113 = in.in_var_TEXCOORD.zyxw;
    float4 _114 = in.in_var_COLOR.zyxw;
    float3 _119 = (in.in_var_AXIS0 + in.in_var_AXIS1) * (0.5 * ParticleParamsCB.particleParams.softnessMultiplier);
    float _120 = dot(_119, _119);
    _107.w = 3.4028234663852885981170418348452e+38;
    float4 _127;
    if (_120 > 0.0)
    {
        float4 _126 = _107;
        _126.w = 1.0 / _120;
        _127 = _126;
    }
    else
    {
        _127 = _107;
    }
    float4 _144;
    if (in.in_var_TEXCOORD.z != 0.0)
    {
        _144 = float4(_101[gl_VertexIndex].x, _101[gl_VertexIndex].y, in.in_var_TEXCOORD.x, in.in_var_TEXCOORD.w);
    }
    else
    {
        _113.x = float(gl_VertexIndex & 1u);
        _113.y = float(int((gl_VertexIndex & 2u) != 0u));
        _144 = _113;
    }
    float4 _146 = _127;
    _146.w = 1.0;
    float2 _149 = (_144.xy * 2.0) - float2(1.0);
    float2 _153 = _149 * abs(ParticleParamsCB.particleParams.expansion);
    float2 _155 = _149 * fast::clamp(ParticleParamsCB.particleParams.expansion, float2(0.0), float2(1.0));
    float3 _160 = CBPerViewGlobal.CV_WorldViewPosition.xyz - _146.xyz;
    float3 _166 = _146.xyz + ((in.in_var_AXIS0 * _153.x) + (in.in_var_AXIS1 * _153.y));
    float4 _167 = float4(_166.x, _166.y, _166.z, _146.w);
    float3 _168 = CBPerViewGlobal.CV_WorldViewPosition.xyz - _166;
    float3 _169 = cross(in.in_var_AXIS1, in.in_var_AXIS0);
    float3 _174 = _169 * float(int(sign(dot(_168, _169))));
    float4 _254;
    float4 _255;
    float3 _256;
    float4 _257;
    float4 _258;
    if (dot(_155, _155) != 0.0)
    {
        float4 _217;
        float4 _218;
        if (ParticleParamsCB.particleParams.sphericalApproximation != 0.0)
        {
            float _184 = length(in.in_var_AXIS0);
            float _185 = length(in.in_var_AXIS1);
            float _186 = precise::min(_184, _185);
            float3 _195 = (in.in_var_AXIS0 * ((_155.x * _186) / _184)) + (in.in_var_AXIS1 * ((_155.y * _186) / _185));
            float _196 = dot(_195, _195);
            float _199 = _196 / precise::max(_196, dot(_160, _160));
            float3 _208 = _166.xyz + (((_160 * _199) + (_195 * (1.0 - sqrt(1.0 - _199)))) * ParticleParamsCB.particleParams.sphericalApproximation);
            float4 _216 = _114;
            _216.w = in.in_var_COLOR.w * mix(1.0, fast::clamp(2.0 - (_199 * 2.5), 0.0, 1.0), ParticleParamsCB.particleParams.sphericalApproximation);
            _217 = _216;
            _218 = float4(_208.x, _208.y, _208.z, _146.w);
        }
        else
        {
            _217 = _114;
            _218 = _167;
        }
        float3 _251;
        float4 _252;
        float4 _253;
        if (ParticleParamsCB.particleParams.curvature != 0.0)
        {
            float3 _228 = (in.in_var_AXIS0 * _155.x) + (in.in_var_AXIS1 * _155.y);
            float3 _233 = (_228 * dot(_168, _168)) - (_168 * dot(_168, _228));
            float3 _239 = mix(_174 * length(_233), _233 * length(_174), float3(ParticleParamsCB.particleParams.curvature));
            float3 _241 = _239.xyz;
            float3 _242 = cross(_174, _241);
            float _243 = dot(_174, _241);
            float3 _246 = (in.in_var_AXIS0 * _243) + cross(_242, in.in_var_AXIS0);
            _251 = (in.in_var_AXIS1 * _243) + cross(_242, in.in_var_AXIS1);
            _252 = float4(_246.x, _246.y, _246.z, float4(0.0).w);
            _253 = float4(_239.x, _239.y, _239.z, float4(0.0).w);
        }
        else
        {
            _251 = _103;
            _252 = float4(0.0);
            _253 = float4(0.0);
        }
        _254 = _217;
        _255 = _218;
        _256 = _251;
        _257 = _252;
        _258 = _253;
    }
    else
    {
        _254 = _114;
        _255 = _167;
        _256 = _103;
        _257 = float4(0.0);
        _258 = float4(0.0);
    }
    bool _262 = !(ParticleParamsCB.particleParams.curvature != 0.0);
    float4 _273;
    float4 _274;
    if (_262)
    {
        float3 _270;
        if (dot(_174, _160) < 0.0)
        {
            _270 = -_174;
        }
        else
        {
            _270 = _174;
        }
        _273 = float4(in.in_var_AXIS0.x, in.in_var_AXIS0.y, in.in_var_AXIS0.z, _257.w);
        _274 = float4(_270.x, _270.y, _270.z, _258.w);
    }
    else
    {
        _273 = _257;
        _274 = _258;
    }
    float3 _278 = fast::normalize(_274.xyz);
    float4 _279 = float4(_278.x, _278.y, _278.z, _274.w);
    float3 _281 = fast::normalize(_273.xyz);
    float4 _282 = float4(_281.x, _281.y, _281.z, _273.w);
    float3 _283 = fast::normalize(select(_256, in.in_var_AXIS1, bool3(_262)));
    _279.w = _283.x;
    _282.w = _283.y;
    float4 _289;
    _289.w = _283.z;
    float2 _296 = _144.xy * ParticleParamsCB.particleParams.tileSize;
    float4 _297 = float4(_296.x, _296.y, _144.x, _144.y);
    float _302 = (_144.z * 255.0) * ParticleParamsCB.particleParams.tileSize.x;
    _297.x = _296.x + fract(_302);
    _297.y = (_296.y + (floor(_302) * ParticleParamsCB.particleParams.tileSize.y)) * ParticleParamsCB.particleParams.textureFrequency;
    float3 _325 = ParticleParamsCB.particleParams.alphaTestMin.xyz + (ParticleParamsCB.particleParams.alphaTestMax.xyz * _254.www);
    float4 _326 = float4(_325.x, _325.y, _325.z, float4(0.0).w);
    float _331 = precise::max(precise::min(_325.z, 1.0 - _325.y), 0.001000000047497451305389404296875);
    _326.z = _331;
    _326.x = _325.x / _331;
    float3 _341 = CBPerViewGlobal.CV_SunColor.xyz * 1.0;
    float _348 = dot(_341, float3(1.0));
    float4 _353 = float4(0.0, 0.0, 0.0, 9.9999997473787516355514526367188e-06) + float4(_341, _348);
    float3 _354 = float3(CBPerViewGlobal.CV_SunLightDir.xyz) * _348;
    float _356 = length(float4(_354.x, _354.y, _354.z, float4(0.0, 0.0, 0.0, 9.9999997473787516355514526367188e-06).w));
    float _359 = _356 * (1.0 / _353.w);
    _326.w = _127.w;
    float3 _385 = _255.xyz - float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
    float _419 = CBPerPassForward.cbFog.vfParams.x * _385.z;
    float _429;
    if (abs(_419) > 0.00999999977648258209228515625)
    {
        _429 = (exp(_419 + CBPerPassForward.cbFog.vfParams.z) - CBPerPassForward.cbFog.vfParams.w) / _419;
    }
    else
    {
        _429 = CBPerPassForward.cbFog.vfParams.w;
    }
    float _430 = length(_385);
    float _440 = fast::clamp((_430 * CBPerPassForward.cbFog.vfRampParams.x) + CBPerPassForward.cbFog.vfRampParams.y, 0.0, 1.0);
    float _454 = fast::clamp((_255.z * CBPerPassForward.cbFog.vfColGradParams.x) + CBPerPassForward.cbFog.vfColGradParams.y, 0.0, 1.0);
    out.gl_Position = _255 * CBPerViewGlobal.CV_ViewProjMatr;
    out.out_var_TEXCOORD0 = _297;
    out.out_var_TEXCOORD1 = _326;
    out.out_var_TEXCOORD2 = float4(_255.x, _255.y, _255.z, _289.w);
    out.out_var_TEXCOORD3 = _282;
    out.out_var_TEXCOORD4 = float4(((float3(CBPerPassForward.cbFog.vfColGradBase) + (float3(CBPerPassForward.cbFog.vfColGradDelta) * (_454 * (2.0 - _454)))) * 1.0) + ((CBPerPassForward.cbFog.vfColGradRadial.xyz * (powr(fast::clamp(_430 * CBPerPassForward.cbFog.vfColGradRadial.w, 0.0, 1.0), CBPerPassForward.cbFog.vfColGradParams.w) * exp2((dot(fast::normalize(_385), CBPerPassForward.cbFog.vfSunDir.xyz) * (-CBPerPassForward.cbFog.vfColGradParams.z)) + CBPerPassForward.cbFog.vfColGradParams.z))) * 1.0), precise::max(1.0 - ((1.0 - fast::clamp(exp2(-(_429 * (_430 * CBPerPassForward.cbFog.vfParams.y))), 0.0, 1.0)) * (((_440 * (2.0 - _440)) * CBPerPassForward.cbFog.vfRampParams.z) + CBPerPassForward.cbFog.vfRampParams.w)), CBPerPassForward.cbFog.vfSunDir.w));
    out.out_var_TEXCOORD5 = _279;
    out.out_var_TEXCOORD6 = _254;
    out.out_var_TEXCOORD7 = float4((_353 * _359).xyz, 1.0);
    out.out_var_TEXCOORD8 = float4((_354.xyz * (1.0 - ParticleParamsCB.particleParams.backLighting)) * (1.0 / _356), (1.0 - _359) * 0.25);
    return out;
}

