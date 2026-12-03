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
    char _m6_pad[16];
    float3 _0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3;
    char _m7_pad[48];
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

constant float3 _101 = {};
constant float _102 = {};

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

fragment IlluminationPS_out IlluminationPS(IlluminationPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBPerPassForward& CBPerPassForward [[buffer(2)]], texture2d<float> emittanceTex [[texture(0)]], texture2d<float> specularTex [[texture(1)]], texture2d<float> normalsTex [[texture(2)]], texture2d<float> detailTex [[texture(3)]], texturecube<float> Fwd_GlobalProbe [[texture(4)]], texture2d<float> smoothnessTex [[texture(5)]], texture2d<float> diffuseTex [[texture(6)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssMaterialTrilinearClamp [[sampler(1)]], sampler ssMaterialAnisoHigh [[sampler(2)]])
{
    IlluminationPS_out out = {};
    float3 _114 = (PER_MATERIAL.MatEmissiveColor.xyz * PER_MATERIAL.MatEmissiveColor.w) * 0.100000001490116119384765625;
    float3 _140;
    if (dot(_114, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)) > 0.0)
    {
        float4 _125 = emittanceTex.sample(ssMaterialAnisoHigh, float2(in.in_var_TEXCOORD0.xy));
        float3 _126 = _125.xyz;
        _140 = _114 * precise::max((_126 * powr(precise::max(dot(_126, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 9.9999999747524270787835121154785e-07), PER_MATERIAL._0EmittanceMapGamma_1_2_3 - 1.0)).xyz * _125.w, float3(0.0)).xyz;
    }
    else
    {
        _140 = _114;
    }
    float4 _151 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _152 = float3(_151.y, _151.x, _101.z);
    float2 _153 = _151.yx;
    _152.z = sqrt(fast::clamp(1.0 + dot(_153, -_153), 0.0, 1.0));
    float _168 = PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x;
    float3 _177 = PER_MATERIAL.MatDifColor.xyz * diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz;
    float3 _185 = PER_MATERIAL.MatSpecColor.xyz * specularTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz;
    float4 _205 = ((detailTex.sample(ssMaterialTrilinear, (in.in_var_TEXCOORD0.xy * PER_MATERIAL.CM_DetailTilingAndAlphaRef.xy)).ywxz * 2.0) - float4(1.0)) * float3(PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.x, PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.y, PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.z).xxyz;
    float2 _208 = _152.xy + _205.xy;
    float _212 = _168 + (_168 * _205.w);
    float3 _218 = fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) * float3(_208.x, _208.y, _152.z));
    float3 _226 = CBPerViewGlobal.CV_SunColor.xyz * 1.0;
    float3 _228 = fast::normalize(-in.in_var_TEXCOORD3.xyz);
    float _230 = fast::clamp(dot(_218, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
    float _232 = 1.0 - precise::min(_212, 1.0);
    float _233 = _232 * _232;
    float3 _235 = fast::normalize(_228 + CBPerViewGlobal.CV_SunLightDir.xyz);
    float _239 = abs(dot(_218, _228));
    float _240 = _239 + 9.9999997473787516355514526367188e-06;
    float3 _241 = float3(_230);
    float3 _243 = float3(fast::clamp(dot(_228, _235), 0.0, 1.0));
    float3 _251 = float3(0.5 * _233) + (((_243 * 2.0) * _243) * _233);
    float _252 = _251.x;
    float3 _253 = float3(1.0) - _241;
    float _254 = _253.x;
    float3 _260 = float3(1.0) - precise::max(float3(_240), float3(0.100000001490116119384765625));
    float _261 = _260.x;
    float _271 = 1.0 - _212;
    float _273 = precise::max(_271 * _271, 0.001000000047497451305389404296875);
    float _274 = _273 * _273;
    float _276 = fast::clamp(dot(_218, _235), 0.0, 1.0);
    float _280 = (((_276 * _274) - _276) * _276) + 1.0;
    float3 _352 = (((_226 * (_241 * ((mix(1.0, _252, (((_254 * _254) * _254) * _254) * _254) * mix(1.0, _252, (((_261 * _261) * _261) * _261) * _261)) * mix(1.0, 0.662251651287078857421875, _233))).x) + float3(Fwd_GlobalProbe.sample(ssMaterialTrilinear, _218, level(8.0)).xyz)) * ((_177 + (_177 * _205.z)) * fast::clamp(1.0 - dot(_185, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + ((((mix(_185, float3(fast::clamp(dot(_185, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0)), float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _235), 0.0, 1.0), 5.0))) * ((_274 / (_280 * _280)) * (0.5 / ((_230 * sqrt((((((-9.9999997473787516355514526367188e-06) - _239) * _274) + _240) * _240) + _274)) + (_240 * sqrt(((((-_230) * _274) + _230) * _230) + _274)))))) * _230) * _226) + (float3(Fwd_GlobalProbe.sample(ssMaterialTrilinearClamp, reflect(-_228, _218), level(6.0 - (_212 * 6.0))).xyz) * mix(_185, float3(1.0), float3(powr(1.0 - fast::clamp(fast::clamp(dot(_228, _218), 0.0, 1.0), 0.0, 1.0), 5.0) / (40.0 - (39.0 * _212))))));
    float3 _353 = _352 + _140;
    float4 _354 = float4(_353.x, _353.y, _353.z, float4(0.0).w);
    _354.w = 1.0;
    float _394 = CBPerPassForward.cbFog.vfParams.x * in.in_var_TEXCOORD3.z;
    float _404;
    if (abs(_394) > 0.00999999977648258209228515625)
    {
        _404 = (exp(_394 + CBPerPassForward.cbFog.vfParams.z) - CBPerPassForward.cbFog.vfParams.w) / _394;
    }
    else
    {
        _404 = CBPerPassForward.cbFog.vfParams.w;
    }
    float _405 = length(in.in_var_TEXCOORD3.xyz);
    float _415 = fast::clamp((_405 * CBPerPassForward.cbFog.vfRampParams.x) + CBPerPassForward.cbFog.vfRampParams.y, 0.0, 1.0);
    float _425 = precise::max(1.0 - ((1.0 - fast::clamp(exp2(-(_404 * (_405 * CBPerPassForward.cbFog.vfParams.y))), 0.0, 1.0)) * (((_415 * (2.0 - _415)) * CBPerPassForward.cbFog.vfRampParams.z) + CBPerPassForward.cbFog.vfRampParams.w)), CBPerPassForward.cbFog.vfSunDir.w);
    float _429 = fast::clamp(((in.in_var_TEXCOORD3.xyz + float3(_102, _102, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w)).z * CBPerPassForward.cbFog.vfColGradParams.x) + CBPerPassForward.cbFog.vfColGradParams.y, 0.0, 1.0);
    float3 _455 = mix(float4(((float3(CBPerPassForward.cbFog.vfColGradBase) + (float3(CBPerPassForward.cbFog.vfColGradDelta) * (_429 * (2.0 - _429)))) * 1.0) + ((CBPerPassForward.cbFog.vfColGradRadial.xyz * (powr(fast::clamp(_405 * CBPerPassForward.cbFog.vfColGradRadial.w, 0.0, 1.0), CBPerPassForward.cbFog.vfColGradParams.w) * exp2((dot(fast::normalize(in.in_var_TEXCOORD3.xyz), CBPerPassForward.cbFog.vfSunDir.xyz) * (-CBPerPassForward.cbFog.vfColGradParams.z)) + CBPerPassForward.cbFog.vfColGradParams.z))) * 1.0), _425).xyz, _354.xyz, float3(fast::clamp(_425, 0.0, 1.0)));
    out.out_var_SV_Target0 = float4(_455.x, _455.y, _455.z, _354.w);
    return out;
}

