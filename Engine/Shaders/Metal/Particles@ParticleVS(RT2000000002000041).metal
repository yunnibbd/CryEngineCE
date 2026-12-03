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

constant float3 _101 = {};
constant float4 _102 = {};

constant spvUnsafeArray<float2, 8> _99 = spvUnsafeArray<float2, 8>({ float2(0.2939999997615814208984375, 0.0), float2(0.70599997043609619140625, 0.0), float2(0.0, 0.2939999997615814208984375), float2(1.0, 0.2939999997615814208984375), float2(0.0, 0.70599997043609619140625), float2(1.0, 0.70599997043609619140625), float2(0.2939999997615814208984375, 1.0), float2(0.70599997043609619140625, 1.0) });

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
    float4 _111 = in.in_var_TEXCOORD.zyxw;
    float4 _112 = in.in_var_COLOR.zyxw;
    float4 _129;
    if (in.in_var_TEXCOORD.z != 0.0)
    {
        _129 = float4(_99[gl_VertexIndex].x, _99[gl_VertexIndex].y, in.in_var_TEXCOORD.x, in.in_var_TEXCOORD.w);
    }
    else
    {
        _111.x = float(gl_VertexIndex & 1u);
        _111.y = float(int((gl_VertexIndex & 2u) != 0u));
        _129 = _111;
    }
    float2 _132 = (_129.xy * 2.0) - float2(1.0);
    float2 _136 = _132 * abs(ParticleParamsCB.particleParams.expansion);
    float2 _138 = _132 * fast::clamp(ParticleParamsCB.particleParams.expansion, float2(0.0), float2(1.0));
    float3 _143 = CBPerViewGlobal.CV_WorldViewPosition.xyz - in.in_var_POSITION.xyz;
    float3 _149 = in.in_var_POSITION.xyz + ((in.in_var_AXIS0 * _136.x) + (in.in_var_AXIS1 * _136.y));
    float4 _150 = float4(_149.x, _149.y, _149.z, in.in_var_POSITION.w);
    float3 _151 = CBPerViewGlobal.CV_WorldViewPosition.xyz - _149;
    float3 _152 = cross(in.in_var_AXIS1, in.in_var_AXIS0);
    float3 _157 = _152 * float(int(sign(dot(_151, _152))));
    float4 _237;
    float3 _238;
    float4 _239;
    float4 _240;
    float4 _241;
    if (dot(_138, _138) != 0.0)
    {
        float4 _200;
        float4 _201;
        if (ParticleParamsCB.particleParams.sphericalApproximation != 0.0)
        {
            float _167 = length(in.in_var_AXIS0);
            float _168 = length(in.in_var_AXIS1);
            float _169 = precise::min(_167, _168);
            float3 _178 = (in.in_var_AXIS0 * ((_138.x * _169) / _167)) + (in.in_var_AXIS1 * ((_138.y * _169) / _168));
            float _179 = dot(_178, _178);
            float _182 = _179 / precise::max(_179, dot(_143, _143));
            float3 _191 = _149.xyz + (((_143 * _182) + (_178 * (1.0 - sqrt(1.0 - _182)))) * ParticleParamsCB.particleParams.sphericalApproximation);
            float4 _199 = _112;
            _199.w = in.in_var_COLOR.w * mix(1.0, fast::clamp(2.0 - (_182 * 2.5), 0.0, 1.0), ParticleParamsCB.particleParams.sphericalApproximation);
            _200 = _199;
            _201 = float4(_191.x, _191.y, _191.z, in.in_var_POSITION.w);
        }
        else
        {
            _200 = _112;
            _201 = _150;
        }
        float3 _234;
        float4 _235;
        float4 _236;
        if (ParticleParamsCB.particleParams.curvature != 0.0)
        {
            float3 _211 = (in.in_var_AXIS0 * _138.x) + (in.in_var_AXIS1 * _138.y);
            float3 _216 = (_211 * dot(_151, _151)) - (_151 * dot(_151, _211));
            float3 _222 = mix(_157 * length(_216), _216 * length(_157), float3(ParticleParamsCB.particleParams.curvature));
            float3 _224 = _222.xyz;
            float3 _225 = cross(_157, _224);
            float _226 = dot(_157, _224);
            float3 _229 = (in.in_var_AXIS0 * _226) + cross(_225, in.in_var_AXIS0);
            _234 = (in.in_var_AXIS1 * _226) + cross(_225, in.in_var_AXIS1);
            _235 = float4(_229.x, _229.y, _229.z, float4(0.0).w);
            _236 = float4(_222.x, _222.y, _222.z, float4(0.0).w);
        }
        else
        {
            _234 = _101;
            _235 = float4(0.0);
            _236 = float4(0.0);
        }
        _237 = _200;
        _238 = _234;
        _239 = _235;
        _240 = _236;
        _241 = _201;
    }
    else
    {
        _237 = _112;
        _238 = _101;
        _239 = float4(0.0);
        _240 = float4(0.0);
        _241 = _150;
    }
    bool _245 = !(ParticleParamsCB.particleParams.curvature != 0.0);
    float4 _256;
    float4 _257;
    if (_245)
    {
        float3 _253;
        if (dot(_157, _143) < 0.0)
        {
            _253 = -_157;
        }
        else
        {
            _253 = _157;
        }
        _256 = float4(in.in_var_AXIS0.x, in.in_var_AXIS0.y, in.in_var_AXIS0.z, _239.w);
        _257 = float4(_253.x, _253.y, _253.z, _240.w);
    }
    else
    {
        _256 = _239;
        _257 = _240;
    }
    float3 _261 = fast::normalize(_257.xyz);
    float4 _262 = float4(_261.x, _261.y, _261.z, _257.w);
    float3 _264 = fast::normalize(_256.xyz);
    float4 _265 = float4(_264.x, _264.y, _264.z, _256.w);
    float3 _266 = fast::normalize(select(_238, in.in_var_AXIS1, bool3(_245)));
    _262.w = _266.x;
    _265.w = _266.y;
    float4 _272;
    _272.w = _266.z;
    float3 _282 = _241.xyz - float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
    float2 _289 = _129.xy * ParticleParamsCB.particleParams.tileSize;
    float4 _290 = float4(_289.x, _289.y, _129.x, _129.y);
    float _295 = (_129.z * 255.0) * ParticleParamsCB.particleParams.tileSize.x;
    _290.x = _289.x + fract(_295);
    _290.y = (_289.y + (floor(_295) * ParticleParamsCB.particleParams.tileSize.y)) * ParticleParamsCB.particleParams.textureFrequency;
    float3 _318 = ParticleParamsCB.particleParams.alphaTestMin.xyz + (ParticleParamsCB.particleParams.alphaTestMax.xyz * _237.www);
    float4 _319 = float4(_318.x, _318.y, _318.z, float4(0.0).w);
    float _324 = precise::max(precise::min(_318.z, 1.0 - _318.y), 0.001000000047497451305389404296875);
    _319.z = _324;
    _319.x = _318.x / _324;
    float3 _334 = CBPerViewGlobal.CV_SunColor.xyz * 1.0;
    float _341 = dot(_334, float3(1.0));
    float4 _346 = float4(0.0, 0.0, 0.0, 9.9999997473787516355514526367188e-06) + float4(_334, _341);
    float3 _347 = float3(CBPerViewGlobal.CV_SunLightDir.xyz) * _341;
    float _349 = length(float4(_347.x, _347.y, _347.z, float4(0.0, 0.0, 0.0, 9.9999997473787516355514526367188e-06).w));
    float _352 = _349 * (1.0 / _346.w);
    float _402 = CBPerPassForward.cbFog.vfParams.x * _282.z;
    float _412;
    if (abs(_402) > 0.00999999977648258209228515625)
    {
        _412 = (exp(_402 + CBPerPassForward.cbFog.vfParams.z) - CBPerPassForward.cbFog.vfParams.w) / _402;
    }
    else
    {
        _412 = CBPerPassForward.cbFog.vfParams.w;
    }
    float _413 = length(_282);
    float _423 = fast::clamp((_413 * CBPerPassForward.cbFog.vfRampParams.x) + CBPerPassForward.cbFog.vfRampParams.y, 0.0, 1.0);
    float _437 = fast::clamp((_241.z * CBPerPassForward.cbFog.vfColGradParams.x) + CBPerPassForward.cbFog.vfColGradParams.y, 0.0, 1.0);
    out.gl_Position = float4(_282.x, _282.y, _282.z, _241.w) * CBPerViewGlobal.CV_ViewProjNearestMatr;
    out.out_var_TEXCOORD0 = _290;
    out.out_var_TEXCOORD1 = _319;
    out.out_var_TEXCOORD2 = float4(_241.x, _241.y, _241.z, _272.w);
    out.out_var_TEXCOORD3 = _265;
    out.out_var_TEXCOORD4 = float4(((float3(CBPerPassForward.cbFog.vfColGradBase) + (float3(CBPerPassForward.cbFog.vfColGradDelta) * (_437 * (2.0 - _437)))) * 1.0) + ((CBPerPassForward.cbFog.vfColGradRadial.xyz * (powr(fast::clamp(_413 * CBPerPassForward.cbFog.vfColGradRadial.w, 0.0, 1.0), CBPerPassForward.cbFog.vfColGradParams.w) * exp2((dot(fast::normalize(_282), CBPerPassForward.cbFog.vfSunDir.xyz) * (-CBPerPassForward.cbFog.vfColGradParams.z)) + CBPerPassForward.cbFog.vfColGradParams.z))) * 1.0), precise::max(1.0 - ((1.0 - fast::clamp(exp2(-(_412 * (_413 * CBPerPassForward.cbFog.vfParams.y))), 0.0, 1.0)) * (((_423 * (2.0 - _423)) * CBPerPassForward.cbFog.vfRampParams.z) + CBPerPassForward.cbFog.vfRampParams.w)), CBPerPassForward.cbFog.vfSunDir.w));
    out.out_var_TEXCOORD5 = _262;
    out.out_var_TEXCOORD6 = _237;
    out.out_var_TEXCOORD7 = float4((_346 * _352).xyz, 1.0);
    out.out_var_TEXCOORD8 = float4((_347.xyz * (1.0 - ParticleParamsCB.particleParams.backLighting)) * (1.0 / _349), (1.0 - _352) * 0.25);
    return out;
}

