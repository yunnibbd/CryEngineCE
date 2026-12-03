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

constant float3 _97 = {};
constant float _98 = {};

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

fragment IlluminationPS_out IlluminationPS(IlluminationPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBPerPassForward& CBPerPassForward [[buffer(2)]], texture2d<float> emittanceTex [[texture(0)]], texture2d<float> normalsTex [[texture(1)]], texturecube<float> Fwd_GlobalProbe [[texture(2)]], texture2d<float> smoothnessTex [[texture(3)]], texture2d<float> diffuseTex [[texture(4)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssMaterialTrilinearClamp [[sampler(1)]], sampler ssMaterialAnisoHigh [[sampler(2)]])
{
    IlluminationPS_out out = {};
    float3 _110 = (PER_MATERIAL.MatEmissiveColor.xyz * PER_MATERIAL.MatEmissiveColor.w) * 0.100000001490116119384765625;
    float3 _136;
    if (dot(_110, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)) > 0.0)
    {
        float4 _121 = emittanceTex.sample(ssMaterialAnisoHigh, float2(in.in_var_TEXCOORD0.xy));
        float3 _122 = _121.xyz;
        _136 = _110 * precise::max((_122 * powr(precise::max(dot(_122, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 9.9999999747524270787835121154785e-07), PER_MATERIAL._0EmittanceMapGamma_1_2_3 - 1.0)).xyz * _121.w, float3(0.0)).xyz;
    }
    else
    {
        _136 = _110;
    }
    float4 _147 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _148 = float3(_147.y, _147.x, _97.z);
    float2 _149 = _147.yx;
    _148.z = sqrt(fast::clamp(1.0 + dot(_149, -_149), 0.0, 1.0));
    float _164 = PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x;
    float3 _178 = fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) * _148);
    float3 _186 = CBPerViewGlobal.CV_SunColor.xyz * 1.0;
    float3 _188 = fast::normalize(-in.in_var_TEXCOORD3.xyz);
    float _190 = fast::clamp(dot(_178, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
    float _192 = 1.0 - precise::min(_164, 1.0);
    float _193 = _192 * _192;
    float3 _195 = fast::normalize(_188 + CBPerViewGlobal.CV_SunLightDir.xyz);
    float _199 = abs(dot(_178, _188));
    float _200 = _199 + 9.9999997473787516355514526367188e-06;
    float3 _201 = float3(_190);
    float3 _203 = float3(fast::clamp(dot(_188, _195), 0.0, 1.0));
    float3 _211 = float3(0.5 * _193) + (((_203 * 2.0) * _203) * _193);
    float _212 = _211.x;
    float3 _213 = float3(1.0) - _201;
    float _214 = _213.x;
    float3 _220 = float3(1.0) - precise::max(float3(_200), float3(0.100000001490116119384765625));
    float _221 = _220.x;
    float _231 = 1.0 - _164;
    float _233 = precise::max(_231 * _231, 0.001000000047497451305389404296875);
    float _234 = _233 * _233;
    float _236 = fast::clamp(dot(_178, _195), 0.0, 1.0);
    float _240 = (((_236 * _234) - _236) * _236) + 1.0;
    float3 _312 = (((_186 * (_201 * ((mix(1.0, _212, (((_214 * _214) * _214) * _214) * _214) * mix(1.0, _212, (((_221 * _221) * _221) * _221) * _221)) * mix(1.0, 0.662251651287078857421875, _193))).x) + float3(Fwd_GlobalProbe.sample(ssMaterialTrilinear, _178, level(8.0)).xyz)) * ((PER_MATERIAL.MatDifColor.xyz * diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz) * fast::clamp(1.0 - dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + ((((mix(PER_MATERIAL.MatSpecColor.xyz, float3(fast::clamp(dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0)), float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _195), 0.0, 1.0), 5.0))) * ((_234 / (_240 * _240)) * (0.5 / ((_190 * sqrt((((((-9.9999997473787516355514526367188e-06) - _199) * _234) + _200) * _200) + _234)) + (_200 * sqrt(((((-_190) * _234) + _190) * _190) + _234)))))) * _190) * _186) + (float3(Fwd_GlobalProbe.sample(ssMaterialTrilinearClamp, reflect(-_188, _178), level(6.0 - (_164 * 6.0))).xyz) * mix(PER_MATERIAL.MatSpecColor.xyz, float3(1.0), float3(powr(1.0 - fast::clamp(fast::clamp(dot(_188, _178), 0.0, 1.0), 0.0, 1.0), 5.0) / (40.0 - (39.0 * _164))))));
    float3 _313 = _312 + _136;
    float4 _314 = float4(_313.x, _313.y, _313.z, float4(0.0).w);
    _314.w = 1.0;
    float _354 = CBPerPassForward.cbFog.vfParams.x * in.in_var_TEXCOORD3.z;
    float _364;
    if (abs(_354) > 0.00999999977648258209228515625)
    {
        _364 = (exp(_354 + CBPerPassForward.cbFog.vfParams.z) - CBPerPassForward.cbFog.vfParams.w) / _354;
    }
    else
    {
        _364 = CBPerPassForward.cbFog.vfParams.w;
    }
    float _365 = length(in.in_var_TEXCOORD3.xyz);
    float _375 = fast::clamp((_365 * CBPerPassForward.cbFog.vfRampParams.x) + CBPerPassForward.cbFog.vfRampParams.y, 0.0, 1.0);
    float _385 = precise::max(1.0 - ((1.0 - fast::clamp(exp2(-(_364 * (_365 * CBPerPassForward.cbFog.vfParams.y))), 0.0, 1.0)) * (((_375 * (2.0 - _375)) * CBPerPassForward.cbFog.vfRampParams.z) + CBPerPassForward.cbFog.vfRampParams.w)), CBPerPassForward.cbFog.vfSunDir.w);
    float _389 = fast::clamp(((in.in_var_TEXCOORD3.xyz + float3(_98, _98, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w)).z * CBPerPassForward.cbFog.vfColGradParams.x) + CBPerPassForward.cbFog.vfColGradParams.y, 0.0, 1.0);
    float3 _415 = mix(float4(((float3(CBPerPassForward.cbFog.vfColGradBase) + (float3(CBPerPassForward.cbFog.vfColGradDelta) * (_389 * (2.0 - _389)))) * 1.0) + ((CBPerPassForward.cbFog.vfColGradRadial.xyz * (powr(fast::clamp(_365 * CBPerPassForward.cbFog.vfColGradRadial.w, 0.0, 1.0), CBPerPassForward.cbFog.vfColGradParams.w) * exp2((dot(fast::normalize(in.in_var_TEXCOORD3.xyz), CBPerPassForward.cbFog.vfSunDir.xyz) * (-CBPerPassForward.cbFog.vfColGradParams.z)) + CBPerPassForward.cbFog.vfColGradParams.z))) * 1.0), _385).xyz, _314.xyz, float3(fast::clamp(_385, 0.0, 1.0)));
    out.out_var_SV_Target0 = float4(_415.x, _415.y, _415.z, _314.w);
    return out;
}

