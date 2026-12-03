#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_MATERIAL
{
    char _m0_pad[448];
    float4 MatDifColor;
    float4 MatSpecColor;
    float4 MatEmissiveColor;
    char _m3_pad[80];
    float4 CM_DetailTilingAndAlphaRef;
    char _m4_pad[16];
    float3 _0bendDetailFrequency_1bendDetailLeafAmplitude_2bendDetailBranchAmplitude_3;
    char _m5_pad[48];
    float _0EmittanceMapGamma_1_2_3;
    char _m6_pad[88];
    float2 _0_1SSSIndex_2_3;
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

constant float _96 = {};

struct IlluminationPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct IlluminationPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_TEXCOORD1 [[user(locn1)]];
    float4 in_var_TEXCOORD2 [[user(locn2)]];
    float4 in_var_TEXCOORD3 [[user(locn3)]];
};

fragment IlluminationPS_out IlluminationPS(IlluminationPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBPerPassForward& CBPerPassForward [[buffer(2)]], texture2d<float> emittanceTex [[texture(0)]], texture2d<float> specularTex [[texture(1)]], texturecube<float> Fwd_GlobalProbe [[texture(2)]], texture2d<float> smoothnessTex [[texture(3)]], texture2d<float> diffuseTex [[texture(4)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssMaterialTrilinearClamp [[sampler(1)]], sampler ssMaterialAnisoHigh [[sampler(2)]])
{
    IlluminationPS_out out = {};
    float3 _108 = (PER_MATERIAL.MatEmissiveColor.xyz * PER_MATERIAL.MatEmissiveColor.w) * 0.100000001490116119384765625;
    float3 _134;
    if (dot(_108, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)) > 0.0)
    {
        float4 _119 = emittanceTex.sample(ssMaterialAnisoHigh, float2(in.in_var_TEXCOORD0.xy));
        float3 _120 = _119.xyz;
        _134 = _108 * precise::max((_120 * powr(precise::max(dot(_120, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 9.9999999747524270787835121154785e-07), PER_MATERIAL._0EmittanceMapGamma_1_2_3 - 1.0)).xyz * _119.w, float3(0.0)).xyz;
    }
    else
    {
        _134 = _108;
    }
    float _150 = PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x;
    float3 _167 = PER_MATERIAL.MatSpecColor.xyz * specularTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz;
    float3 _169 = fast::normalize((cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) + float3(9.9999999747524270787835121154785e-07));
    float3 _177 = CBPerViewGlobal.CV_SunColor.xyz * 1.0;
    float3 _179 = fast::normalize(-in.in_var_TEXCOORD3.xyz);
    float _181 = fast::clamp(dot(_169, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
    float _183 = 1.0 - precise::min(_150, 1.0);
    float _184 = _183 * _183;
    float3 _186 = fast::normalize(_179 + CBPerViewGlobal.CV_SunLightDir.xyz);
    float _190 = abs(dot(_169, _179));
    float _191 = _190 + 9.9999997473787516355514526367188e-06;
    float3 _192 = float3(_181);
    float3 _194 = float3(fast::clamp(dot(_179, _186), 0.0, 1.0));
    float3 _202 = float3(0.5 * _184) + (((_194 * 2.0) * _194) * _184);
    float _203 = _202.x;
    float3 _204 = float3(1.0) - _192;
    float _205 = _204.x;
    float3 _211 = float3(1.0) - precise::max(float3(_191), float3(0.100000001490116119384765625));
    float _212 = _211.x;
    float _222 = 1.0 - _150;
    float _224 = precise::max(_222 * _222, 0.001000000047497451305389404296875);
    float _225 = _224 * _224;
    float _227 = fast::clamp(dot(_169, _186), 0.0, 1.0);
    float _231 = (((_227 * _225) - _227) * _227) + 1.0;
    float3 _303 = (((_177 * (_192 * ((mix(1.0, _203, (((_205 * _205) * _205) * _205) * _205) * mix(1.0, _203, (((_212 * _212) * _212) * _212) * _212)) * mix(1.0, 0.662251651287078857421875, _184))).x) + float3(Fwd_GlobalProbe.sample(ssMaterialTrilinear, _169, level(8.0)).xyz)) * ((PER_MATERIAL.MatDifColor.xyz * diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz) * fast::clamp(1.0 - dot(_167, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + ((((mix(_167, float3(fast::clamp(dot(_167, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0)), float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _186), 0.0, 1.0), 5.0))) * ((_225 / (_231 * _231)) * (0.5 / ((_181 * sqrt((((((-9.9999997473787516355514526367188e-06) - _190) * _225) + _191) * _191) + _225)) + (_191 * sqrt(((((-_181) * _225) + _181) * _181) + _225)))))) * _181) * _177) + (float3(Fwd_GlobalProbe.sample(ssMaterialTrilinearClamp, reflect(-_179, _169), level(6.0 - (_150 * 6.0))).xyz) * mix(_167, float3(1.0), float3(powr(1.0 - fast::clamp(fast::clamp(dot(_179, _169), 0.0, 1.0), 0.0, 1.0), 5.0) / (40.0 - (39.0 * _150))))));
    float3 _304 = _303 + _134;
    float4 _305 = float4(_304.x, _304.y, _304.z, float4(0.0).w);
    _305.w = 1.0;
    float _345 = CBPerPassForward.cbFog.vfParams.x * in.in_var_TEXCOORD3.z;
    float _355;
    if (abs(_345) > 0.00999999977648258209228515625)
    {
        _355 = (exp(_345 + CBPerPassForward.cbFog.vfParams.z) - CBPerPassForward.cbFog.vfParams.w) / _345;
    }
    else
    {
        _355 = CBPerPassForward.cbFog.vfParams.w;
    }
    float _356 = length(in.in_var_TEXCOORD3.xyz);
    float _366 = fast::clamp((_356 * CBPerPassForward.cbFog.vfRampParams.x) + CBPerPassForward.cbFog.vfRampParams.y, 0.0, 1.0);
    float _376 = precise::max(1.0 - ((1.0 - fast::clamp(exp2(-(_355 * (_356 * CBPerPassForward.cbFog.vfParams.y))), 0.0, 1.0)) * (((_366 * (2.0 - _366)) * CBPerPassForward.cbFog.vfRampParams.z) + CBPerPassForward.cbFog.vfRampParams.w)), CBPerPassForward.cbFog.vfSunDir.w);
    float _380 = fast::clamp(((in.in_var_TEXCOORD3.xyz + float3(_96, _96, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w)).z * CBPerPassForward.cbFog.vfColGradParams.x) + CBPerPassForward.cbFog.vfColGradParams.y, 0.0, 1.0);
    float3 _406 = mix(float4(((float3(CBPerPassForward.cbFog.vfColGradBase) + (float3(CBPerPassForward.cbFog.vfColGradDelta) * (_380 * (2.0 - _380)))) * 1.0) + ((CBPerPassForward.cbFog.vfColGradRadial.xyz * (powr(fast::clamp(_356 * CBPerPassForward.cbFog.vfColGradRadial.w, 0.0, 1.0), CBPerPassForward.cbFog.vfColGradParams.w) * exp2((dot(fast::normalize(in.in_var_TEXCOORD3.xyz), CBPerPassForward.cbFog.vfSunDir.xyz) * (-CBPerPassForward.cbFog.vfColGradParams.z)) + CBPerPassForward.cbFog.vfColGradParams.z))) * 1.0), _376).xyz, _305.xyz, float3(fast::clamp(_376, 0.0, 1.0)));
    out.out_var_SV_Target0 = float4(_406.x, _406.y, _406.z, _305.w);
    return out;
}

