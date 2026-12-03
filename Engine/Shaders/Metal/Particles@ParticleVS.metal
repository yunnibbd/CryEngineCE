#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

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

constant float3 _87 = {};
constant float4 _88 = {};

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

vertex ParticleVS_out ParticleVS(ParticleVS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], constant type_ParticleParamsCB& ParticleParamsCB [[buffer(1)]], constant type_CBPerPassForward& CBPerPassForward [[buffer(2)]])
{
    ParticleVS_out out = {};
    float2 _99 = (in.in_var_TEXCOORD.zy * 2.0) - float2(1.0);
    float2 _103 = _99 * abs(ParticleParamsCB.particleParams.expansion);
    float2 _105 = _99 * fast::clamp(ParticleParamsCB.particleParams.expansion, float2(0.0), float2(1.0));
    float3 _110 = CBPerViewGlobal.CV_WorldViewPosition.xyz - in.in_var_POSITION.xyz;
    float3 _116 = in.in_var_POSITION.xyz + ((in.in_var_AXIS0 * _103.x) + (in.in_var_AXIS1 * _103.y));
    float4 _117 = float4(_116.x, _116.y, _116.z, in.in_var_POSITION.w);
    float3 _118 = CBPerViewGlobal.CV_WorldViewPosition.xyz - _116;
    float3 _119 = cross(in.in_var_AXIS1, in.in_var_AXIS0);
    float3 _124 = _119 * float(int(sign(dot(_118, _119))));
    float4 _204;
    float3 _205;
    float4 _206;
    float4 _207;
    float4 _208;
    if (dot(_105, _105) != 0.0)
    {
        float4 _167;
        float4 _168;
        if (ParticleParamsCB.particleParams.sphericalApproximation != 0.0)
        {
            float _134 = length(in.in_var_AXIS0);
            float _135 = length(in.in_var_AXIS1);
            float _136 = precise::min(_134, _135);
            float3 _145 = (in.in_var_AXIS0 * ((_105.x * _136) / _134)) + (in.in_var_AXIS1 * ((_105.y * _136) / _135));
            float _146 = dot(_145, _145);
            float _149 = _146 / precise::max(_146, dot(_110, _110));
            float3 _158 = _116.xyz + (((_110 * _149) + (_145 * (1.0 - sqrt(1.0 - _149)))) * ParticleParamsCB.particleParams.sphericalApproximation);
            float4 _166;
            _166.w = in.in_var_COLOR.w * mix(1.0, fast::clamp(2.0 - (_149 * 2.5), 0.0, 1.0), ParticleParamsCB.particleParams.sphericalApproximation);
            _167 = _166;
            _168 = float4(_158.x, _158.y, _158.z, in.in_var_POSITION.w);
        }
        else
        {
            _167 = in.in_var_COLOR.zyxw;
            _168 = _117;
        }
        float3 _201;
        float4 _202;
        float4 _203;
        if (ParticleParamsCB.particleParams.curvature != 0.0)
        {
            float3 _178 = (in.in_var_AXIS0 * _105.x) + (in.in_var_AXIS1 * _105.y);
            float3 _183 = (_178 * dot(_118, _118)) - (_118 * dot(_118, _178));
            float3 _189 = mix(_124 * length(_183), _183 * length(_124), float3(ParticleParamsCB.particleParams.curvature));
            float3 _191 = _189.xyz;
            float3 _192 = cross(_124, _191);
            float _193 = dot(_124, _191);
            float3 _196 = (in.in_var_AXIS0 * _193) + cross(_192, in.in_var_AXIS0);
            _201 = (in.in_var_AXIS1 * _193) + cross(_192, in.in_var_AXIS1);
            _202 = float4(_196.x, _196.y, _196.z, float4(0.0).w);
            _203 = float4(_189.x, _189.y, _189.z, float4(0.0).w);
        }
        else
        {
            _201 = _87;
            _202 = float4(0.0);
            _203 = float4(0.0);
        }
        _204 = _167;
        _205 = _201;
        _206 = _202;
        _207 = _203;
        _208 = _168;
    }
    else
    {
        _204 = in.in_var_COLOR.zyxw;
        _205 = _87;
        _206 = float4(0.0);
        _207 = float4(0.0);
        _208 = _117;
    }
    bool _212 = !(ParticleParamsCB.particleParams.curvature != 0.0);
    float4 _223;
    float4 _224;
    if (_212)
    {
        float3 _220;
        if (dot(_124, _110) < 0.0)
        {
            _220 = -_124;
        }
        else
        {
            _220 = _124;
        }
        _223 = float4(in.in_var_AXIS0.x, in.in_var_AXIS0.y, in.in_var_AXIS0.z, _206.w);
        _224 = float4(_220.x, _220.y, _220.z, _207.w);
    }
    else
    {
        _223 = _206;
        _224 = _207;
    }
    float3 _228 = fast::normalize(_224.xyz);
    float4 _229 = float4(_228.x, _228.y, _228.z, _224.w);
    float3 _231 = fast::normalize(_223.xyz);
    float4 _232 = float4(_231.x, _231.y, _231.z, _223.w);
    float3 _233 = fast::normalize(select(_205, in.in_var_AXIS1, bool3(_212)));
    _229.w = _233.x;
    _232.w = _233.y;
    float4 _239;
    _239.w = _233.z;
    float4 _243 = _208 * CBPerViewGlobal.CV_ViewProjMatr;
    float2 _246 = in.in_var_TEXCOORD.zy * ParticleParamsCB.particleParams.tileSize;
    float4 _247 = float4(_246.x, _246.y, in.in_var_TEXCOORD.z, in.in_var_TEXCOORD.y);
    float _252 = (in.in_var_TEXCOORD.x * 255.0) * ParticleParamsCB.particleParams.tileSize.x;
    _247.x = _246.x + fract(_252);
    _247.y = (_246.y + (floor(_252) * ParticleParamsCB.particleParams.tileSize.y)) * ParticleParamsCB.particleParams.textureFrequency;
    float3 _275 = ParticleParamsCB.particleParams.alphaTestMin.xyz + (ParticleParamsCB.particleParams.alphaTestMax.xyz * _204.www);
    float4 _276 = float4(_275.x, _275.y, _275.z, float4(0.0).w);
    float _281 = precise::max(precise::min(_275.z, 1.0 - _275.y), 0.001000000047497451305389404296875);
    _276.z = _281;
    _276.x = _275.x / _281;
    float3 _291 = CBPerViewGlobal.CV_SunColor.xyz * 1.0;
    float _298 = dot(_291, float3(1.0));
    float4 _303 = float4(0.0, 0.0, 0.0, 9.9999997473787516355514526367188e-06) + float4(_291, _298);
    float3 _304 = float3(CBPerViewGlobal.CV_SunLightDir.xyz) * _298;
    float _306 = length(float4(_304.x, _304.y, _304.z, float4(0.0, 0.0, 0.0, 9.9999997473787516355514526367188e-06).w));
    float _309 = _306 * (1.0 / _303.w);
    float3 _334 = _208.xyz - float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
    float _368 = CBPerPassForward.cbFog.vfParams.x * _334.z;
    float _378;
    if (abs(_368) > 0.00999999977648258209228515625)
    {
        _378 = (exp(_368 + CBPerPassForward.cbFog.vfParams.z) - CBPerPassForward.cbFog.vfParams.w) / _368;
    }
    else
    {
        _378 = CBPerPassForward.cbFog.vfParams.w;
    }
    float _379 = length(_334);
    float _389 = fast::clamp((_379 * CBPerPassForward.cbFog.vfRampParams.x) + CBPerPassForward.cbFog.vfRampParams.y, 0.0, 1.0);
    float _403 = fast::clamp((_208.z * CBPerPassForward.cbFog.vfColGradParams.x) + CBPerPassForward.cbFog.vfColGradParams.y, 0.0, 1.0);
    out.gl_Position = _243;
    out.out_var_TEXCOORD0 = _247;
    out.out_var_TEXCOORD1 = _276;
    out.out_var_TEXCOORD2 = float4(_208.x, _208.y, _208.z, _239.w);
    out.out_var_TEXCOORD3 = _232;
    out.out_var_TEXCOORD4 = float4(((float3(CBPerPassForward.cbFog.vfColGradBase) + (float3(CBPerPassForward.cbFog.vfColGradDelta) * (_403 * (2.0 - _403)))) * 1.0) + ((CBPerPassForward.cbFog.vfColGradRadial.xyz * (powr(fast::clamp(_379 * CBPerPassForward.cbFog.vfColGradRadial.w, 0.0, 1.0), CBPerPassForward.cbFog.vfColGradParams.w) * exp2((dot(fast::normalize(_334), CBPerPassForward.cbFog.vfSunDir.xyz) * (-CBPerPassForward.cbFog.vfColGradParams.z)) + CBPerPassForward.cbFog.vfColGradParams.z))) * 1.0), precise::max(1.0 - ((1.0 - fast::clamp(exp2(-(_378 * (_379 * CBPerPassForward.cbFog.vfParams.y))), 0.0, 1.0)) * (((_389 * (2.0 - _389)) * CBPerPassForward.cbFog.vfRampParams.z) + CBPerPassForward.cbFog.vfRampParams.w)), CBPerPassForward.cbFog.vfSunDir.w));
    out.out_var_TEXCOORD5 = _229;
    out.out_var_TEXCOORD6 = mix(float4(0.0, 1.0, 0.0, 1.0), float4(0.3499999940395355224609375, 0.3499999940395355224609375, 0.3499999940395355224609375, 1.0), float4(fast::clamp(_243.w * 0.00999999977648258209228515625, 0.0, 1.0)));
    out.out_var_TEXCOORD7 = float4((_303 * _309).xyz, 1.0);
    out.out_var_TEXCOORD8 = float4((_304.xyz * (1.0 - ParticleParamsCB.particleParams.backLighting)) * (1.0 / _306), (1.0 - _309) * 0.25);
    return out;
}

